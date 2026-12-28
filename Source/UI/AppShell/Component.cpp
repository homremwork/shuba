#include "UI/AppShell/Component.hpp"
#include "Platform/JpegXlPhotoCodec.hpp"
#include "UI/AppShell/ContentComponent.hpp"
#include "UI/AppShell/EditCoordinator.hpp"
#include "UI/AppShell/PreviewScheduler.hpp"
#include "UI/AppShell/RouteCoordinator.hpp"
#include "UI/Guide/GuideBook.hpp"
#include "UI/Guide/GuideExample.hpp"
#include "UI/Guide/GuideOverlay.hpp"
#include "UI/View/OperationPresentation.hpp"
#include "UI/View/Primitives/Palette.hpp"
#include "UI/View/SafeArea.hpp"
#include "UI/View/ScreenText.hpp"

#include "UI/Session/BackupRecoverySession.hpp"
#include "UI/Session/CatalogStartupSession.hpp"
#include "UI/Session/EntityEditSession.hpp"
#include "UI/Session/PhotoSession.hpp"
#include "UI/Session/StartupRecoverySession.hpp"

#include "Domain/Domain.hpp"

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string_view>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

namespace shuba::ui {

std::unique_ptr<platform::ContentStagingService>
OperationWorkerServiceFactory::make_content_staging_service() const {
	return std::make_unique<platform::JuceAndroidContentStagingService>();
}

std::unique_ptr<platform::SourceByteFingerprintService>
OperationWorkerServiceFactory::make_source_fingerprint_service() const {
	return std::make_unique<platform::JuceMd5SourceByteFingerprintService>();
}

std::unique_ptr<platform::SourceImageDecodeService>
OperationWorkerServiceFactory::make_source_decode_service() const {
	return std::make_unique<platform::JuceAndroidSourceImageDecodeService>();
}

std::unique_ptr<platform::InternalPhotoCodec>
OperationWorkerServiceFactory::make_internal_photo_codec() const {
	return std::make_unique<platform::JpegXlInternalPhotoCodec>();
}

std::unique_ptr<platform::JpegExportService>
OperationWorkerServiceFactory::make_jpeg_export_service() const {
	return std::make_unique<platform::JuceJpegExportService>();
}

std::unique_ptr<platform::ZipArchiveService>
OperationWorkerServiceFactory::make_zip_archive_service() const {
	return std::make_unique<platform::JuceZipArchiveService>();
}

std::unique_ptr<platform::DocumentExportService>
OperationWorkerServiceFactory::make_document_export_service() const {
	return std::make_unique<platform::JuceAndroidDocumentExportService>();
}

core::StableIdentifier ShellIdentifierSource::next_stable_identifier() {
	return random_identifiers.next_stable_identifier();
}

core::OperationIdentifier ShellIdentifierSource::next_operation_identifier() {
	return random_identifiers.next_operation_identifier();
}

core::EpochMilliseconds ShellClock::now() const {
	return core::SystemClock{}.now();
}

Component::Component(CatalogSessionState session_state,
					 PlatformServices platform_services)
	: session(std::move(session_state))
	, path_provider(platform_services.path_provider)
	, android_previous_exit_service(
		  platform_services.android_previous_exit_service)
	, localization(platform_services.localization)
	, app_version(std::move(platform_services.app_version))
	, platform_name(std::move(platform_services.platform_name))
	, debug_demo_seed_enabled(platform_services.debug_demo_seed_enabled)
	, document_export_service(platform_services.document_export
								  ? *platform_services.document_export
								  : android_document_export)
	, document_import_service(platform_services.document_import
								  ? *platform_services.document_import
								  : android_document_import)
	, internal_photo_codec(platform_services.internal_photo_codec)
	, content(std::make_unique<ContentComponent>()) {
	setLookAndFeel(&theme);
	setOpaque(true);
	setWantsKeyboardFocus(true);
	setSize(480, 720);

	chrome = std::make_unique<ChromeComponent>(
		ChromeComponent::Callbacks{
			.catalog_search_changed =
				[this] {
		scroll_history.forget(RootDestination::Catalog);
		catalog_filter_state.catalog_list = {};
		schedule_content_refresh();
	},
			.storage_search_changed =
				[this] {
		scroll_history.forget(RootDestination::Storages);
		catalog_filter_state.storage_list = {};
		schedule_content_refresh();
	},
			.catalog_clear =
				[this] {
		scroll_history.forget(RootDestination::Catalog);
		catalog_filter_state.catalog_list = {};
		chrome->clear_catalog_query_without_notification();
		refresh_content();
	},
			.catalog_filter		   = [this] { open_filters(); },
			.catalog_apply_filters = [this] { apply_catalog_filters(); },
			.catalog_clear_filters =
				[this] {
		catalog_filter_state.clear_draft(route.destination);
		refresh_all();
	},
			.catalog_close_filters = [this] { close_catalog_filters(); },
			.storage_clear =
				[this] {
		scroll_history.forget(RootDestination::Storages);
		catalog_filter_state.storage_list = {};
		chrome->clear_storage_query_without_notification();
		refresh_content();
	},
			.back		 = [this] { (void)handle_system_back(); },
			.guide		 = [this] { show_guide(false); },
			.form_cancel = [this] { (void)handle_system_back(); },
			.form_save =
				[this] {
		if (edit_coordinator == nullptr || route.reviewing_discard
			|| photo_confirmation_pending() || tag_clear_pending())
			return;
		if (route.destination == RootDestination::ItemForm)
			edit_coordinator->save_item_form();
		else if (route.destination == RootDestination::StorageForm)
			edit_coordinator->save_storage_form();
		else if (route.destination == RootDestination::Settings)
			save_settings();
	},
			.select_catalog = [this] { select_root(RootDestination::Catalog); },
			.select_storages =
				[this] { select_root(RootDestination::Storages); },
			.select_add	 = [this] { select_root(RootDestination::Add); },
			.select_more = [this] { select_root(RootDestination::More); }},
		localization);
	addAndMakeVisible(*chrome);
	shell_operation_progress =
		std::make_unique<ShellOperationProgressComponent>(
			[this] { request_shell_operation_cancellation(); });
	addChildComponent(*shell_operation_progress);
	shell_operation_runner =
		std::make_unique<OperationRunner>(OperationRunner::Dependencies{
			.operation_gate			= ui_operation_gate,
			.worker_service_factory = shell_operation_worker_services,
			.progress =
				[this](std::uint64_t generation, OperationProgress update) {
		apply_shell_operation_progress(generation, std::move(update));
	},
			.failure = [this](ShellOperationJobType job_type,
							  std::uint64_t generation, std::string failure) {
		apply_shell_operation_failure(job_type, generation, std::move(failure));
	}});

	photo_coordinator =
		std::make_unique<PhotoCoordinator>(PhotoCoordinator::Dependencies{
			.session					= session,
			.route						= route,
			.item_form					= item_form,
			.storage_form				= storage_form,
			.feedback					= feedback,
			.photo_display				= photo_display,
			.preview_cache				= preview_cache,
			.identifiers				= edit_identifiers,
			.clock						= edit_clock,
			.operation_gate				= ui_operation_gate,
			.photo_selection_service	= platform_services.photo_selection
											  ? *platform_services.photo_selection
											  : photo_selection_service,
			.document_export_service	= document_export_service,
			.content_staging_service	= content_staging_service,
			.source_fingerprint_service = source_fingerprint_service,
			.source_decode_service		= source_decode_service,
			.jpeg_export_service		= jpeg_export_service,
			.internal_photo_codec		= internal_photo_codec,
			.progress_events			= progress_events,
			.cancellation_token			= never_cancelled,
			.shell_operation_runner		= *shell_operation_runner,
			.shell_operation_state		= shell_operation,
			.localization				= localization,
			.invalidate_all_previews	= [this] { invalidate_all_previews(); },
			.invalidate_internal_photo_preview =
				[this](const core::StableIdentifier& photo_id) {
		invalidate_internal_photo_preview(photo_id);
	},
			.invalidate_staged_photo_preview =
				[this](const std::filesystem::path& staged_path) {
		invalidate_staged_photo_preview(staged_path);
	},
			.refresh_all = [this] { refresh_all(); },
			.begin_shell_operation =
				[this](ShellOperationJobType job_type,
					   std::uint64_t generation) {
		begin_shell_operation(job_type, generation);
	},
			.complete_shell_operation = [this] {
		complete_shell_operation();
	}});

	preview_scheduler =
		std::make_unique<PreviewScheduler>(PreviewScheduler::Dependencies{
			.session				 = session,
			.photo_display			 = photo_display,
			.preview_cache			 = preview_cache,
			.internal_photo_codec	 = internal_photo_codec,
			.source_decode_service	 = source_decode_service,
			.jpeg_export_service	 = jpeg_export_service,
			.document_export_service = document_export_service,
			.localization			 = localization,
			.refresh_content		 = [this] { schedule_content_refresh(); },
			.preview_ready			 = [this](ImagePreviewSize size) {
		  preview_ready(size);
	}});

	route_coordinator = std::make_unique<RouteCoordinator>(
		RouteCoordinator::Dependencies{
			.session		= session,
			.route			= route,
			.backup			= backup,
			.feedback		= feedback,
			.photo_display	= photo_display,
			.cleanup_item_pending_photos =
				[this] { cleanup_item_pending_photos(); },
			.cleanup_storage_pending_photos =
				[this] { cleanup_storage_pending_photos(); },
			.refresh_all = [this] { refresh_all(); }});

	edit_coordinator =
		std::make_unique<EditCoordinator>(EditCoordinator::Dependencies{
			.session					= session,
			.route						= route,
			.item_form					= item_form,
			.storage_form				= storage_form,
			.feedback					= feedback,
			.identifiers				= edit_identifiers,
			.clock						= edit_clock,
			.operation_gate				= ui_operation_gate,
			.content_staging_service	= content_staging_service,
			.source_fingerprint_service = source_fingerprint_service,
			.source_decode_service		= source_decode_service,
			.internal_photo_codec		= internal_photo_codec,
			.shell_operation_runner		= *shell_operation_runner,
			.shell_operation_state		= shell_operation,
			.localization				= localization,
			.editors					= editors,
			.cleanup_item_pending_photos =
				[this] { cleanup_item_pending_photos(); },
			.cleanup_storage_pending_photos =
				[this] { cleanup_storage_pending_photos(); },
			.invalidate_staged_photo_preview =
				[this](const std::filesystem::path& path) {
		invalidate_staged_photo_preview(path);
	},
			.refresh_all	 = [this] { refresh_all(); },
			.refresh_content = [this] { refresh_content(); },
			.begin_shell_operation =
				[this](ShellOperationJobType job_type,
					   std::uint64_t generation) {
		begin_shell_operation(job_type, generation);
	},
			.complete_shell_operation = [this] {
		complete_shell_operation();
	}});
	screen_renderer = std::make_unique<ScreenRenderer>(
		ScreenRenderer::Dependencies{
			.session = session,
			.route = route,
			.catalog_filter_state = catalog_filter_state,
			.item_form = item_form,
			.storage_form = storage_form,
			.feedback = feedback,
			.backup = backup,
			.photo_display = photo_display,
			.preview_cache = preview_cache,
			.shell_operation_state = shell_operation,
			.localization = localization,
			.content = *content,
			.editors = editors,
			.queries = ScreenRenderer::Queries{
				.catalog_query = [this] {
					return chrome != nullptr ? chrome->catalog_query()
									 : std::string{};
				},
				.storage_query = [this] {
					return chrome != nullptr ? chrome->storage_query()
									 : std::string{};
				}},
			.actions = ScreenRenderer::Actions{
				.select_root = [this](RootDestination destination_value) {
					select_root(destination_value);
				},
				.show_guides = [this] {show_guide(true);},
				.continue_editing = [this] {
					if (route.reviewing_discard)
						(void)handle_system_back();
				},
				.discard_changes = [this] {
					if (route.reviewing_discard && !shell_operation.active() && route_coordinator)
						route_coordinator->return_from_form(
							route.form_return_destination.value_or(RootDestination::Catalog));
				},
                .open_item_detail = [this](core::StableIdentifier item_id) {
					open_item_detail(std::move(item_id));
				},
				.open_storage_detail =
					[this](core::StableIdentifier storage_id) {
						open_storage_detail(std::move(storage_id));
					},
				.open_report_record = [this](const auto& owner, const auto& photo_id) {
					if (route_coordinator && !shell_operation.active())
						route_coordinator->open_report_record(owner,photo_id);
				},
				.open_photo_viewer =
					[this](const domain::PhotoOwner& owner,
						   const std::optional<core::StableIdentifier>& photo_id) {
						open_photo_viewer(owner, photo_id);
					},
				.open_new_item_form =
					[this](std::optional<core::StableIdentifier> storage_id) {
						if (edit_coordinator != nullptr)
							edit_coordinator->open_new_item_form(
								std::move(storage_id));
					},
				.open_existing_item_form =
					[this](core::StableIdentifier item_id) {
						if (edit_coordinator != nullptr)
							edit_coordinator->open_existing_item_form(
								std::move(item_id));
					},
				.open_new_storage_form =
					[this](std::optional<core::StableIdentifier> parent_id) {
						if (edit_coordinator != nullptr)
							edit_coordinator->open_new_storage_form(
								std::move(parent_id));
					},
				.open_existing_storage_form =
					[this](core::StableIdentifier storage_id) {
						if (edit_coordinator != nullptr)
							edit_coordinator->open_existing_storage_form(
								std::move(storage_id));
					},
				.request_add_photos = [this](const domain::PhotoOwner& owner) {
					request_add_photos(owner);
				},
				.request_add_pending_item_photos = [this] {
					request_add_pending_item_photos();
				},
				.request_add_pending_storage_photos = [this] {
					request_add_pending_storage_photos();
				},
				.request_export_photo =
					[this](const core::StableIdentifier& photo_id) {
						request_export_photo(photo_id);
					},
				.request_export_backup = [this] { request_export_archive(false); },
				.request_export_diagnostic_archive = [this] {
					request_export_archive(true);
				},
				.request_import_backup = [this] { request_import_backup(); },
				.retry_normal_startup = [this] { retry_normal_startup(); },
				.confirm_staged_backup_import = [this] {
					confirm_staged_backup_import();
				},
				.discard_staged_backup_import = [this] { discard_staged_backup_import(); },
				.request_local_catalog = [this](std::optional<std::size_t> index) {
					request_local_catalog(index);
				},
				.cleanup_item_pending_photos = [this] {
					cleanup_item_pending_photos();
				},
				.cleanup_storage_pending_photos = [this] {
					cleanup_storage_pending_photos();
				},
				.remove_item_pending_photo = [this](std::size_t index) {
					remove_item_pending_photo(index);
				},
				.remove_storage_pending_photo = [this](std::size_t index) {
					remove_storage_pending_photo(index);
				},
				.set_item_pending_photo_as_main = [this](std::size_t index) {
					if (edit_coordinator != nullptr)
							edit_coordinator->set_item_pending_photo_as_main(index);
				},
				.set_storage_pending_photo_as_main = [this](std::size_t index) {
					if (edit_coordinator != nullptr)
							edit_coordinator->set_storage_pending_photo_as_main(index);
				},
				.request_delete_photo =
					[this](const core::StableIdentifier& photo_id) {
						request_delete_photo_confirmation(photo_id);
					},
				.confirm_delete_photo =
					[this](const core::StableIdentifier& photo_id) {
						confirm_delete_photo(photo_id);
					},
				.cancel_delete_photo = [this] {
					cancel_delete_photo_confirmation();
				},
				.show_catalog_storages = [this] { show_catalog_storages(); },
				.reset_search = [this] { reset_search(); },
				.request_set_main_photo=[this](const auto& id){
                    if(photo_coordinator)photo_coordinator->request_set_main_photo(id);
                },
                .request_internal_preview =
					[this](core::StableIdentifier photo_id,
						   ImagePreviewSize target_size,
						   ImagePreviewRequestPriority priority) {
						request_internal_preview_async(
							std::move(photo_id), target_size, priority);
					},
				.request_staged_preview =
					[this](PendingPhotoSource source,
						   ImagePreviewSize target_size,
						   ImagePreviewRequestPriority priority) {
						request_staged_preview_async(
							std::move(source), target_size, priority);
					},
				.preview_failure_message =
					[this](const ImagePreviewRequestIdentity& identity) {
						return preview_failure_message(identity);
					},
				.request_photo_display = [this](core::StableIdentifier photo_id) {
					request_photo_display_async(std::move(photo_id));
				},
				.refresh_all = [this] { refresh_all(); },
				.refresh_content = [this] { refresh_content(); }}});

	viewport.setViewedComponent(content.get(), false);
	viewport.setScrollBarsShown(true, false);
	viewport.setScrollBarThickness(4);
	viewport.setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::nonHover);
	addAndMakeVisible(viewport);

	refresh_all();
	clear_controlled_startup_attempt_marker();
	if (show_first_run_guide(session))
		show_guide(false);
}

Component::~Component() {
	stopTimer();
	const std::shared_ptr<CallbackLifetimeToken> picker_lifetime =
		std::move(document_picker_callback_lifetime);
	if (picker_lifetime != nullptr)
		picker_lifetime->invalidate_and_wait();
	photo_coordinator.reset();
	edit_coordinator.reset();
	if (shell_operation_runner != nullptr)
		shell_operation_runner->stop();
	shell_operation_runner.reset();
	preview_scheduler.reset();
	setLookAndFeel(nullptr);
}

void Component::show_guide(bool directory) {
	if (!chrome || shell_operation.active() || (guide && guide->isVisible()))
		return;

	if (!guide) {
		guide = std::make_unique<GuideOverlay>(
			localization,
			GuideOverlay::Callbacks{.locate = [this](GuideTarget target) {
			return reveal_guide_target(*chrome, viewport, target);
		}, .dismissed = [this](GuideExit exit) {
			if (exit == GuideExit::RestorePosition)
				viewport.setViewPosition(0, scroll_before_guide);
			chrome->setAccessible(true);
			viewport.setAccessible(true);
			if (isShowing())
				grabKeyboardFocus();
		}, .control = [this](GuideTarget target) {
			if (auto* control = find_guide_target(*chrome, target))
				return control;
			return content ? find_guide_target(*content, target) : nullptr;
		}});
		addChildComponent(*guide);
	}
	scroll_before_guide = viewport.getViewPositionY();
	if (isShowing())
		grabKeyboardFocus();
	chrome->setAccessible(false);
	viewport.setAccessible(false);
	guide->layout(getLocalBounds(),
				  fullscreen_safe_content_bounds(*this).reduced(10));
	guide->open(
		guide_page(session, route, catalog_filter_state, item_form,
				   storage_form, photo_display, backup, feedback.edit_warning),
		directory);
}

void Component::paint(juce::Graphics& graphics) {
	graphics.fillAll(background_colour());
}

void Component::resized() {
	const auto safe = fullscreen_safe_content_bounds(*this).reduced(10);
	auto bounds		= safe;
	if (chrome != nullptr) {
		chrome->setBounds(getLocalBounds());
		bounds = chrome->layout_shell(bounds);
	}
	if (shell_operation_progress != nullptr && shell_operation.active()) {
		shell_operation_progress->setBounds(bounds.removeFromTop(
			ShellOperationProgressComponent::preferred_height));
		bounds.removeFromTop(6);
	} else if (shell_operation_progress != nullptr) {
		shell_operation_progress->setBounds(0, 0, 0, 0);
	}
	viewport.setBounds(bounds);
	if (content) {
		content->set_viewport_height_hint(bounds.getHeight());
		content->setSize(viewport.getWidth(), content->getHeight());
	}
	if (guide)
		guide->layout(getLocalBounds(), safe);
}

ManagedPhotoDeckState* Component::pending_photo_clear() noexcept {
	if (route.destination == RootDestination::ItemForm
		&& item_form.photo_deck.confirming_clear)
		return &item_form.photo_deck;
	if (route.destination == RootDestination::StorageForm
		&& storage_form.photo_deck.confirming_clear)
		return &storage_form.photo_deck;
	return nullptr;
}

bool Component::photo_confirmation_pending() noexcept {
	return pending_photo_clear() != nullptr
		   || photo_display.pending_delete_photo_id.has_value();
}

bool Component::tag_clear_pending() const noexcept {
	return (route.destination == RootDestination::ItemForm
			&& item_form.confirm_clear_tags)
		   || (route.destination == RootDestination::StorageForm
			   && storage_form.confirm_clear_tags);
}

bool Component::handle_system_back() {
	if (guide && guide->handle_back())
		return true;
	if (route_coordinator == nullptr)
		return false;

	const bool selected_viewer_owner_is_item =
		route.selected_photo_owner.has_value()
		&& route.selected_photo_owner->type == domain::PhotoOwnerType::Item;
	const bool selected_viewer_owner_is_storage =
		route.selected_photo_owner.has_value()
		&& route.selected_photo_owner->type == domain::PhotoOwnerType::Storage;
	const BackDecision decision = decide_back_navigation(BackNavigationState{
		.destination				  = route.destination,
		.shell_operation_active		  = shell_operation.active(),
		.session_fatal				  = session.fatal(),
		.catalog_filter_panel_visible = catalog_filter_state.panel_visible,
		.photo_deletion_confirmation_pending = photo_confirmation_pending(),
		.tag_clear_confirmation_pending		 = tag_clear_pending(),
		.selected_viewer_owner_is_item		 = selected_viewer_owner_is_item,
		.selected_viewer_owner_is_storage	 = selected_viewer_owner_is_storage,
		.staged_import_confirmation_pending =
			backup.pending_import_staging.has_value(),
		.viewing_local_copies = backup.history.has_value(),
		.contextual_return_available =
			!route.contextual_return_locations.empty(),
		.form_has_changes =
			route.destination == RootDestination::Settings
				? editors.settings_fields()
					  != catalog_settings_fields(session.settings)
				: edit_coordinator && edit_coordinator->has_unsaved_changes(),
		.reviewing_discard = route.reviewing_discard,
		.form_return_destination =
			route.form_return_destination.value_or(RootDestination::Catalog)});
	if (!decision.consumed())
		return false;

	if (decision.action == BackAction::CancelBackupReview) {
		discard_staged_backup_import();
		return true;
	}
	if (decision.action == BackAction::CloseBackupHistory) {
		backup				= {};
		backup.reveal_start = true;
		feedback.clear_backup();
		refresh_all();
		return true;
	}
	if (decision.action == BackAction::CloseCatalogFilterPanel) {
		close_catalog_filters();
		return true;
	}
	if (decision.action == BackAction::CancelTagClear) {
		if (route.destination == RootDestination::ItemForm)
			item_form.confirm_clear_tags = false;
		else
			storage_form.confirm_clear_tags = false;
		refresh_all();
		return true;
	}
	if (decision.action == BackAction::CancelPhotoDeletion) {
		if (auto* deck = pending_photo_clear()) {
			deck->confirming_clear = false;
			refresh_all();
		} else
			cancel_delete_photo_confirmation();
		return true;
	}

	return route_coordinator->handle_system_back(decision);
}

void Component::handle_application_suspended() {
	stopTimer();
	content_refresh_pending = false;
	if (content)
		content->release_thumbnails();
	if (preview_scheduler != nullptr)
		preview_scheduler->release_disposable_preview_memory();
	else
		preview_cache.clear();
}

void Component::handle_application_resumed() {
	if (preview_scheduler != nullptr)
		schedule_content_refresh();
}

void Component::select_root(RootDestination destination_value) {
	if (shell_operation.active() || route_coordinator == nullptr)
		return;
	if (catalog_filter_state.panel_visible)
		catalog_filter_state.close_panel();
	if (destination_value == RootDestination::Settings) {
		if (!session.ready_for_browsing()
			|| route.destination != RootDestination::More)
			return;
		editors.load_settings(session.settings);
	}
	route_coordinator->select_root(destination_value);
}

void Component::save_settings() {
	using Issue	  = CatalogSettingsIssue;
	using Message = localization::MessageId;
	if (route.destination != RootDestination::Settings
		|| route.reviewing_discard || shell_operation.active())
		return;
	const auto fields	 = editors.settings_fields();
	route.settings_issue = validate_catalog_settings(fields);
	if (route.settings_issue != Issue::None) {
		refresh_all();
		editors.reveal(route.settings_issue == Issue::Currency
						   ? editors.settings_currency
						   : editors.settings_quality);
		return;
	}
	if (!session.ready_for_browsing() || !session.catalog_id) {
		route.settings_issue		 = Issue::Unavailable;
		feedback.reveal_edit_message = true;
		refresh_all();
		return;
	}
	const auto submission = shell_operation_runner->submit_settings(
		{.root		 = session.paths->active_catalog_root,
		 .catalog_id = *session.catalog_id,
		 .expected	 = session.settings,
		 .fields	 = fields},
		[this](OperationRunner::CompletionResult completion) {
		if (shell_operation.generation != completion.generation
			|| shell_operation.job_type != completion.job_type)
			return;
		shell_operation.state = ShellOperationState::Applying;
		auto result =
			std::get<CatalogSettingsResult>(std::move(completion.value));
		if (result.saved) {
			session.settings = std::move(*result.saved);
			route_coordinator->return_from_form(RootDestination::More);
			feedback.edit_message = localization.text(
				result.diagnostics.empty() ? Message::SettingsSaved
										   : Message::SettingsSavedWarning);
			for (auto& diagnostic : result.diagnostics)
				feedback.edit_diagnostics.push_back(
					{.severity = diagnostic.severity,
					 .code	   = std::move(diagnostic.code),
					 .message  = std::move(diagnostic.message),
					 .technical_details =
						 std::move(diagnostic.technical_details)});
		} else {
			route.settings_issue = result.issue;
		}
		feedback.reveal_edit_message = true;
		complete_shell_operation();
	});
	if (!submission.accepted) {
		route.settings_issue		 = Issue::Busy;
		feedback.reveal_edit_message = true;
		refresh_all();
		return;
	}
	begin_shell_operation(ShellOperationJobType::SaveSettings,
						  submission.generation);
}

void Component::open_item_detail(core::StableIdentifier item_id) {
	if (!shell_operation.active() && route_coordinator != nullptr)
		route_coordinator->open_item_detail(std::move(item_id));
}

void Component::open_storage_detail(core::StableIdentifier storage_id) {
	if (!shell_operation.active() && route_coordinator != nullptr)
		route_coordinator->open_storage_detail(std::move(storage_id));
}

void Component::open_photo_viewer(
	const domain::PhotoOwner& owner,
	const std::optional<core::StableIdentifier>& requested_photo_id) {
	if (!shell_operation.active() && route_coordinator != nullptr)
		route_coordinator->open_photo_viewer(owner, requested_photo_id);
}

void Component::request_add_photos(const domain::PhotoOwner& owner) {
	if (photo_coordinator != nullptr)
		photo_coordinator->request_add_photos(owner);
}

void Component::request_add_pending_item_photos() {
	if (photo_coordinator != nullptr)
		photo_coordinator->request_add_pending_item_photos();
}

void Component::request_add_pending_storage_photos() {
	if (photo_coordinator != nullptr)
		photo_coordinator->request_add_pending_storage_photos();
}

void Component::request_export_photo(
	const core::StableIdentifier& photo_id) {
	if (!shell_operation.active() && photo_coordinator != nullptr)
		photo_coordinator->request_export_photo(photo_id);
}

void Component::request_delete_photo_confirmation(
	const core::StableIdentifier& photo_id) {
	if (!shell_operation.active() && photo_coordinator != nullptr)
		photo_coordinator->request_delete_photo_confirmation(photo_id);
}

void Component::confirm_delete_photo(
	const core::StableIdentifier& photo_id) {
	if (!shell_operation.active() && photo_coordinator != nullptr)
		photo_coordinator->confirm_delete_photo(photo_id);
}

void Component::cancel_delete_photo_confirmation() {
	if (!shell_operation.active() && photo_coordinator != nullptr)
		photo_coordinator->cancel_delete_photo_confirmation();
}

void Component::cleanup_item_pending_photos() {
	if (!shell_operation.active() && photo_coordinator != nullptr)
		photo_coordinator->cleanup_item_pending_photos();
}

void Component::cleanup_storage_pending_photos() {
	if (!shell_operation.active() && photo_coordinator != nullptr)
		photo_coordinator->cleanup_storage_pending_photos();
}

void Component::remove_item_pending_photo(
	std::size_t pending_photo_index) {
	if (!shell_operation.active() && photo_coordinator != nullptr)
		photo_coordinator->remove_item_pending_photo(pending_photo_index);
}

void Component::remove_storage_pending_photo(
	std::size_t pending_photo_index) {
	if (!shell_operation.active() && photo_coordinator != nullptr)
		photo_coordinator->remove_storage_pending_photo(pending_photo_index);
}

void Component::reset_search() {
	scroll_history.forget(route.destination);
	if (route.destination == RootDestination::Storages) {
		chrome->clear_storage_query_without_notification();
		const auto order = catalog_filter_state.storage_filters.order;
		catalog_filter_state.storage_filters = {.order = order};
		catalog_filter_state.storage_list	 = {};
	} else {
		chrome->clear_catalog_query_without_notification();
		catalog_filter_state.applied	   = {};
		catalog_filter_state.draft		   = {};
		catalog_filter_state.catalog_list  = {};
		catalog_filter_state.panel_visible = false;
	}
	refresh_all();
}

void Component::show_catalog_storages() {
	scroll_history.forget(RootDestination::Storages);
	chrome->use_catalog_query_for_storages();
	catalog_filter_state.storage_filters = {
		.include_archived = catalog_filter_state.applied.include_archived,
		.photo_presence	  = catalog_filter_state.applied.photo_presence,
		.order			  = catalog_filter_state.order};
	catalog_filter_state.storage_list = {};
	select_root(RootDestination::Storages);
}

void Component::open_filters() {
	if (!supports_filters(route.destination)
		|| catalog_filter_state.panel_visible)
		return;
	schedule_catalog_search_focus_release();
	catalog_filter_state.open_panel(route.destination);
	refresh_all();
}

void Component::apply_catalog_filters() {
	if (!supports_filters(route.destination)
		|| !catalog_filter_state.panel_visible)
		return;
	scroll_history.forget(route.destination);
	catalog_filter_state.apply_draft(route.destination);
	refresh_all();
	schedule_catalog_search_focus_release();
}

void Component::close_catalog_filters() {
	catalog_filter_state.close_panel();
	refresh_all();
	schedule_catalog_search_focus_release();
}

void Component::release_catalog_search_focus() {
	// A delayed focus release can arrive after opening a guide or switching
	// screens. Do not steal focus from the new layer or an editor.
	if (!supports_filters(route.destination) || (guide && guide->isVisible()))
		return;
	if (chrome && chrome->release_search_focus() && isShowing())
		grabKeyboardFocus();
}

void Component::schedule_catalog_search_focus_release() {
	release_catalog_search_focus();
	juce::Component::SafePointer<Component> safe_this{this};
	juce::MessageManager::callAsync([safe_this] {
		if (safe_this != nullptr)
			safe_this->release_catalog_search_focus();
	});
}

juce::String Component::catalog_draft_result_count_text() const {
	if (route.destination == RootDestination::Storages) {
		const auto count = catalog::count_storage_matches(
			session.search_index,
			chrome != nullptr ? chrome->storage_query() : std::string{},
			catalog_filter_state.storage_draft);
		return juce_text(localization.result_count(count));
	}
	catalog::CatalogSearchOptions options{
		.include_storage_results_for_empty_query = true};
	const auto count = catalog::count_catalog_matches(
		session.search_index,
		chrome != nullptr ? chrome->catalog_query() : std::string{},
		catalog_filter_state.draft, options);
	return juce_text(localization.result_count(count));
}

void Component::request_internal_preview_async(
	core::StableIdentifier photo_id, ImagePreviewSize target_size,
	ImagePreviewRequestPriority priority) {
	if (preview_scheduler != nullptr)
		preview_scheduler->enqueue_internal_preview(std::move(photo_id),
													target_size, priority);
}

void Component::request_staged_preview_async(
	PendingPhotoSource source, ImagePreviewSize target_size,
	ImagePreviewRequestPriority priority) {
	if (preview_scheduler != nullptr)
		preview_scheduler->enqueue_staged_preview(std::move(source),
												  target_size, priority);
}

void Component::begin_shell_operation(ShellOperationJobType job_type,
											  std::uint64_t generation) {
	shell_operation.generation = generation;
	shell_operation.state	   = ShellOperationState::Running;
	shell_operation.job_type   = job_type;
	shell_operation.operation_id.reset();
	shell_operation.latest_progress.reset();
	update_shell_operation_progress_surface();
	refresh_all();
}

void Component::complete_shell_operation() {
	const auto completed  = shell_operation.job_type;
	shell_operation.state = ShellOperationState::Idle;
	shell_operation.job_type.reset();
	shell_operation.operation_id.reset();
	shell_operation.latest_progress.reset();
	update_shell_operation_progress_surface();
	refresh_all();
	// A photo-first draft can start above the album. Bring the outcome
	// into view only when the user would otherwise miss it.
	if (content
		&& (completed == ShellOperationJobType::PendingItemStaging
			|| completed == ShellOperationJobType::PendingStorageStaging
			|| completed == ShellOperationJobType::PhotoSetMain
			|| completed == ShellOperationJobType::PhotoDelete
			|| completed == ShellOperationJobType::DirectImport
			|| completed == ShellOperationJobType::JpegExport)) {
		if (auto* outcome =
				find_guide_target(*content, GuideTarget::PhotoResult)) {
			const auto row =
				content->getLocalArea(outcome, outcome->getLocalBounds());
			if (!viewport.getViewArea().contains(row))
				viewport.setViewPosition(0, std::max(0, row.getY() - 54));
		}
	}
}

void Component::apply_shell_operation_failure(
	ShellOperationJobType job_type, std::uint64_t generation,
	std::string details) {
	if (!shell_operation.active() || shell_operation.generation != generation
		|| shell_operation.job_type != job_type) {
		return;
	}

	const core::Diagnostic diagnostic{
		.severity = core::DiagnosticSeverity::WriteBlockingError,
		.code	  = "shell_operation_worker_failed",
		.message =
			localization.text(localization::MessageId::ShellOperationFailed),
		.technical_details = std::move(details)};
	const std::string message =
		localization.text(localization::MessageId::ShellOperationFailed);
	if (job_type == ShellOperationJobType::SaveSettings) {
		route.settings_issue		 = CatalogSettingsIssue::WriteFailed;
		feedback.reveal_edit_message = true;
	} else if (job_type == ShellOperationJobType::PhotoSetMain
			   || job_type == ShellOperationJobType::PhotoDelete
			   || job_type == ShellOperationJobType::JpegExport
			   || job_type == ShellOperationJobType::DirectImport
			   || job_type == ShellOperationJobType::PendingItemStaging
			   || job_type == ShellOperationJobType::PendingStorageStaging
			   || job_type == ShellOperationJobType::ItemSaveWithPendingPhotos
			   || job_type
					  == ShellOperationJobType::StorageSaveWithPendingPhotos) {
		feedback.clear_photo();
		feedback.photo_diagnostics = {diagnostic};
		feedback.photo_message	   = message;
	} else {
		backup.reveal_start			= true;
		feedback.backup_warning		= true;
		feedback.backup_diagnostics = {diagnostic};
		feedback.backup_message		= message;
	}
	complete_shell_operation();
}

void Component::request_shell_operation_cancellation() {
	if (!shell_operation.can_cancel() || shell_operation_runner == nullptr)
		return;
	shell_operation.state = ShellOperationState::CancellationRequested;
	shell_operation_runner->request_cancellation();
	update_shell_operation_progress_surface();
}

void Component::apply_shell_operation_progress(std::uint64_t generation,
											   OperationProgress update) {
	if (shell_operation.generation != generation
		|| shell_operation.state != ShellOperationState::Running)
		return;
	shell_operation.operation_id	= update.event.operation_id;
	shell_operation.latest_progress = std::move(update);
	update_shell_operation_progress_surface();
}

void Component::update_shell_operation_progress_surface() {
	if (shell_operation_progress == nullptr)
		return;
	// Begin and completion already lay out the shell. A progress tick
	// updates just the persistent banner, even while the user is scrolling.
	shell_operation_progress->update_model(
		operation_progress_model(shell_operation, localization));
}

std::optional<juce::String> Component::preview_failure_message(
	const ImagePreviewRequestIdentity& identity) const {
	return preview_scheduler == nullptr
			   ? std::nullopt
			   : preview_scheduler->failure_message(identity);
}

void Component::request_photo_display_async(
	core::StableIdentifier photo_id) {
	if (preview_scheduler != nullptr)
		preview_scheduler->enqueue_display(std::move(photo_id));
}

void Component::invalidate_preview_failure(
	const ImagePreviewRequestIdentity& identity) {
	if (preview_scheduler != nullptr)
		preview_scheduler->clear_failure(identity);
}

void Component::invalidate_all_previews() {
	if (preview_scheduler != nullptr)
		preview_scheduler->invalidate_all();
	else
		preview_cache.clear();
}

void Component::invalidate_internal_photo_preview(
	const core::StableIdentifier& photo_id) {
	if (preview_scheduler != nullptr)
		preview_scheduler->invalidate_internal_photo(photo_id);
	else
		preview_cache.remove_internal_photo(photo_id);
}

void Component::invalidate_staged_photo_preview(
	const std::filesystem::path& staged_path) {
	if (preview_scheduler != nullptr)
		preview_scheduler->invalidate_staged_photo(staged_path);
	else
		preview_cache.remove_staged_photo(staged_path);
}

void Component::schedule_content_refresh() {
	content_refresh_pending = true;
	startTimer(85);
}

void Component::preview_ready(ImagePreviewSize size) {
	if (size == list_preview_target_size
		|| size == compact_storage_preview_target_size) {
		// Batch completions without postponing a pending search refresh.
		if (!isTimerRunning())
			startTimer(32);
		return;
	}
	if (route.destination == RootDestination::Catalog
		|| route.destination == RootDestination::Storages
		|| route.destination == RootDestination::More
		|| route.destination == RootDestination::Settings
		|| route.destination == RootDestination::Add
		|| route.destination == RootDestination::BackupRecovery)
		return;
	schedule_content_refresh();
}

void Component::timerCallback() {
	stopTimer();
	if (std::exchange(content_refresh_pending, false))
		refresh_content();
	else if (content)
		content->refresh_thumbnails();
}

void Component::refresh_all() {
	stopTimer();
	content_refresh_pending = false;
	refresh_controls();
	refresh_content();
	resized();
	repaint();
}

void Component::clear_controlled_startup_attempt_marker() {
	if (!session.paths.has_value()
		|| session.source
			   == CatalogSessionStartupSource::StartupCrashSafeMode) {
		return;
	}

	StartupRecoveryFileResult cleared =
		clear_startup_attempt_marker(*session.paths);
	session.startup_diagnostics.insert(session.startup_diagnostics.end(),
									   cleared.diagnostics.begin(),
									   cleared.diagnostics.end());
}

void Component::refresh_controls() {
	if (edit_coordinator)
		edit_coordinator->refresh_save_warning();
	if (session.fatal())
		route.destination = RootDestination::BackupRecovery;

	if (chrome != nullptr && screen_renderer != nullptr) {
		const juce::String draft_result_count =
			catalog_filter_state.panel_visible
				? catalog_draft_result_count_text()
				: juce::String{};
		chrome->update_model(ChromeComponent::Model{
			.destination				= route.destination,
			.item_form_mode				= item_form.mode,
			.storage_form_mode			= storage_form.mode,
			.title						= screen_renderer->screen_title(),
			.demo_catalog_active		= session.demo_catalog_active,
			.catalog_draft_result_count = draft_result_count,
			.session_fatal				= session.fatal(),
			.shell_operation_active		= shell_operation.active(),
			.catalog_filters_active =
				route.destination == RootDestination::Storages
					? has_storage_filters(catalog_filter_state.storage_filters)
					: has_catalog_filters(catalog_filter_state.applied),
			.catalog_filter_panel_visible = catalog_filter_state.panel_visible,
			.reviewing_discard			  = route.reviewing_discard,
			.save_warning				  = feedback.edit_warning,
			.form_confirmation =
				photo_confirmation_pending() || tag_clear_pending(),
			.reviewing_backup = backup.detail_open()});
	}
}

void Component::refresh_content() {
	const auto scroll_to = scroll_history.transition(
		route, catalog_filter_state.panel_visible, viewport.getViewPositionY());
	if (scroll_to)
		resized();
	content->begin_rebuild();
	content->clear_rows();
	if (!session.ready_for_browsing() && !session.fatal()) {
		content->add_label(juce_text(localization.text(
							   localization::MessageId::FeedbackNoCatalog)),
						   86, warning_panel_colour(), true);
	} else if (screen_renderer) {
		screen_renderer->build_screen();
	}
	content->end_rebuild();
	if ((route.destination == RootDestination::BackupRecovery
		 && std::exchange(backup.reveal_start, false))
		|| (!route.reviewing_discard
			&& std::exchange(feedback.reveal_edit_message, false)))
		viewport.setViewPosition(0, 0);
	else if (scroll_to)
		viewport.setViewPosition(0, *scroll_to);
	if (guide)
		guide->refresh_target();
}

}	 // namespace shuba::ui
