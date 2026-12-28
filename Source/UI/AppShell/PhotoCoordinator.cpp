#include "UI/AppShell/PhotoCoordinator.hpp"

#include "Localization/Facade.hpp"
#include "UI/Session/PhotoSession.hpp"
#include "UI/View/ScreenText.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace shuba::ui {
namespace {
void copy_entity_diagnostics_to_photo_feedback(
	FeedbackState& feedback,
	const std::vector<EntityEditDiagnostic>& diagnostics) {
	feedback.clear_photo();
	for (const EntityEditDiagnostic& diagnostic : diagnostics) {
		feedback.photo_diagnostics.push_back(core::Diagnostic{
			.severity		   = diagnostic.severity,
			.code			   = diagnostic.code,
			.message		   = diagnostic.message,
			.technical_details = diagnostic.technical_details});
	}
}

[[nodiscard]] std::optional<core::StableIdentifier>
next_photo_selection_after_delete(
	const catalog::CatalogRepositoryState& repository,
	const domain::PhotoOwner& owner,
	const core::StableIdentifier& deleted_photo_id) {
	const catalog::OwnerPhotoProjection* projection =
		owner_photo_projection(repository, owner);
	if (projection == nullptr || projection->ordered_photo_ids.size() <= 1U)
		return std::nullopt;

	const std::optional<std::size_t> deleted_index = find_photo_index_in_order(
		projection->ordered_photo_ids, deleted_photo_id);
	if (!deleted_index.has_value())
		return first_viewable_photo_id(repository, owner);

	const std::size_t next_index =
		(*deleted_index + 1U) % projection->ordered_photo_ids.size();
	core::StableIdentifier next_photo_id =
		projection->ordered_photo_ids[next_index];
	if (next_photo_id == deleted_photo_id
		&& projection->ordered_photo_ids.size() > 1U) {
		next_photo_id =
			projection
				->ordered_photo_ids[*deleted_index == 0U ? 1U
														 : *deleted_index - 1U];
	}
	return next_photo_id;
}

}	 // namespace

PhotoCoordinator::PhotoCoordinator(Dependencies dependencies)
	: session(dependencies.session)
	, route(dependencies.route)
	, item_form(dependencies.item_form)
	, storage_form(dependencies.storage_form)
	, feedback(dependencies.feedback)
	, photo_display(dependencies.photo_display)
	, preview_cache(dependencies.preview_cache)
	, identifiers(dependencies.identifiers)
	, clock(dependencies.clock)
	, operation_gate(dependencies.operation_gate)
	, photo_selection_service(dependencies.photo_selection_service)
	, document_export_service(dependencies.document_export_service)
	, content_staging_service(dependencies.content_staging_service)
	, source_fingerprint_service(dependencies.source_fingerprint_service)
	, source_decode_service(dependencies.source_decode_service)
	, jpeg_export_service(dependencies.jpeg_export_service)
	, internal_photo_codec(dependencies.internal_photo_codec)
	, progress_events(dependencies.progress_events)
	, cancellation_token(dependencies.cancellation_token)
	, shell_operation_runner(dependencies.shell_operation_runner)
	, shell_operation_state(dependencies.shell_operation_state)
	, localization(dependencies.localization)
	, invalidate_all_previews_handler(
		  std::move(dependencies.invalidate_all_previews))
	, invalidate_internal_photo_preview_handler(
		  std::move(dependencies.invalidate_internal_photo_preview))
	, invalidate_staged_photo_preview_handler(
		  std::move(dependencies.invalidate_staged_photo_preview))
	, refresh_all_handler(std::move(dependencies.refresh_all))
	, begin_shell_operation_handler(
		  std::move(dependencies.begin_shell_operation))
	, complete_shell_operation_handler(
		  std::move(dependencies.complete_shell_operation)) {}

PhotoCoordinator::~PhotoCoordinator() {
	const std::shared_ptr<CallbackLifetimeToken> token =
		std::move(lifetime_token);
	if (token != nullptr)
		token->invalidate_and_wait();
}

PhotoCoordinator::PickerVisit PhotoCoordinator::picker_visit() const {
	auto owner = route.selected_photo_owner;
	switch (route.destination) {
		case RootDestination::ItemForm:
			owner = owner_for_pending_target(PendingPhotoDraftTarget::Item);
			break;
		case RootDestination::StorageForm:
			owner = owner_for_pending_target(PendingPhotoDraftTarget::Storage);
			break;
		case RootDestination::ItemDetail:
			if (route.selected_item_id)
				owner = domain::PhotoOwner{.type = domain::PhotoOwnerType::Item,
										   .id	 = *route.selected_item_id};
			break;
		case RootDestination::StorageDetail:
			if (route.selected_storage_id)
				owner =
					domain::PhotoOwner{.type = domain::PhotoOwnerType::Storage,
									   .id	 = *route.selected_storage_id};
			break;
		default:
			break;
	}
	return {.generation	 = feedback.photo_generation,
			.destination = route.destination,
			.catalog_id	 = session.catalog_id,
			.owner		 = std::move(owner),
			.photo_id	 = route.selected_photo_id};
}

bool PhotoCoordinator::finish_picker(const PickerVisit& visit) {
	if (feedback.photo_generation != visit.generation)
		return false;
	const bool current = picker_visit() == visit;
	++feedback.photo_generation;
	return current && !route.reviewing_discard
		   && !shell_operation_state.active() && !operation_gate.is_busy();
}

void PhotoCoordinator::select_photos(
	localization::MessageId prompt,
	std::function<void(SelectedSources)> selected) {
	if (shell_operation_state.active() || operation_gate.is_busy()) {
		apply_busy_result();
		return;
	}
	feedback.clear_photo();
	feedback.photo_message = localization.text(prompt);
	const auto visit	   = picker_visit();
	const std::weak_ptr<CallbackLifetimeToken> lifetime = lifetime_token;
	const auto picker_started = photo_selection_service.request_photo_selection(
		platform::PhotoSelectionRequest{
			.allow_multiple = true,
			.accepted_mime_types =
				platform::supported_source_image_picker_mime_types()},
		[this, lifetime, visit, selected = std::move(selected)](
			platform::PlatformValueResult<SelectedSources> result) {
		const auto callback_lease =
			CallbackLifetimeLease::try_acquire(lifetime);
		if (!callback_lease || !finish_picker(visit))
			return;
		if (result.was_user_cancelled()) {
			feedback.photo_message = localization.text(
				localization::MessageId::PhotosSelectionCancelled);
		} else if (!result.succeeded()) {
			feedback.photo_message = localization.text(
				localization::MessageId::PhotosSelectionFailed);
			feedback.photo_diagnostics = std::move(result.diagnostics);
		} else if (result.value->empty()) {
			feedback.photo_message = localization.text(
				localization::MessageId::PhotosPendingNoneSelected);
		} else {
			feedback.photo_message.clear();
			selected(std::move(*result.value));
			return;
		}
		refresh_all();
	});
	if (picker_started.failed() && finish_picker(visit)) {
		feedback.photo_message =
			localization.text(localization::MessageId::PhotosPickerUnavailable);
		feedback.photo_diagnostics = picker_started.diagnostics();
		refresh_all();
	}
}

void PhotoCoordinator::request_add_photos(const domain::PhotoOwner& owner) {
	select_photos(localization::MessageId::PhotosSelectImport,
				  [this, owner](SelectedSources sources) {
		submit_direct_import(owner, std::move(sources));
	});
}

void PhotoCoordinator::submit_direct_import(const domain::PhotoOwner& owner,
											SelectedSources sources) {
	const std::weak_ptr<CallbackLifetimeToken> lifetime = lifetime_token;
	const OperationRunner::Submission submission =
		shell_operation_runner.submit_direct_import(
			PhotoImportSessionRequest{
				.current_session	 = session,
				.identifiers		 = identifiers,
				.clock				 = clock,
				.operation_gate		 = operation_gate,
				.staging_service	 = content_staging_service,
				.fingerprint_service = source_fingerprint_service,
				.decode_service		 = source_decode_service,
				.photo_codec		 = internal_photo_codec,
				.owner				 = owner,
				.sources			 = std::move(sources)},
			[this, lifetime,
			 owner](OperationRunner::CompletionResult completion) {
		const auto operation_lease =
			CallbackLifetimeLease::try_acquire(lifetime);
		if (!operation_lease)
			return;
		if (shell_operation_state.generation != completion.generation
			|| shell_operation_state.job_type != completion.job_type) {
			return;
		}
		shell_operation_state.state = ShellOperationState::Applying;
		apply_photo_import_result(
			std::get<PhotoImportSessionResult>(std::move(completion.value)),
			owner);
		complete_shell_operation();
	});
	if (!submission.accepted) {
		apply_busy_result();
		return;
	}
	begin_shell_operation(ShellOperationJobType::DirectImport,
						  submission.generation);
}

void PhotoCoordinator::request_add_pending_item_photos() {
	request_add_pending_photos(PendingPhotoDraftTarget::Item);
}

void PhotoCoordinator::request_add_pending_storage_photos() {
	request_add_pending_photos(PendingPhotoDraftTarget::Storage);
}

void PhotoCoordinator::request_add_pending_photos(
	PendingPhotoDraftTarget target) {
	select_photos(target == PendingPhotoDraftTarget::Item
					  ? localization::MessageId::PhotosSelectPendingItem
					  : localization::MessageId::PhotosSelectPendingStorage,
				  [this, target](SelectedSources sources) {
		submit_pending_import(target, std::move(sources));
	});
}

void PhotoCoordinator::submit_pending_import(PendingPhotoDraftTarget target,
											 SelectedSources sources) {
	const std::weak_ptr<CallbackLifetimeToken> lifetime = lifetime_token;
	const ShellOperationJobType job_type =
		target == PendingPhotoDraftTarget::Item
			? ShellOperationJobType::PendingItemStaging
			: ShellOperationJobType::PendingStorageStaging;
	const OperationRunner::Submission submission =
		shell_operation_runner.submit_pending_staging(
			job_type,
			PendingPhotoStagingRequest{
				.current_session		  = session,
				.identifiers			  = identifiers,
				.operation_gate			  = operation_gate,
				.staging_service		  = content_staging_service,
				.fingerprint_service	  = source_fingerprint_service,
				.sources				  = std::move(sources),
				.existing_pending_sources = pending_sources_for(target),
				.existing_owner			  = owner_for_pending_target(target)},
			[this, lifetime,
			 target](OperationRunner::CompletionResult completion) {
		const auto operation_lease =
			CallbackLifetimeLease::try_acquire(lifetime);
		if (!operation_lease)
			return;
		if (shell_operation_state.generation != completion.generation
			|| shell_operation_state.job_type != completion.job_type) {
			return;
		}
		shell_operation_state.state = ShellOperationState::Applying;
		apply_pending_photo_staging_result(
			std::get<PendingPhotoStagingResult>(std::move(completion.value)),
			target);
		complete_shell_operation();
	});
	if (!submission.accepted) {
		apply_busy_result();
		return;
	}
	begin_shell_operation(job_type, submission.generation);
}

std::vector<PendingPhotoSource> PhotoCoordinator::pending_sources_for(
	PendingPhotoDraftTarget target) const {
	if (target == PendingPhotoDraftTarget::Item)
		return item_form.pending_photos;
	return storage_form.pending_photos;
}

std::optional<domain::PhotoOwner>
PhotoCoordinator::owner_for_pending_target(
	PendingPhotoDraftTarget target) const {
	if (target == PendingPhotoDraftTarget::Item) {
		if (item_form.mode == FormMode::Edit
			&& item_form.draft.existing_id.has_value()) {
			return domain::PhotoOwner{.type = domain::PhotoOwnerType::Item,
									  .id	= *item_form.draft.existing_id};
		}
		return std::nullopt;
	}

	if (storage_form.mode == FormMode::Edit
		&& storage_form.draft.existing_id.has_value()) {
		return domain::PhotoOwner{.type = domain::PhotoOwnerType::Storage,
								  .id	= *storage_form.draft.existing_id};
	}
	return std::nullopt;
}

void PhotoCoordinator::request_export_photo(
	const core::StableIdentifier& photo_id) {
	if (shell_operation_state.active() || operation_gate.is_busy()) {
		apply_busy_result();
		return;
	}
	feedback.clear_photo();
	const auto visit = picker_visit();
	const std::string suggested_name =
		catalog::suggested_jpeg_export_file_name(session.repository, photo_id);
	const std::weak_ptr<CallbackLifetimeToken> lifetime = lifetime_token;
	core::OperationResult destination_started =
		document_export_service.request_export_destination_selection(
			platform::DocumentExportRequest{
				.suggested_file_name = suggested_name,
				.mime_type			 = "image/jpeg",
				.purpose			 = "photo JPEG export"},
			[this, lifetime, visit,
			 photo_id](platform::PlatformValueResult<
					   platform::DocumentDestinationDescriptor>
						   result) mutable {
		const std::optional<CallbackLifetimeLease> callback_lease =
			CallbackLifetimeLease::try_acquire(lifetime);
		if (!callback_lease || !finish_picker(visit))
			return;
		if (result.was_user_cancelled()) {
			feedback.photo_message = localization.text(
				localization::MessageId::PhotosJpegDestinationCancelled);
			refresh_all();
			return;
		}
		if (!result.succeeded()) {
			feedback.photo_message = localization.text(
				localization::MessageId::PhotosJpegDestinationFailed);
			feedback.photo_diagnostics = std::move(result.diagnostics);
			refresh_all();
			return;
		}
		if (!session.paths.has_value()) {
			feedback.photo_message =
				localization.text(localization::MessageId::PhotosJpegFailed);
			refresh_all();
			return;
		}

		const OperationRunner::Submission submission =
			shell_operation_runner.submit_jpeg_export(
				catalog::PhotoExportRequest{
					.photo		  = {session.repository, photo_id},
					.paths		  = *session.paths,
					.destination  = std::move(*result.value),
					.jpeg_quality = static_cast<std::uint8_t>(
						session.settings.jpeg_export.quality)},
				[this, lifetime](OperationRunner::CompletionResult completion) {
			const auto operation_lease =
				CallbackLifetimeLease::try_acquire(lifetime);
			if (!operation_lease)
				return;
			if (!shell_operation_state.active()
				|| shell_operation_state.generation != completion.generation
				|| shell_operation_state.job_type != completion.job_type) {
				return;
			}
			shell_operation_state.state = ShellOperationState::Applying;
			catalog::PhotoExportResult exported =
				std::get<catalog::PhotoExportResult>(
					std::move(completion.value));
			feedback.photo_diagnostics = std::move(exported.diagnostics);
			if (exported.succeeded())
				feedback.photo_message =
					localization.jpeg_export_completed(exported.bytes_written);
			else if (exported.was_user_cancelled())
				feedback.photo_message = localization.text(
					localization::MessageId::PhotosJpegCancelled);
			else
				feedback.photo_message = localization.text(
					localization::MessageId::PhotosJpegFailed);
			complete_shell_operation();
		});
		if (!submission.accepted) {
			apply_busy_result();
			return;
		}
		begin_shell_operation(ShellOperationJobType::JpegExport,
							  submission.generation);
	});
	if (destination_started.failed() && finish_picker(visit)) {
		feedback.photo_message = localization.text(
			localization::MessageId::PhotosJpegPickerUnavailable);
		feedback.photo_diagnostics = destination_started.diagnostics();
		refresh_all();
	}
}

void PhotoCoordinator::request_delete_photo_confirmation(
	const core::StableIdentifier& photo_id) {
	if (shell_operation_state.active())
		return;
	photo_display.pending_delete_photo_id = photo_id;
	feedback.clear_photo();
	refresh_all();
}

void PhotoCoordinator::cancel_delete_photo_confirmation() {
	if (shell_operation_state.active())
		return;
	photo_display.pending_delete_photo_id.reset();
	feedback.photo_message =
		localization.text(localization::MessageId::PhotosDeleteCancelled);
	refresh_all();
}

void PhotoCoordinator::confirm_delete_photo(
	const core::StableIdentifier& photo_id) {
	if (!photo_display.pending_delete_photo_id.has_value()
		|| *photo_display.pending_delete_photo_id != photo_id) {
		request_delete_photo_confirmation(photo_id);
		return;
	}

	const persistence::PhotoEnvelope* selected =
		catalog::find_photo_envelope(session.repository, photo_id);
	std::optional<core::StableIdentifier> next_photo_id;
	if (selected != nullptr) {
		next_photo_id = next_photo_selection_after_delete(
			session.repository, domain::owner_of(selected->record), photo_id);
	}

	submit_photo_edit(ShellOperationJobType::PhotoDelete, photo_id,
					  std::move(next_photo_id));
}

void PhotoCoordinator::request_set_main_photo(
	const core::StableIdentifier& photo_id) {
	if (photo_display.pending_delete_photo_id)
		return;
	submit_photo_edit(ShellOperationJobType::PhotoSetMain, photo_id);
}

void PhotoCoordinator::submit_photo_edit(
	ShellOperationJobType type, const core::StableIdentifier& photo_id,
	std::optional<core::StableIdentifier> next_photo_id) {
	if (shell_operation_state.active() || operation_gate.is_busy()) {
		apply_busy_result();
		return;
	}
	const std::weak_ptr<CallbackLifetimeToken> lifetime = lifetime_token;
	const auto submission = shell_operation_runner.submit_photo_edit(
		type, session, photo_id,
		[this, lifetime, photo_id, next_photo_id = std::move(next_photo_id)](
			OperationRunner::CompletionResult completion) mutable {
		const auto lease = CallbackLifetimeLease::try_acquire(lifetime);
		if (!lease || shell_operation_state.generation != completion.generation
			|| shell_operation_state.job_type != completion.job_type)
			return;
		shell_operation_state.state = ShellOperationState::Applying;
		auto result = std::get<EntityEditResult>(std::move(completion.value));
		if (completion.job_type == ShellOperationJobType::PhotoDelete)
			apply_photo_delete_result(std::move(result), photo_id,
									  std::move(next_photo_id));
		else
			apply_photo_edit_result(std::move(result), photo_id);
		complete_shell_operation();
	});
	if (!submission.accepted) {
		apply_busy_result();
		return;
	}
	feedback.clear_photo();
	begin_shell_operation(type, submission.generation);
}

void PhotoCoordinator::apply_pending_photo_staging_result(
	PendingPhotoStagingResult result, PendingPhotoDraftTarget target) {
	feedback.clear_photo();
	feedback.photo_diagnostics = std::move(result.diagnostics);
	std::vector<PendingPhotoSource>& pending_photos =
		target == PendingPhotoDraftTarget::Item ? item_form.pending_photos
												: storage_form.pending_photos;
	ManagedPhotoDeckState& photo_deck =
		target == PendingPhotoDraftTarget::Item ? item_form.photo_deck
												: storage_form.photo_deck;
	const std::size_t first_new_index = pending_photos.size();
	for (auto& source : result.sources) {
		// A cancelled read without a file does not create an empty slide or
		// make an otherwise untouched form dirty.
		if (source.status != PendingPhotoStatus::Cancelled
			|| source.staged_path)
			pending_photos.push_back(std::move(source));
	}
	if (pending_photos.size() > first_new_index) {
		photo_deck.confirming_clear = false;
		photo_display.pending_delete_photo_id.reset();
		photo_deck.staged_selected = true;
		photo_deck.selected_index  = first_new_index;
	}

	if (result.succeeded()) {
		feedback.photo_message = localization.pending_photo_staging_completed(
			localization::PendingPhotoStagingCompletion{
				.staged_count  = result.staged_count,
				.failed_count  = result.failure_count,
				.stopped_early = result.cancelled_count > 0});
	} else if (result.was_user_cancelled()) {
		feedback.photo_message = localization.text(
			localization::MessageId::PhotosPendingStagingCancelled);
	} else {
		feedback.photo_message = localization.text(
			localization::MessageId::PhotosPendingStagingFailed);
	}
	refresh_all();
}

void PhotoCoordinator::apply_busy_result() {
	feedback.photo_message =
		localization.text(localization::MessageId::ShellOperationBusy);
	refresh_all();
}

void PhotoCoordinator::begin_shell_operation(
	ShellOperationJobType job_type, std::uint64_t generation) {
	if (begin_shell_operation_handler)
		begin_shell_operation_handler(job_type, generation);
}

void PhotoCoordinator::complete_shell_operation() {
	if (complete_shell_operation_handler)
		complete_shell_operation_handler();
}

void PhotoCoordinator::apply_photo_import_result(
	PhotoImportSessionResult result, const domain::PhotoOwner& owner) {
	copy_entity_diagnostics_to_photo_feedback(feedback, result.diagnostics);
	if (result.succeeded()) {
		session = std::move(result.session);
		feedback.photo_message = localization.photo_import_completed(
			localization::PhotoImportCompletion{
				.imported_count = result.summary.success_count,
				.failed_count	= result.summary.failure_count,
				.stopped_early	= result.summary.cancelled_count > 0});
		if (!result.imported_photo_ids.empty()) {
			// Imports always use new media identities. Existing previews are
			// still valid, including the previous main photo.
			route.selected_photo_owner = owner;
			route.selected_photo_id	   = result.imported_photo_ids.front();
			photo_display.reset();
		}
	} else if (result.was_user_cancelled()) {
		feedback.photo_message =
			localization.text(localization::MessageId::PhotosImportCancelled);
	} else {
		feedback.photo_message =
			localization.text(localization::MessageId::PhotosImportFailed);
	}
	refresh_all();
}

void PhotoCoordinator::apply_photo_edit_result(
	EntityEditResult result,
	const core::StableIdentifier& selected_photo_id_value) {
	copy_entity_diagnostics_to_photo_feedback(feedback, result.diagnostics);
	if (result.failed()) {
		feedback.photo_message = localization.text(
			localization::MessageId::PhotosMetadataUpdateFailed);
		return;
	}
	session = std::move(result.session);
	// Pixels and identity do not change when choosing a cover. Preserve
	// the viewer transform and any in-flight preview of this photo.
	route.selected_photo_id = selected_photo_id_value;
	if (route.destination == RootDestination::ItemForm)
		item_form.photo_deck.staged_main_index.reset();
	if (route.destination == RootDestination::StorageForm)
		storage_form.photo_deck.staged_main_index.reset();
	feedback.photo_message = localization.text(
		result.metadata_changed ? localization::MessageId::PhotosMainUpdated
								: localization::MessageId::PhotosMainUnchanged);
}

void PhotoCoordinator::apply_photo_delete_result(
	EntityEditResult result, core::StableIdentifier deleted_photo_id,
	std::optional<core::StableIdentifier> next_photo_id) {
	copy_entity_diagnostics_to_photo_feedback(feedback, result.diagnostics);
	if (result.failed()) {
		feedback.photo_message =
			localization.text(localization::MessageId::PhotosDeleteFailed);
		return;
	}

	session = std::move(result.session);
	if (invalidate_internal_photo_preview_handler)
		invalidate_internal_photo_preview_handler(deleted_photo_id);
	else
		preview_cache.remove_internal_photo(deleted_photo_id);
	photo_display.reset();
	route.selected_photo_id = std::move(next_photo_id);
	feedback.photo_message =
		localization.photo_deletion_outcome(localization::PhotoDeletionOutcome{
			.state = result.metadata_changed
						 ? localization::PhotoDeletionState::Deleted
						 : localization::PhotoDeletionState::NoChanges,
			.media_cleanup_needs_attention =
				!feedback.photo_diagnostics.empty()});
}

void PhotoCoordinator::cleanup_item_pending_photos() {
	cleanup_pending_photos(item_form.pending_photos, item_form.photo_deck);
}

void PhotoCoordinator::cleanup_storage_pending_photos() {
	cleanup_pending_photos(storage_form.pending_photos,
						   storage_form.photo_deck);
}

void PhotoCoordinator::cleanup_pending_photos(
	std::vector<PendingPhotoSource>& pending_photos,
	ManagedPhotoDeckState& photo_deck) {
	photo_deck.confirming_clear = false;
	if (pending_photos.empty())
		return;
	std::vector<std::optional<std::filesystem::path>> paths;
	paths.reserve(pending_photos.size());
	for (const auto& pending : pending_photos)
		paths.push_back(pending.staged_path);

	PendingPhotoCleanupResult cleanup =
		cleanup_pending_photo_sources(pending_photos, session);
	feedback.clear_photo();
	feedback.photo_diagnostics = cleanup.diagnostics;
	// Cleanup leaves failed paths in place. Invalidate only removed copies.
	for (std::size_t i = 0; i < paths.size(); ++i) {
		if (!paths[i] || pending_photos[i].staged_path)
			continue;
		if (invalidate_staged_photo_preview_handler)
			invalidate_staged_photo_preview_handler(*paths[i]);
		else if (invalidate_all_previews_handler) {
			invalidate_all_previews_handler();
			break;
		} else
			preview_cache.remove_staged_photo(*paths[i]);
	}
	if (const auto main = photo_deck.staged_main_index;
		main && *main < pending_photos.size()
		&& pending_photos[*main].staged_path) {
		photo_deck.staged_main_index = static_cast<std::size_t>(std::count_if(
			pending_photos.begin(),
			pending_photos.begin() + static_cast<std::ptrdiff_t>(*main),
			[](const auto& source) { return source.staged_path.has_value(); }));
	} else
		photo_deck.staged_main_index.reset();
	std::erase_if(pending_photos, [](const PendingPhotoSource& source) {
		return !source.staged_path.has_value();
	});
	if (photo_deck.staged_selected
		&& photo_deck.selected_index >= pending_photos.size()) {
		photo_deck.selected_index =
			pending_photos.empty() ? 0U : pending_photos.size() - 1U;
	}
	feedback.photo_message = localization.text(
		cleanup.failed() ? localization::MessageId::PhotosPendingCleanupPartial
						 : localization::MessageId::PhotosPendingCleared);
}

void PhotoCoordinator::remove_item_pending_photo(
	std::size_t pending_photo_index) {
	remove_pending_photo(item_form.pending_photos, item_form.photo_deck,
						 pending_photo_index);
}

void PhotoCoordinator::remove_storage_pending_photo(
	std::size_t pending_photo_index) {
	remove_pending_photo(storage_form.pending_photos, storage_form.photo_deck,
						 pending_photo_index);
}

void PhotoCoordinator::remove_pending_photo(
	std::vector<PendingPhotoSource>& pending_photos,
	ManagedPhotoDeckState& photo_deck,
	std::size_t pending_photo_index) {
	if (pending_photo_index >= pending_photos.size())
		return;

	std::vector<PendingPhotoSource> cleanup_sources;
	cleanup_sources.push_back(pending_photos[pending_photo_index]);
	PendingPhotoCleanupResult cleanup =
		cleanup_pending_photo_sources(cleanup_sources, session);
	feedback.clear_photo();
	feedback.photo_diagnostics = cleanup.diagnostics;
	if (cleanup.failed()) {
		PendingPhotoSource& source = pending_photos[pending_photo_index];
		source.diagnostics.insert(source.diagnostics.end(),
								  cleanup.diagnostics.begin(),
								  cleanup.diagnostics.end());
		feedback.photo_message = localization.text(
			localization::MessageId::PhotosPendingCleanupRetry);
		refresh_all();
		return;
	}

	if (pending_photos[pending_photo_index].staged_path.has_value()) {
		if (invalidate_staged_photo_preview_handler) {
			invalidate_staged_photo_preview_handler(
				*pending_photos[pending_photo_index].staged_path);
		} else {
			preview_cache.remove_staged_photo(
				*pending_photos[pending_photo_index].staged_path);
		}
	}
	pending_photos.erase(pending_photos.begin()
						 + static_cast<std::ptrdiff_t>(pending_photo_index));
	if (photo_deck.staged_main_index.has_value()) {
		if (*photo_deck.staged_main_index == pending_photo_index)
			photo_deck.staged_main_index.reset();
		else if (*photo_deck.staged_main_index > pending_photo_index)
			--(*photo_deck.staged_main_index);
	}
	if (photo_deck.staged_selected
		&& photo_deck.selected_index >= pending_photos.size()) {
		photo_deck.selected_index =
			pending_photos.empty() ? 0U : pending_photos.size() - 1U;
	}
	feedback.photo_message =
		localization.text(localization::MessageId::PhotosPendingRemoved);
	refresh_all();
}

void PhotoCoordinator::refresh_all() {
	if (refresh_all_handler)
		refresh_all_handler();
}
}	 // namespace shuba::ui
