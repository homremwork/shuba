#include "UI/AppShell/Component.hpp"

#include "UI/AppShell/RouteCoordinator.hpp"
#include "UI/Session/BackupRecoverySession.hpp"
#include "UI/Session/CatalogStartupSession.hpp"

#include <string>
#include <utility>

namespace shuba::ui {
namespace {
using Message = localization::MessageId;

Message staging_failure(const std::vector<core::Diagnostic>& issues) {
	for (const auto& issue : issues) {
		if (issue.code == "zip-extract-space-insufficient")
			return Message::BackupNoSpace;
		if (issue.code == "zip-entry-damaged"
			|| issue.code == "zip-entry-metadata-unreadable"
			|| issue.code == "zip-empty-or-unreadable")
			return Message::BackupDamaged;
	}
	return Message::BackupImportRejected;
}
}	 // namespace

std::optional<std::uint64_t> Component::begin_backup_picker() {
	if (shell_operation.active() || backup.detail_open()
		|| backup.picker_generation || !session.paths
		|| route.destination != RootDestination::BackupRecovery)
		return std::nullopt;
	feedback.clear_backup();
	backup.report					= {};
	return backup.picker_generation = ++next_document_generation;
}

bool Component::finish_backup_picker(std::uint64_t generation) {
	if (backup.picker_generation != generation)
		return false;
	backup.picker_generation.reset();
	if (shell_operation.active() || backup.detail_open()
		|| route.destination != RootDestination::BackupRecovery)
		return false;
	backup.reveal_start = true;
	return true;
}

void Component::request_export_archive(bool diagnostic) {
	if (!diagnostic && !session.ready_for_browsing())
		return;
	const auto picker = begin_backup_picker();
	if (!picker)
		return;
	const auto now	= edit_clock.now();
	const auto name = diagnostic
						  ? catalog::suggested_diagnostic_archive_file_name(now)
						  : catalog::suggested_backup_file_name(now);
	const std::weak_ptr<CallbackLifetimeToken> callback_lifetime =
		document_picker_callback_lifetime;
	const auto started =
		document_export_service.request_export_destination_selection(
			{.suggested_file_name = name,
			 .mime_type			  = std::string{catalog::backup_zip_mime_type},
			 .purpose			  = diagnostic ? "diagnostic archive ZIP export"
											   : "catalog backup ZIP export"},
			[this, callback_lifetime, diagnostic,
			 generation = *picker](platform::PlatformValueResult<
								   platform::DocumentDestinationDescriptor>
									   result) {
		const auto lease =
			CallbackLifetimeLease::try_acquire(callback_lifetime);
		if (!lease || !finish_backup_picker(generation))
			return;
		if (!result.succeeded()) {
			const bool cancelled	= result.was_user_cancelled();
			feedback.backup_message = localization.text(
				cancelled
					? (diagnostic
						   ? Message::DiagnosticExportDestinationCancelled
						   : Message::BackupExportDestinationCancelled)
					: (diagnostic ? Message::DiagnosticExportDestinationFailed
								  : Message::BackupExportDestinationFailed));
			feedback.backup_warning		= !cancelled;
			feedback.backup_diagnostics = std::move(result.diagnostics);
			refresh_all();
			return;
		}
		const auto submission = shell_operation_runner->submit_backup_export(
			BackupExportSessionRequest{
				.current_session		 = session,
				.identifiers			 = edit_identifiers,
				.clock					 = edit_clock,
				.operation_gate			 = ui_operation_gate,
				.zip_archive_service	 = zip_archive_service,
				.document_export_service = document_export_service,
				.content_staging_service = content_staging_service,
				.destination			 = std::move(*result.value)},
			diagnostic,
			[this, diagnostic](OperationRunner::CompletionResult completion) {
			if (shell_operation.generation != completion.generation
				|| shell_operation.job_type != completion.job_type)
				return;
			shell_operation.state = ShellOperationState::Applying;
			apply_backup_export_result(std::get<BackupExportSessionResult>(
										   std::move(completion.value)),
									   diagnostic);
			complete_shell_operation();
		});
		if (!submission.accepted) {
			feedback.backup_warning = true;
			feedback.backup_message =
				localization.text(Message::ShellOperationBusy);
			refresh_all();
			return;
		}
		begin_shell_operation(
			diagnostic ? ShellOperationJobType::DiagnosticArchiveExport
					   : ShellOperationJobType::BackupExport,
			submission.generation);
	});
	if (started.failed() && finish_backup_picker(*picker)) {
		feedback.backup_warning = true;
		feedback.backup_message = localization.text(
			diagnostic ? Message::DiagnosticExportPickerUnavailable
					   : Message::BackupExportPickerUnavailable);
		feedback.backup_diagnostics = started.diagnostics();
		refresh_all();
	}
}

void Component::request_import_backup() {
	if (backup.history && backup.history->copies.empty()
		&& !shell_operation.active() && !backup.picker_generation
		&& !backup.pending_import_staging) {
		backup.history.reset();
		backup.reveal_start = true;
		refresh_all();
	}
	const auto picker = begin_backup_picker();
	if (!picker)
		return;
	const std::weak_ptr<CallbackLifetimeToken> callback_lifetime =
		document_picker_callback_lifetime;
	core::OperationResult import_started =
		document_import_service.request_import_document_selection(
			platform::DocumentImportRequest{.accepted_mime_types = {std::string{
												catalog::backup_zip_mime_type}},
											.purpose = "backup ZIP import"},
			[this, callback_lifetime, generation = *picker](
				platform::PlatformValueResult<platform::ContentSourceDescriptor>
					result) mutable {
		const std::optional<CallbackLifetimeLease> callback_lease =
			CallbackLifetimeLease::try_acquire(callback_lifetime);
		if (!callback_lease || !finish_backup_picker(generation))
			return;
		if (result.was_user_cancelled()) {
			feedback.backup_message = localization.text(
				localization::MessageId::BackupImportSourceCancelled);
			refresh_all();
			return;
		}
		if (result.failed()) {
			feedback.backup_warning = true;
			feedback.backup_message = localization.text(
				localization::MessageId::BackupImportSourceFailed);
			feedback.backup_diagnostics = std::move(result.diagnostics);
			refresh_all();
			return;
		}
		const OperationRunner::Submission submission =
			shell_operation_runner->submit_backup_import_staging(
				BackupImportStagingSessionRequest{
					.current_session		 = session,
					.identifiers			 = edit_identifiers,
					.clock					 = edit_clock,
					.operation_gate			 = ui_operation_gate,
					.zip_archive_service	 = zip_archive_service,
					.document_export_service = document_export_service,
					.content_staging_service = content_staging_service,
					.source					 = std::move(*result.value)},
				[this](OperationRunner::CompletionResult completion) {
			if (shell_operation.generation != completion.generation
				|| shell_operation.job_type != completion.job_type) {
				return;
			}
			shell_operation.state = ShellOperationState::Applying;
			apply_backup_import_staging_result(
				std::get<BackupImportStagingSessionResult>(
					std::move(completion.value)));
			complete_shell_operation();
		});
		if (!submission.accepted) {
			feedback.backup_message =
				localization.text(localization::MessageId::ShellOperationBusy);
			refresh_all();
			return;
		}
		begin_shell_operation(ShellOperationJobType::BackupImportStaging,
							  submission.generation);
	});
	if (import_started.failed() && finish_backup_picker(*picker)) {
		feedback.backup_warning = true;
		feedback.backup_message = localization.text(
			localization::MessageId::BackupImportPickerUnavailable);
		feedback.backup_diagnostics = import_started.diagnostics();
		refresh_all();
	}
}

void Component::reset_catalog_navigation() {
	invalidate_all_previews();
	route				 = RouteState{};
	catalog_filter_state = CatalogFilterState{};
	scroll_history		 = {};
	chrome->clear_catalog_query_without_notification();
	chrome->clear_storage_query_without_notification();
	item_form	  = ItemFormState{};
	storage_form  = StorageFormState{};
	photo_display = PhotoDisplayState{};
	feedback.clear_photo();
	feedback.clear_edit();
	editors.load_item(item_form.draft);
	editors.load_storage(storage_form.draft);
}

void Component::retry_normal_startup() {
	if (shell_operation.active() || backup.detail_open()
		|| backup.picker_generation)
		return;
	if (session.source != CatalogSessionStartupSource::StartupCrashSafeMode) {
		feedback.backup_message = localization.text(
			localization::MessageId::RetryNormalStartupUnavailable);
		refresh_all();
		return;
	}

	feedback.clear_backup();
	backup = {};

	CatalogSessionState retry_session =
		load_guarded_catalog_session(GuardedCatalogSessionLoadRequest{
			.path_provider				   = path_provider,
			.identifiers				   = edit_identifiers,
			.clock						   = edit_clock,
			.app_version				   = app_version,
			.platform					   = platform_name,
			.debug_demo_seed_enabled	   = debug_demo_seed_enabled,
			.retry_requested_by_user	   = true,
			.android_previous_exit_service = &android_previous_exit_service});

	session = std::move(retry_session);
	reset_catalog_navigation();
	feedback.backup_message = localization.text(
		session.fatal()
			? localization::MessageId::RetryNormalStartupReachedRecovery
			: localization::MessageId::RetryNormalStartupCompleted);
	select_root(session.fatal() ? RootDestination::BackupRecovery
								: RootDestination::Catalog);
	clear_controlled_startup_attempt_marker();
}

void Component::apply_backup_export_result(BackupExportSessionResult result,
										   bool diagnostic_archive) {
	feedback.clear_backup();
	backup.reveal_start			= true;
	feedback.backup_warning		= result.failed();
	feedback.backup_diagnostics = std::move(result.diagnostics);
	if (result.succeeded()) {
		feedback.backup_message = localization.text(
			diagnostic_archive
				? localization::MessageId::DiagnosticArchiveExportCompleted
				: localization::MessageId::BackupZipExportCompleted);
		if (result.degraded_backup_warning_required)
			feedback.backup_message +=
				" "
				+ localization.text(
					localization::MessageId::DegradedBackupPreserved);
	} else if (result.was_user_cancelled()) {
		feedback.backup_message = localization.text(
			diagnostic_archive
				? localization::MessageId::DiagnosticExportCancelled
				: localization::MessageId::BackupExportCancelled);
	} else {
		feedback.backup_message = localization.text(
			diagnostic_archive ? localization::MessageId::DiagnosticExportFailed
							   : localization::MessageId::BackupExportFailed);
	}
}

void Component::apply_backup_import_staging_result(
	BackupImportStagingSessionResult result) {
	feedback.clear_backup();
	backup.report		= {};
	backup.reveal_start = true;
	if (result.succeeded() && result.staging_result.staging_catalog_root) {
		backup.pending_import_staging = std::move(result.staging_result);
		backup.pending_import_degraded_acknowledged = false;
	} else if (result.was_user_cancelled()) {
		feedback.backup_message =
			localization.text(Message::BackupImportStagingCancelled);
	} else {
		feedback.backup_warning		= true;
		feedback.backup_diagnostics = std::move(result.diagnostics);
		if (feedback.backup_diagnostics.empty())
			feedback.backup_diagnostics =
				std::move(result.staging_result.diagnostics);
		feedback.backup_message =
			localization.text(staging_failure(feedback.backup_diagnostics));
	}
}

void Component::request_local_catalog(std::optional<std::size_t> index) {
	if (shell_operation.active() || !session.paths || backup.picker_generation
		|| backup.pending_import_staging
		|| route.destination != RootDestination::BackupRecovery)
		return;
	std::optional<catalog::LocalCatalogCopy> selection;
	if (index) {
		if (!backup.history || *index >= backup.history->copies.size())
			return;
		selection = backup.history->copies[*index];
	}
	feedback.clear_backup();
	backup.report		  = {};
	const auto submission = shell_operation_runner->submit_local_catalog(
		*session.paths, std::move(selection),
		[this, index](OperationRunner::CompletionResult completion) {
		if (shell_operation.generation != completion.generation
			|| shell_operation.job_type != completion.job_type)
			return;
		shell_operation.state = ShellOperationState::Applying;
		backup.reveal_start	  = true;
		if (index)
			apply_local_catalog_review(
				*index, std::get<catalog::BackupImportStagingResult>(
							std::move(completion.value)));
		else
			apply_local_catalog_list(std::get<catalog::LocalCatalogList>(
				std::move(completion.value)));
		complete_shell_operation();
	});
	if (!submission.accepted) {
		backup.reveal_start		= true;
		feedback.backup_warning = true;
		feedback.backup_message =
			localization.text(Message::ShellOperationBusy);
		refresh_all();
		return;
	}
	begin_shell_operation(index ? ShellOperationJobType::ReviewLocalCopy
								: ShellOperationJobType::FindLocalCopies,
						  submission.generation);
}

void Component::apply_local_catalog_list(catalog::LocalCatalogList list) {
	if (list.was_user_cancelled()) {
		feedback.backup_message =
			localization.text(Message::BackupLocalCancelled);
		return;
	}
	if (list.succeeded())
		backup.history.emplace().copies = std::move(*list.value);
	if (!list.succeeded() || !list.diagnostics.empty()) {
		feedback.backup_warning = true;
		feedback.backup_message = localization.text(
			list.succeeded() ? Message::BackupLocalPartial
							 : Message::BackupLocalScanFailed);
		feedback.backup_diagnostics = std::move(list.diagnostics);
	}
}

void Component::apply_local_catalog_review(
	std::size_t index, catalog::BackupImportStagingResult result) {
	if (result.succeeded() && result.staging_catalog_root) {
		if (backup.history)
			backup.history->selection = index;
		backup.pending_import_staging				= std::move(result);
		backup.pending_import_degraded_acknowledged = false;
	} else if (result.was_user_cancelled()) {
		feedback.backup_message =
			localization.text(Message::BackupLocalCancelled);
	} else {
		feedback.backup_warning = true;
		feedback.backup_message = localization.text(
			result.category
					== core::OperationResultCategory::TemporaryStorageFailure
				? Message::BackupLocalSpace
				: Message::BackupLocalReviewFailed);
		feedback.backup_diagnostics = std::move(result.diagnostics);
	}
}

// Back and "Keep current catalog" take exactly the same path. No catalog
// metadata is written here. Large reviews are removed by the operation worker.
void Component::discard_staged_backup_import() {
	if (shell_operation.active() || !backup.pending_import_staging)
		return;
	const auto& root = backup.pending_import_staging->staging_catalog_root;
	if (!session.paths || !root) {
		backup.close_review();
		feedback.clear_backup();
		refresh_all();
		return;
	}
	const auto submission =
		shell_operation_runner->submit_discard_backup_review(
			*session.paths, *root,
			[this](OperationRunner::CompletionResult completion) {
		if (shell_operation.generation != completion.generation
			|| shell_operation.job_type != completion.job_type)
			return;
		shell_operation.state = ShellOperationState::Applying;
		const auto& result	= std::get<core::OperationResult>(completion.value);
		backup.close_review();
		feedback.clear_backup();
		feedback.backup_message = localization.text(
			result.succeeded() ? Message::ValidatedStagedImportCleared
							   : Message::BackupReviewCleanupFailed);
		feedback.backup_warning		= result.failed();
		feedback.backup_diagnostics = result.diagnostics();
		complete_shell_operation();
	});
	if (!submission.accepted) {
		backup.reveal_start		= true;
		feedback.backup_warning = true;
		feedback.backup_message =
			localization.text(Message::ShellOperationBusy);
		refresh_all();
		return;
	}
	begin_shell_operation(ShellOperationJobType::DiscardBackupReview,
						  submission.generation);
}

void Component::confirm_staged_backup_import() {
	if (shell_operation.active())
		return;
	if (!backup.pending_import_staging
		|| !backup.pending_import_staging->staging_catalog_root.has_value()) {
		feedback.backup_message = localization.text(
			localization::MessageId::RecoveryImportNoStagedBackup);
		refresh_all();
		return;
	}
	const bool degraded =
		backup.pending_import_staging->validation.explicit_warning_required();
	if (backup.awaiting_acknowledgement()) {
		// Preserve the viewport and expanded diagnostics while swapping the
		// warning button for an acknowledgement in the same position.
		backup.pending_import_degraded_acknowledged = true;
		refresh_all();
		return;
	}
	feedback.clear_backup();
	backup.report		= {};
	backup.reveal_start = true;
	const OperationRunner::Submission submission =
		shell_operation_runner->submit_backup_import_replacement(
			BackupImportReplacementSessionRequest{
				.current_session = session,
				.identifiers	 = edit_identifiers,
				.clock			 = edit_clock,
				.operation_gate	 = ui_operation_gate,
				.staged_catalog_root =
					*backup.pending_import_staging->staging_catalog_root,
				.replacement_confirmed	   = true,
				.degraded_import_confirmed = degraded,
				.reviewed_catalog =
					backup.pending_import_staging->validation.review_summary()},
			[this](OperationRunner::CompletionResult completion) {
		if (shell_operation.generation != completion.generation
			|| shell_operation.job_type != completion.job_type) {
			return;
		}
		shell_operation.state = ShellOperationState::Applying;
		apply_backup_import_replacement_result(
			std::get<BackupImportReplacementSessionResult>(
				std::move(completion.value)));
		complete_shell_operation();
	});
	if (!submission.accepted) {
		feedback.backup_message =
			localization.text(localization::MessageId::ShellOperationBusy);
		refresh_all();
		return;
	}
	begin_shell_operation(ShellOperationJobType::BackupImportReplacement,
						  submission.generation);
}

void Component::apply_backup_import_replacement_result(
	BackupImportReplacementSessionResult result) {
	feedback.clear_backup();
	feedback.backup_diagnostics = std::move(result.diagnostics);
	if (result.replacement_result.review_expired) {
		backup.close_review();
		feedback.backup_warning = true;
		feedback.backup_message = localization.text(
			result.category
					== core::OperationResultCategory::TemporaryStorageFailure
				? Message::BackupRestorePreparationFailed
				: Message::BackupReviewChanged);
		return;
	}
	const bool success	 = result.succeeded();
	const bool switched	 = success || result.fatal_recovery_required;
	const auto& defaults = result.replacement_result.staged_validation.defaults;
	feedback.backup_warning = result.failed() || (success && defaults.needed());
	if (success) {
		feedback.backup_message = localization.text(
			defaults.items_missing || defaults.storages_missing
					|| defaults.photos_missing
				? Message::BackupRestoredEmptyLists
			: defaults.needed() ? Message::BackupRestoredSettings
								: Message::BackupImportCompleted);
	} else {
		feedback.backup_message =
			localization.text(result.was_user_cancelled()
								  ? Message::BackupImportReplacementCancelled
							  : result.fatal_recovery_required
								  ? Message::FatalReplacementRecoveryRequired
								  : Message::BackupReplacementFailed);
	}
	// Once the staged directory has been moved it can no longer be retried,
	// even when reopening failed and the original catalog was rolled back.
	if (switched || result.replacement_result.staged_catalog_moved)
		backup = {};
	backup.pending_import_degraded_acknowledged = false;
	backup.report								= {};
	backup.reveal_start							= true;
	if (switched) {
		session = std::move(result.session);
		reset_catalog_navigation();
	}
	if (switched && route_coordinator)
		route_coordinator->select_root(RootDestination::BackupRecovery);
}
}	 // namespace shuba::ui
