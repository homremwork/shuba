#include "Catalog/CatalogReplacement.hpp"
#include "Catalog/BackupWorkspace.hpp"

#include "Persistence/CatalogStorage.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace shuba::catalog {
namespace {
[[nodiscard]] std::string path_text(const std::filesystem::path& path) {
	return path.generic_string();
}

[[nodiscard]] core::Diagnostic make_diagnostic(
	core::DiagnosticSeverity severity, std::string code, std::string message,
	std::string technical_details = {}) {
	return core::Diagnostic{.severity		   = severity,
							.code			   = std::move(code),
							.message		   = std::move(message),
							.technical_details = std::move(technical_details)};
}

[[nodiscard]] core::Diagnostic filesystem_diagnostic(
	core::DiagnosticSeverity severity, std::string code, std::string message,
	const std::filesystem::path& path, const std::error_code& error) {
	std::string details = path_text(path);
	if (error)
		details += ": " + error.message();
	return make_diagnostic(severity, std::move(code), std::move(message),
						   std::move(details));
}

void append_diagnostics(std::vector<core::Diagnostic>& target,
						const std::vector<core::Diagnostic>& source) {
	for (const core::Diagnostic& diagnostic : source)
		target.push_back(diagnostic);
}

namespace fs = std::filesystem;
[[nodiscard]] bool physical_directory(const fs::path& directory) {
	std::error_code error;
	return fs::is_directory(fs::symlink_status(directory, error)) && !error;
}

// Restrict promotion to a real, private staging directory. In particular,
// a path which resolves through a link must never become the active root.
[[nodiscard]] bool is_staged_directory(
	const fs::path& source, const persistence::CatalogContainerLayout& layout) {
	if (source.empty() || layout.app_private_root.empty()
		|| source != source.lexically_normal())
		return false;
	const auto relative = source.lexically_relative(layout.operation_tmp_root);
	if (relative.empty()
		|| *relative.begin() == persistence::replacement_work_directory_name
		|| !physical_directory(layout.app_private_root)
		|| !physical_directory(layout.operation_tmp_root))
		return false;
	auto directory = layout.operation_tmp_root;
	for (const auto& part : relative) {
		if (part.empty() || part == "." || part == "..")
			return false;
		directory /= part;
		if (!physical_directory(directory))
			return false;
	}
	return true;
}

// A prepared import may contain empty runtime directories from an older
// catalog layout. It must never bring back an old process's startup files.
[[nodiscard]] bool has_runtime_files(const fs::path& staged_root) {
	for (const auto area : backup_detail::runtime_areas) {
		const auto root = staged_root / area;
		std::error_code error;
		const auto status = fs::symlink_status(root, error);
		if (status.type() == fs::file_type::not_found)
			continue;
		if (error || !fs::is_directory(status))
			return true;
		for (fs::recursive_directory_iterator it{root, error}, end;
			 !error && it != end; it.increment(error))
			if (!fs::is_directory(it->symlink_status(error)))
				return true;
		if (error)
			return true;
	}
	return false;
}

// A confirmed partial import must satisfy the normal startup contract on
// the very first launch. Only the private incoming tree can be changed here.
// The original ZIP or local copy remains available if preparation fails.
[[nodiscard]] bool prepare_restore_defaults(const fs::path& root,
											const RestoreDefaults& defaults) {
	std::error_code error;
	const auto write_new = [&](std::string_view relative,
							   std::string_view text) {
		const auto target = root / relative;
		fs::create_directories(target.parent_path(), error);
		if (error)
			return false;
		std::ofstream out(target, std::ios::binary | std::ios::noreplace);
		if (!out || !(out << text))
			return false;
		out.close();
		return out.good();
	};
	if (defaults.settings != SettingsRecovery::None) {
		const auto settings =
			persistence::serialize_settings_json(persistence::SettingsRecord{});
		if (!settings.succeeded())
			return false;
		if (defaults.settings == SettingsRecovery::Invalid) {
			const auto quarantine =
				root / persistence::quarantine_directory_path;
			fs::create_directories(quarantine, error);
			if (error)
				return false;
			// Validation has excluded any previous runtime files. Keep the
			// original settings bytes alongside other quarantined records.
			fs::rename(root / persistence::settings_file_path,
					   quarantine / "settings.invalid.json", error);
			if (error)
				return false;
		}
		if (!write_new(persistence::settings_file_path, settings.json))
			return false;
	}
	return (!defaults.items_missing
			|| write_new(persistence::items_data_file_path, {}))
		   && (!defaults.storages_missing
			   || write_new(persistence::storages_data_file_path, {}))
		   && (!defaults.photos_missing
			   || write_new(persistence::photos_data_file_path, {}));
}

[[nodiscard]] std::optional<core::Diagnostic> ensure_directory(
	const std::filesystem::path& directory, std::string code,
	std::string message) {
	std::error_code error;
	std::filesystem::create_directories(directory, error);
	if (!error && physical_directory(directory))
		return std::nullopt;

	return filesystem_diagnostic(core::DiagnosticSeverity::WriteBlockingError,
								 std::move(code), std::move(message), directory,
								 error);
}

[[nodiscard]] bool directory_exists(const std::filesystem::path& path,
									core::Diagnostic& diagnostic) {
	std::error_code error;
	const auto status = std::filesystem::symlink_status(path, error);
	if (status.type() == std::filesystem::file_type::not_found)
		return false;
	if (error) {
		diagnostic = filesystem_diagnostic(
			core::DiagnosticSeverity::WriteBlockingError,
			"catalog-directory-status-failed",
			"Catalog directory status could not be checked.", path, error);
		return false;
	}
	if (std::filesystem::is_directory(status))
		return true;

	diagnostic = filesystem_diagnostic(
		core::DiagnosticSeverity::WriteBlockingError,
		"catalog-directory-not-directory",
		"Catalog path exists but is not an accessible directory.", path, error);
	return false;
}

[[nodiscard]] std::filesystem::path replacement_work_root(
	const persistence::CatalogContainerLayout& layout,
	const core::OperationIdentifier& operation_id) {
	return layout.operation_tmp_root
		   / persistence::replacement_work_directory_name
		   / operation_id.value();
}

[[nodiscard]] std::filesystem::path parked_active_catalog_path(
	const persistence::CatalogContainerLayout& layout,
	const core::OperationIdentifier& operation_id) {
	return replacement_work_root(layout, operation_id)
		   / persistence::parked_catalog_directory_name;
}

[[nodiscard]] std::filesystem::path rollback_copy_path(
	const persistence::CatalogContainerLayout& layout,
	core::EpochMilliseconds timestamp,
	const core::OperationIdentifier& operation_id) {
	return layout.catalog_rollbacks_root
		   / persistence::previous_copy_group_name(timestamp, operation_id);
}

[[nodiscard]] std::optional<core::Diagnostic> copy_directory_tree(
	const std::filesystem::path& source,
	const std::filesystem::path& destination, std::string code,
	std::string message) {
	std::error_code error;
	std::filesystem::create_directories(destination.parent_path(), error);
	if (error) {
		return filesystem_diagnostic(
			core::DiagnosticSeverity::WriteBlockingError, std::move(code),
			std::move(message), destination.parent_path(), error);
	}

	// Never merge into, or remove after an error, a previous rollback.
	if (!persistence::is_regular_catalog_tree(source)) {
		return filesystem_diagnostic(
			core::DiagnosticSeverity::WriteBlockingError, std::move(code),
			std::move(message), source, error);
	}
	if (!std::filesystem::create_directory(destination, error)) {
		return filesystem_diagnostic(
			core::DiagnosticSeverity::WriteBlockingError, std::move(code),
			std::move(message), destination, error);
	}
	std::filesystem::copy(source, destination,
						  std::filesystem::copy_options::recursive, error);
	if (!error)
		return std::nullopt;

	std::error_code ignored;
	std::filesystem::remove_all(destination, ignored);
	return filesystem_diagnostic(core::DiagnosticSeverity::WriteBlockingError,
								 std::move(code), std::move(message),
								 destination, error);
}

[[nodiscard]] std::optional<core::Diagnostic> remove_directory_tree(
	const std::filesystem::path& path, std::string code, std::string message,
	core::DiagnosticSeverity severity =
		core::DiagnosticSeverity::WriteBlockingError) {
	std::error_code error;
	std::filesystem::remove_all(path, error);
	if (!error)
		return std::nullopt;

	return filesystem_diagnostic(severity, std::move(code), std::move(message),
								 path, error);
}

[[nodiscard]] std::optional<core::Diagnostic> rename_directory(
	const std::filesystem::path& source,
	const std::filesystem::path& destination, std::string code,
	std::string message) {
	std::error_code error;
	std::filesystem::create_directories(destination.parent_path(), error);
	if (error) {
		return filesystem_diagnostic(
			core::DiagnosticSeverity::WriteBlockingError, std::move(code),
			std::move(message), destination.parent_path(), error);
	}

	error.clear();
	std::filesystem::rename(source, destination, error);
	if (!error)
		return std::nullopt;

	return filesystem_diagnostic(core::DiagnosticSeverity::WriteBlockingError,
								 std::move(code), std::move(message),
								 destination, error);
}

void mark_cancelled(CatalogReplacementResult& result) {
	result.status	= CatalogReplacementStatus::Cancelled;
	result.category = core::OperationResultCategory::UserCancelled;
}

void mark_rejected(CatalogReplacementResult& result,
				   core::OperationResultCategory category,
				   core::Diagnostic diagnostic) {
	result.status	= CatalogReplacementStatus::Rejected;
	result.category = category;
	result.add_diagnostic(std::move(diagnostic));
}

[[nodiscard]] bool restore_from_rollback(
	CatalogReplacementResult& result, const CatalogReplacementRequest& request,
	const persistence::CatalogContainerLayout& layout) {
	result.rollback_attempted = true;
	if (!result.rollback_copy_directory.has_value()) {
		result.add_diagnostic(make_diagnostic(
			core::DiagnosticSeverity::FatalCatalogError,
			"catalog-rollback-unavailable",
			"Catalog replacement failed and no rollback copy is available."));
		return false;
	}

	if (request.fault_mode == CatalogReplacementFaultMode::FailRollbackRestore
		|| request.fault_mode
			   == CatalogReplacementFaultMode::
				   ForceImportedLoadFatalAndFailRollbackRestore) {
		result.add_diagnostic(make_diagnostic(
			core::DiagnosticSeverity::FatalCatalogError,
			"catalog-rollback-restore-injected-failure",
			"Fault injection forced catalog rollback restore failure.",
			path_text(*result.rollback_copy_directory)));
		return false;
	}

	if (std::optional<core::Diagnostic> removed = remove_directory_tree(
			layout.active_catalog_root,
			"catalog-active-remove-before-rollback-failed",
			"Failed imported catalog could not be removed before rollback.")) {
		result.add_diagnostic(std::move(*removed));
		return false;
	}

	if (std::optional<core::Diagnostic> restored = copy_directory_tree(
			*result.rollback_copy_directory, layout.active_catalog_root,
			"catalog-rollback-restore-failed",
			"Full-catalog rollback copy could not restore the active "
			"catalog.")) {
		result.add_diagnostic(std::move(*restored));
		return false;
	}

	result.rollback_succeeded = true;
	if (result.parked_catalog_directory.has_value()) {
		result.old_active_cleanup_attempted = true;
		if (std::optional<core::Diagnostic> cleanup = remove_directory_tree(
				*result.parked_catalog_directory,
				"parked-catalog-cleanup-failed",
				"Parked pre-replacement catalog directory could not be "
				"removed.",
				core::DiagnosticSeverity::RecoverableWarning)) {
			result.add_diagnostic(std::move(*cleanup));
		}
	}
	return true;
}

void mark_rollback_outcome(CatalogReplacementResult& result,
						   bool rollback_succeeded) {
	if (rollback_succeeded) {
		result.status	= CatalogReplacementStatus::RolledBack;
		result.category = core::OperationResultCategory::ReplacementFailure;
		return;
	}

	result.status	= CatalogReplacementStatus::FatalRecoveryRequired;
	result.category = core::OperationResultCategory::ReplacementFailure;
}
}	 // namespace

std::string_view to_string(CatalogReplacementStatus status) noexcept {
	switch (status) {
		case CatalogReplacementStatus::Replaced:
			return "replaced";
		case CatalogReplacementStatus::Rejected:
			return "rejected";
		case CatalogReplacementStatus::RolledBack:
			return "rolled back";
		case CatalogReplacementStatus::FatalRecoveryRequired:
			return "fatal recovery required";
		case CatalogReplacementStatus::Cancelled:
			return "cancelled";
	}

	return "unknown catalog replacement status";
}

bool CatalogReplacementResult::succeeded() const noexcept {
	return status == CatalogReplacementStatus::Replaced
		   && category == core::OperationResultCategory::Success;
}

bool CatalogReplacementResult::failed() const noexcept {
	return !succeeded()
		   && category != core::OperationResultCategory::UserCancelled;
}

bool CatalogReplacementResult::fatal_recovery_required() const noexcept {
	return status == CatalogReplacementStatus::FatalRecoveryRequired;
}

void CatalogReplacementResult::add_diagnostic(core::Diagnostic diagnostic) {
	diagnostics.push_back(std::move(diagnostic));
}

CatalogReplacementUseCase::CatalogReplacementUseCase(
	core::IdentifierSource& identifier_source, const core::Clock& clock,
	core::OperationGate& operation_gate)
	: identifiers(identifier_source)
	, replacement_clock(clock)
	, gate(operation_gate) {}

CatalogReplacementResult CatalogReplacementUseCase::replace_with_staged_import(
	const CatalogReplacementRequest& request,
	platform::ProgressSink& progress_sink,
	platform::CancellationToken& cancellation_token) {
	CatalogReplacementResult result;
	const core::OperationIdentifier operation_id =
		identifiers.next_operation_identifier();
	platform::PlatformOperationStartResult operation_start =
		platform::try_start_platform_operation(
			gate,
			platform::PlatformOperationStartRequest{
				.operation_kind = core::OperationKind::CatalogReplacement,
				.operation_id	= operation_id,
				.operation_type =
					platform::ProgressOperationType::CatalogReplacement},
			progress_sink, cancellation_token);
	if (!operation_start.succeeded()) {
		result.category	   = operation_start.category;
		result.diagnostics = std::move(operation_start.diagnostics);
		return result;
	}

	platform::ScopedPlatformOperation& operation = *operation_start.operation;
	if (operation.cancellation_requested()) {
		mark_cancelled(result);
		return result;
	}

	operation.publish_progress(
		"catalog-replacement-validating",
		platform::ProgressMessageId::CatalogReplacementValidating,
		std::uint64_t{0}, std::nullopt,
		"Validating staged catalog before replacement.", true);
	const auto layout =
		persistence::make_catalog_container_layout(request.app_private_root);
	if (!core::validate_file_safe_identifier_text(operation_id.value())
		|| !is_staged_directory(request.staged_catalog_root, layout)) {
		result.review_expired = true;
		mark_rejected(
			result, core::OperationResultCategory::ValidationFailure,
			make_diagnostic(core::DiagnosticSeverity::ActionValidationError,
							"catalog-replacement-invalid-staging",
							"Catalog replacement requires a private staging "
							"directory without links or special files."));
		return result;
	}
	result.staged_validation = validate_staged_catalog(
		request.staged_catalog_root, replacement_clock.now());
	append_diagnostics(result.diagnostics,
					   result.staged_validation.diagnostics);
	if (!result.staged_validation.import_allowed()) {
		result.review_expired = true;
		result.category = core::OperationResultCategory::ValidationFailure;
		return result;
	}
	if (has_runtime_files(request.staged_catalog_root)) {
		result.review_expired = true;
		mark_rejected(
			result, core::OperationResultCategory::ValidationFailure,
			make_diagnostic(core::DiagnosticSeverity::ActionValidationError,
							"catalog-replacement-runtime-files",
							"The staged catalog contains files from a previous "
							"app session."));
		return result;
	}
	if (request.reviewed_catalog) {
		// Reports removed from a diagnostic ZIP during staging cannot be
		// observed in its clean extraction. Preserve the warning decision.
		result.staged_validation.runtime_files_excluded =
			request.reviewed_catalog->runtime_files_excluded;
		if (result.staged_validation.review_summary()
			!= *request.reviewed_catalog) {
			result.review_expired = true;
			mark_rejected(
				result, core::OperationResultCategory::ValidationFailure,
				make_diagnostic(
					core::DiagnosticSeverity::ActionValidationError,
					"catalog-replacement-review-changed",
					"The staged catalog no longer matches the review."));
			return result;
		}
	}
	if (result.staged_validation.explicit_warning_required()
		&& !request.degraded_import_confirmed) {
		mark_rejected(
			result, core::OperationResultCategory::ValidationFailure,
			make_diagnostic(core::DiagnosticSeverity::ActionValidationError,
							"degraded-import-not-confirmed",
							"Degraded staged catalog import requires explicit "
							"warning confirmation."));
		return result;
	}
	if (!request.replacement_confirmed) {
		mark_rejected(
			result, core::OperationResultCategory::ValidationFailure,
			make_diagnostic(core::DiagnosticSeverity::ActionValidationError,
							"catalog-replacement-not-confirmed",
							"Catalog replacement requires explicit user "
							"confirmation after staged validation."));
		return result;
	}
	if (operation.cancellation_requested()) {
		mark_cancelled(result);
		return result;
	}

	if (std::optional<core::Diagnostic> rollback_root = ensure_directory(
			layout.catalog_rollbacks_root, "rollback-root-unavailable",
			"Full-catalog rollback root directory could not be created.")) {
		mark_rejected(result,
					  core::OperationResultCategory::DestinationUnavailable,
					  std::move(*rollback_root));
		return result;
	}
	if (std::optional<core::Diagnostic> operation_tmp = ensure_directory(
			layout.operation_tmp_root, "operation-tmp-unavailable",
			"Operation temporary directory could not be created.")) {
		mark_rejected(result,
					  core::OperationResultCategory::DestinationUnavailable,
					  std::move(*operation_tmp));
		return result;
	}

	const auto work_root = replacement_work_root(layout, operation_id);
	if (auto issue = ensure_directory(
			work_root.parent_path(), "replacement-parent-unavailable",
			"The replacement work directory could not be opened.")) {
		mark_rejected(result,
					  core::OperationResultCategory::TemporaryStorageFailure,
					  std::move(*issue));
		return result;
	}
	std::error_code work_error;
	if (!std::filesystem::create_directory(work_root, work_error)) {
		mark_rejected(
			result, core::OperationResultCategory::TemporaryStorageFailure,
			filesystem_diagnostic(core::DiagnosticSeverity::WriteBlockingError,
								  "catalog-replacement-work-occupied",
								  "A fresh replacement directory is required.",
								  work_root, work_error));
		return result;
	}

	result.critical_section_entered = true;
	operation.publish_progress(
		"catalog-replacement-rollback-copy",
		platform::ProgressMessageId::CatalogReplacementRollbackCopy,
		std::uint64_t{1}, std::uint64_t{5},
		"Creating full-catalog rollback copy.", false);

	core::Diagnostic active_status_diagnostic;
	const bool active_exists =
		directory_exists(layout.active_catalog_root, active_status_diagnostic);
	if (!active_status_diagnostic.code.empty()) {
		mark_rejected(result,
					  core::OperationResultCategory::DestinationUnavailable,
					  std::move(active_status_diagnostic));
		return result;
	}

	if (active_exists) {
		result.rollback_copy_directory = rollback_copy_path(
			layout, replacement_clock.now(), operation.context().operation_id);
		if (std::optional<core::Diagnostic> copied = copy_directory_tree(
				layout.active_catalog_root, *result.rollback_copy_directory,
				"catalog-rollback-copy-failed",
				"Current catalog could not be copied to the rollback root.")) {
			mark_rejected(
				result, core::OperationResultCategory::TemporaryStorageFailure,
				std::move(*copied));
			return result;
		}
		result.rollback_copy_created = true;
	} else {
		result.add_diagnostic(
			make_diagnostic(core::DiagnosticSeverity::RecoverableWarning,
							"active-catalog-missing-before-replacement",
							"No active catalog directory existed, so no "
							"rollback copy was created.",
							path_text(layout.active_catalog_root)));
	}

	if (result.staged_validation.defaults.needed()
		&& !prepare_restore_defaults(request.staged_catalog_root,
									 result.staged_validation.defaults)) {
		result.review_expired = true;
		mark_rejected(
			result, core::OperationResultCategory::TemporaryStorageFailure,
			make_diagnostic(core::DiagnosticSeverity::WriteBlockingError,
							"catalog-restore-defaults-failed",
							"Missing catalog files could not be prepared. The "
							"current catalog was not changed."));
		return result;
	}

	if (active_exists) {
		operation.publish_progress(
			"catalog-replacement-parking-active",
			platform::ProgressMessageId::CatalogReplacementParkingActive,
			std::uint64_t{2}, std::uint64_t{5},
			"Moving current active catalog aside.", false);
		result.parked_catalog_directory = parked_active_catalog_path(
			layout, operation.context().operation_id);
		if (std::optional<core::Diagnostic> parked = rename_directory(
				layout.active_catalog_root, *result.parked_catalog_directory,
				"catalog-active-park-failed",
				"Current active catalog could not be moved aside.")) {
			result.category = core::OperationResultCategory::ReplacementFailure;
			result.add_diagnostic(std::move(*parked));
			result.review_expired = result.staged_validation.defaults.needed();
			return result;
		}
		result.active_catalog_parked = true;
	}

	if (request.fault_mode
		== CatalogReplacementFaultMode::FailAfterActiveCatalogParked) {
		result.add_diagnostic(
			make_diagnostic(core::DiagnosticSeverity::WriteBlockingError,
							"catalog-replacement-injected-move-failure",
							"Fault injection stopped replacement after the "
							"active catalog was parked."));
		const bool rollback_ok = restore_from_rollback(result, request, layout);
		mark_rollback_outcome(result, rollback_ok);
		return result;
	}

	operation.publish_progress(
		"catalog-replacement-moving-staged",
		platform::ProgressMessageId::CatalogReplacementMovingStaged,
		std::uint64_t{3}, std::uint64_t{5},
		"Moving staged catalog into the active catalog root.", false);
	if (std::optional<core::Diagnostic> moved = rename_directory(
			request.staged_catalog_root, layout.active_catalog_root,
			"catalog-staged-move-failed",
			"Staged catalog could not replace the active catalog root.")) {
		result.add_diagnostic(std::move(*moved));
		const bool rollback_ok = restore_from_rollback(result, request, layout);
		mark_rollback_outcome(result, rollback_ok);
		return result;
	}
	result.staged_catalog_moved = true;

	operation.publish_progress(
		"catalog-replacement-loading",
		platform::ProgressMessageId::CatalogReplacementLoading,
		std::uint64_t{4}, std::uint64_t{5}, "Loading replaced active catalog.",
		false);
	if (request.fault_mode
			== CatalogReplacementFaultMode::ForceImportedLoadFatal
		|| request.fault_mode
			   == CatalogReplacementFaultMode::
				   ForceImportedLoadFatalAndFailRollbackRestore) {
		result.active_validation.load_status =
			persistence::CatalogLoadStatus::Fatal;
		result.active_validation.diagnostics.push_back(make_diagnostic(
			core::DiagnosticSeverity::FatalCatalogError,
			"catalog-imported-load-injected-failure",
			"Fault injection forced imported catalog load failure."));
	} else {
		result.active_validation = validate_staged_catalog(
			layout.active_catalog_root, replacement_clock.now());
	}
	append_diagnostics(result.diagnostics,
					   result.active_validation.diagnostics);
	if (!result.active_validation.import_allowed()) {
		const bool rollback_ok = restore_from_rollback(result, request, layout);
		mark_rollback_outcome(result, rollback_ok);
		return result;
	}

	if (result.parked_catalog_directory.has_value()) {
		result.old_active_cleanup_attempted = true;
		if (std::optional<core::Diagnostic> cleanup = remove_directory_tree(
				*result.parked_catalog_directory,
				"parked-catalog-cleanup-failed",
				"Parked pre-replacement catalog directory could not be "
				"removed.",
				core::DiagnosticSeverity::RecoverableWarning)) {
			result.add_diagnostic(std::move(*cleanup));
		}
	}

	if (result.rollback_copy_created && result.rollback_copy_directory) {
		// During recovery the path provider may have prepared an empty media
		// folder, or the original manifest may be unreadable. Such a copy
		// preserves evidence but must not use up a retained recovery slot.
		if (request.rollback_retention > 0
			&& !validate_staged_catalog(*result.rollback_copy_directory,
										replacement_clock.now())
					.import_allowed()) {
			result.add_diagnostic(
				make_diagnostic(core::DiagnosticSeverity::RecoverableWarning,
								"catalog-rollback-retention-deferred",
								"The previous catalog could not be reopened. "
								"Any older recovery copies were kept.",
								path_text(*result.rollback_copy_directory)));
		} else {
			result.rollback_retention_cleanup_attempted = true;
			if (auto issue = persistence::prune_previous_copies(
					*result.rollback_copy_directory,
					request.rollback_retention))
				result.add_diagnostic(std::move(*issue));
		}
	}

	// Safe mode deliberately left previous startup evidence in place. Only
	// complete its cleanup after installation succeeds, still under the
	// operation gate. Rejection, rollback or cancellation must preserve it.
	if (request.complete_deferred_startup_cleanup) {
		const auto cleanup = persistence::cleanup_startup_temporary_files(
			persistence::CatalogStartupCleanupRequest{
				.app_private_root = request.app_private_root,
				.protected_paths  = {request.staged_catalog_root}});
		append_diagnostics(result.diagnostics, cleanup.diagnostics);
	}
	result.status	= CatalogReplacementStatus::Replaced;
	result.category = core::OperationResultCategory::Success;
	operation.publish_progress(
		"catalog-replacement-done",
		platform::ProgressMessageId::CatalogReplacementCompleted,
		std::uint64_t{5}, std::uint64_t{5}, "Catalog replacement completed.",
		false);
	return result;
}
}	 // namespace shuba::catalog
