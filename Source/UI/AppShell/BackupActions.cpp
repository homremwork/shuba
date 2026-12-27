#include "UI/AppShell/Component.hpp"

#include "UI/AppShell/RouteCoordinator.hpp"
#include "UI/Session/BackupRecoverySession.hpp"
#include "UI/Session/CatalogStartupSession.hpp"

#include <string>
#include <utility>

namespace shuba::ui {
void Component::request_export_backup() {
	if (shell_operation.active())
		return;
	feedback.backup_diagnostics.clear();
	const std::string suggested_name =
		catalog::suggested_backup_file_name(edit_clock.now());
	const std::weak_ptr<CallbackLifetimeToken> callback_lifetime =
		document_picker_callback_lifetime;
	core::OperationResult destination_started =
		document_export_service.request_export_destination_selection(
			platform::DocumentExportRequest{
				.suggested_file_name = suggested_name,
				.mime_type = std::string{catalog::backup_zip_mime_type},
				.purpose   = "catalog backup ZIP export"},
			[this, callback_lifetime](platform::PlatformValueResult<
									  platform::DocumentDestinationDescriptor>
										  result) mutable {
		const std::optional<CallbackLifetimeLease> callback_lease =
			CallbackLifetimeLease::try_acquire(callback_lifetime);
		if (!callback_lease.has_value())
			return;
		if (result.was_user_cancelled()) {
			feedback.backup_message = localization.text(
				localization::MessageId::BackupExportDestinationCancelled);
			refresh_all();
			return;
		}
		if (result.failed()) {
			feedback.backup_message = localization.text(
				localization::MessageId::BackupExportDestinationFailed);
			feedback.backup_diagnostics = std::move(result.diagnostics);
			refresh_all();
			return;
		}
		const OperationRunner::Submission submission =
			shell_operation_runner->submit_backup_export(
				BackupExportSessionRequest{
					.current_session		 = session,
					.identifiers			 = edit_identifiers,
					.clock					 = edit_clock,
					.operation_gate			 = ui_operation_gate,
					.zip_archive_service	 = zip_archive_service,
					.document_export_service = document_export_service,
					.content_staging_service = content_staging_service,
					.destination			 = std::move(*result.value)},
				false, [this](OperationRunner::CompletionResult completion) {
			if (shell_operation.generation != completion.generation
				|| shell_operation.job_type != completion.job_type) {
				return;
			}
			shell_operation.state = ShellOperationState::Applying;
			apply_backup_export_result(std::get<BackupExportSessionResult>(
										   std::move(completion.value)),
									   false);
			complete_shell_operation();
		});
		if (!submission.accepted) {
			feedback.backup_message =
				localization.text(localization::MessageId::ShellOperationBusy);
			refresh_all();
			return;
		}
		begin_shell_operation(ShellOperationJobType::BackupExport,
							  submission.generation);
	});
	if (destination_started.failed()) {
		feedback.backup_message = localization.text(
			localization::MessageId::BackupExportPickerUnavailable);
		feedback.backup_diagnostics = destination_started.diagnostics();
		refresh_all();
	}
}

void Component::request_export_diagnostic_archive() {
	if (shell_operation.active())
		return;
	feedback.backup_diagnostics.clear();
	const std::string suggested_name =
		catalog::suggested_diagnostic_archive_file_name(edit_clock.now());
	const std::weak_ptr<CallbackLifetimeToken> callback_lifetime =
		document_picker_callback_lifetime;
	core::OperationResult destination_started =
		document_export_service.request_export_destination_selection(
			platform::DocumentExportRequest{
				.suggested_file_name = suggested_name,
				.mime_type = std::string{catalog::backup_zip_mime_type},
				.purpose   = "diagnostic archive ZIP export"},
			[this, callback_lifetime](platform::PlatformValueResult<
									  platform::DocumentDestinationDescriptor>
										  result) mutable {
		const std::optional<CallbackLifetimeLease> callback_lease =
			CallbackLifetimeLease::try_acquire(callback_lifetime);
		if (!callback_lease.has_value())
			return;
		if (result.was_user_cancelled()) {
			feedback.backup_message = localization.text(
				localization::MessageId::DiagnosticExportDestinationCancelled);
			refresh_all();
			return;
		}
		if (result.failed()) {
			feedback.backup_message = localization.text(
				localization::MessageId::DiagnosticExportDestinationFailed);
			feedback.backup_diagnostics = std::move(result.diagnostics);
			refresh_all();
			return;
		}
		const OperationRunner::Submission submission =
			shell_operation_runner->submit_backup_export(
				BackupExportSessionRequest{
					.current_session		 = session,
					.identifiers			 = edit_identifiers,
					.clock					 = edit_clock,
					.operation_gate			 = ui_operation_gate,
					.zip_archive_service	 = zip_archive_service,
					.document_export_service = document_export_service,
					.content_staging_service = content_staging_service,
					.destination			 = std::move(*result.value)},
				true, [this](OperationRunner::CompletionResult completion) {
			if (shell_operation.generation != completion.generation
				|| shell_operation.job_type != completion.job_type) {
				return;
			}
			shell_operation.state = ShellOperationState::Applying;
			apply_backup_export_result(std::get<BackupExportSessionResult>(
										   std::move(completion.value)),
									   true);
			complete_shell_operation();
		});
		if (!submission.accepted) {
			feedback.backup_message =
				localization.text(localization::MessageId::ShellOperationBusy);
			refresh_all();
			return;
		}
		begin_shell_operation(ShellOperationJobType::DiagnosticArchiveExport,
							  submission.generation);
	});
	if (destination_started.failed()) {
		feedback.backup_message = localization.text(
			localization::MessageId::DiagnosticExportPickerUnavailable);
		feedback.backup_diagnostics = destination_started.diagnostics();
		refresh_all();
	}
}

void Component::request_import_backup() {
	if (shell_operation.active())
		return;
	feedback.backup_diagnostics.clear();
	backup.pending_import_staging.reset();
	backup.pending_import_degraded_acknowledged = false;
	const std::weak_ptr<CallbackLifetimeToken> callback_lifetime =
		document_picker_callback_lifetime;
	core::OperationResult import_started =
		document_import_service.request_import_document_selection(
			platform::DocumentImportRequest{.accepted_mime_types = {std::string{
												catalog::backup_zip_mime_type}},
											.purpose = "backup ZIP import"},
			[this, callback_lifetime](
				platform::PlatformValueResult<platform::ContentSourceDescriptor>
					result) mutable {
		const std::optional<CallbackLifetimeLease> callback_lease =
			CallbackLifetimeLease::try_acquire(callback_lifetime);
		if (!callback_lease.has_value())
			return;
		if (result.was_user_cancelled()) {
			feedback.backup_message = localization.text(
				localization::MessageId::BackupImportSourceCancelled);
			refresh_all();
			return;
		}
		if (result.failed()) {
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
	if (import_started.failed()) {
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
	feedback.photo_message.clear();
	feedback.photo_diagnostics.clear();
	feedback.edit_message.clear();
	feedback.edit_diagnostics.clear();
	editors.load_item(item_form.draft);
	editors.load_storage(storage_form.draft);
}

void Component::retry_normal_startup() {
	if (shell_operation.active())
		return;
	if (session.source != CatalogSessionStartupSource::StartupCrashSafeMode) {
		feedback.backup_message = localization.text(
			localization::MessageId::RetryNormalStartupUnavailable);
		refresh_all();
		return;
	}

	feedback.backup_diagnostics.clear();
	backup.pending_import_staging.reset();
	backup.pending_import_degraded_acknowledged = false;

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
	refresh_all();
}

void Component::apply_backup_import_staging_result(
	BackupImportStagingSessionResult result) {
	feedback.backup_diagnostics = std::move(result.diagnostics);
	if (result.succeeded()) {
		backup.pending_import_staging = std::move(result.staging_result);
		feedback.backup_diagnostics =
			backup.pending_import_staging->diagnostics;
		backup.pending_import_degraded_acknowledged = false;
		feedback.backup_message						= localization.text(
			backup.pending_import_staging->validation
					.explicit_warning_required()
				? localization::MessageId::BackupImportValidatedDegraded
				: localization::MessageId::BackupImportValidated);
	} else if (result.was_user_cancelled()) {
		feedback.backup_message = localization.text(
			localization::MessageId::BackupImportStagingCancelled);
	} else {
		feedback.backup_diagnostics = result.staging_result.diagnostics;
		backup.pending_import_staging.reset();
		feedback.backup_message =
			localization.text(localization::MessageId::BackupImportRejected);
	}
	if (route_coordinator != nullptr)
		route_coordinator->select_root(RootDestination::BackupRecovery);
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
	if (degraded && !backup.pending_import_degraded_acknowledged) {
		backup.pending_import_degraded_acknowledged = true;
		feedback.backup_message						= localization.text(
			localization::MessageId::DegradedImportWarningAcknowledged);
		refresh_all();
		return;
	}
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
				.degraded_import_confirmed = degraded},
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
	feedback.backup_diagnostics = std::move(result.diagnostics);
	if (result.succeeded()) {
		session = std::move(result.session);
		reset_catalog_navigation();
		backup.pending_import_staging.reset();
		backup.pending_import_degraded_acknowledged = false;
		feedback.backup_message =
			localization.text(localization::MessageId::BackupImportCompleted);
	} else if (result.was_user_cancelled()) {
		feedback.backup_message = localization.text(
			localization::MessageId::BackupImportReplacementCancelled);
	} else if (result.fatal_recovery_required) {
		session = std::move(result.session);
		reset_catalog_navigation();
		backup.pending_import_staging.reset();
		feedback.backup_message = localization.text(
			localization::MessageId::FatalReplacementRecoveryRequired);
	} else {
		feedback.backup_message =
			localization.text(localization::MessageId::BackupReplacementFailed);
	}
	if (route_coordinator != nullptr)
		route_coordinator->select_root(RootDestination::BackupRecovery);
}
}	 // namespace shuba::ui
