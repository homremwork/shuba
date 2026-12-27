#include "Persistence/CatalogStorage.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>

namespace shuba::persistence {
namespace {
constexpr auto recovery_directory_path = std::string_view{"recovery"};
constexpr auto quarantine_directory_path =
	std::string_view{"recovery/quarantine"};

[[nodiscard]] std::array<std::string_view, 5> canonical_metadata_paths() {
	return {manifest_file_path, settings_file_path, items_data_file_path,
			storages_data_file_path, photos_data_file_path};
}

[[nodiscard]] std::array<std::string_view, 8> empty_catalog_directories() {
	return {data_directory_path,
			std::string_view{"media"},
			photo_media_directory_path,
			recovery_directory_path,
			quarantine_directory_path,
			backup_directory_path,
			previous_data_copies_directory_path,
			active_catalog_tmp_directory_path};
}

[[nodiscard]] std::string path_text(const std::filesystem::path& path) {
	return path.generic_string();
}

[[nodiscard]] bool is_supported_metadata_relative_path(
	const std::filesystem::path& path) {
	if (path.empty() || path.is_absolute())
		return false;

	for (const auto& part : path)
		if (part == "..")
			return false;

	const auto text			   = path.lexically_normal().generic_string();
	const auto supported_paths = canonical_metadata_paths();
	return std::ranges::any_of(
		supported_paths,
		[&](std::string_view candidate) { return text == candidate; });
}

[[nodiscard]] bool is_metadata_temp_name(
	const std::filesystem::path& filename) {
	const auto text = filename.string();
	if (!text.starts_with('.') || !text.ends_with(".tmp"))
		return false;
	for (const auto path : canonical_metadata_paths()) {
		const auto prefix =
			"." + std::filesystem::path{path}.filename().string() + ".";
		if (text.starts_with(prefix) && text.size() > prefix.size() + 4
			&& core::validate_file_safe_identifier_text(
				std::string_view{text}.substr(prefix.size(),
											  text.size() - prefix.size() - 4)))
			return true;
	}
	return false;
}

[[nodiscard]] std::uint64_t absolute_milliseconds(std::int64_t value) noexcept {
	if (value >= 0)
		return static_cast<std::uint64_t>(value);

	return static_cast<std::uint64_t>(-(value + 1)) + 1U;
}

[[nodiscard]] std::filesystem::path normalized_absolute_path(
	const std::filesystem::path& path) {
	std::error_code error;
	std::filesystem::path absolute_path =
		std::filesystem::absolute(path, error);
	if (error)
		absolute_path = path;
	return absolute_path.lexically_normal();
}

[[nodiscard]] bool path_is_same_or_nested_under(
	const std::filesystem::path& candidate,
	const std::filesystem::path& parent) {
	const std::filesystem::path normalized_candidate =
		normalized_absolute_path(candidate);
	const std::filesystem::path normalized_parent =
		normalized_absolute_path(parent);

	std::filesystem::path::const_iterator parent_iterator =
		normalized_parent.begin();
	std::filesystem::path::const_iterator candidate_iterator =
		normalized_candidate.begin();
	for (; parent_iterator != normalized_parent.end();
		 ++parent_iterator, ++candidate_iterator) {
		if (candidate_iterator == normalized_candidate.end())
			return false;
		if (*candidate_iterator != *parent_iterator)
			return false;
	}

	return true;
}

[[nodiscard]] bool path_has_cleanup_protection(
	const std::filesystem::path& cleanup_entry,
	const std::vector<std::filesystem::path>& protected_paths) {
	return std::ranges::any_of(
		protected_paths,
		[&cleanup_entry](const std::filesystem::path& protected_path) {
		return path_is_same_or_nested_under(cleanup_entry, protected_path)
			   || path_is_same_or_nested_under(protected_path, cleanup_entry);
	});
}

[[nodiscard]] core::Diagnostic make_diagnostic(
	core::DiagnosticSeverity severity, std::string code, std::string message,
	std::string technical_details = {}) {
	return {.severity		   = severity,
			.code			   = std::move(code),
			.message		   = std::move(message),
			.technical_details = std::move(technical_details)};
}

[[nodiscard]] CatalogStorageResult make_failure(
	core::OperationResultCategory category, core::Diagnostic diagnostic,
	std::optional<std::filesystem::path> temp_path = std::nullopt) {
	return {.category	 = category,
			.diagnostics = {std::move(diagnostic)},
			.temp_path	 = std::move(temp_path)};
}

[[nodiscard]] core::Diagnostic filesystem_diagnostic(
	core::DiagnosticSeverity severity, std::string code, std::string message,
	const std::filesystem::path& path, const std::error_code& error) {
	auto details = path_text(path);
	if (error)
		details += ": " + error.message();
	return make_diagnostic(severity, std::move(code), std::move(message),
						   std::move(details));
}

[[nodiscard]] CatalogStorageResult validate_commit_target(
	const std::filesystem::path& relative_target_path,
	const core::OperationIdentifier& operation_id) {
	if (!is_supported_metadata_relative_path(relative_target_path)) {
		return make_failure(
			core::OperationResultCategory::ValidationFailure,
			make_diagnostic(core::DiagnosticSeverity::ActionValidationError,
							"unsupported_metadata_path",
							"Metadata commit target is not a first-version "
							"canonical metadata file.",
							path_text(relative_target_path)));
	}

	if (!core::validate_file_safe_identifier_text(operation_id.value())) {
		return make_failure(
			core::OperationResultCategory::ValidationFailure,
			make_diagnostic(
				core::DiagnosticSeverity::ActionValidationError,
				"unsafe_operation_id",
				"Metadata commit operation identifier is not file-safe.",
				operation_id.value()));
	}

	return {};
}

namespace fs = std::filesystem;

// A missing path is expected on first launch. A symlink (including a broken
// one) or an unreadable path must never be treated as an empty directory.
[[nodiscard]] fs::file_type path_kind(const fs::path& path) {
	std::error_code error;
	return fs::symlink_status(path, error).type();
}

[[nodiscard]] bool directory_or_missing(const fs::path& path) {
	const auto kind = path_kind(path);
	return kind == fs::file_type::not_found || kind == fs::file_type::directory;
}

[[nodiscard]] std::optional<core::Diagnostic> create_directories_or_diagnostic(
	const std::filesystem::path& path, std::string code, std::string message) {
	auto error = std::error_code{};
	if (!directory_or_missing(path.parent_path())
		|| !directory_or_missing(path))
		return filesystem_diagnostic(
			core::DiagnosticSeverity::WriteBlockingError, std::move(code),
			std::move(message), path, error);
	std::filesystem::create_directories(path, error);
	if (!error)
		return std::nullopt;

	return filesystem_diagnostic(core::DiagnosticSeverity::WriteBlockingError,
								 std::move(code), std::move(message), path,
								 error);
}

[[nodiscard]] std::optional<core::Diagnostic> write_text_file(
	const std::filesystem::path& path, std::string_view text) {
	auto output = std::ofstream{path, std::ios::binary | std::ios::noreplace};
	if (!output.is_open()) {
		return make_diagnostic(
			core::DiagnosticSeverity::WriteBlockingError, "temp_write_failed",
			"Temporary metadata file could not be opened.", path_text(path));
	}

	output.write(text.data(), static_cast<std::streamsize>(text.size()));
	if (!output) {
		return make_diagnostic(
			core::DiagnosticSeverity::WriteBlockingError, "temp_write_failed",
			"Temporary metadata file write failed.", path_text(path));
	}

	output.flush();
	if (!output) {
		return make_diagnostic(
			core::DiagnosticSeverity::WriteBlockingError, "temp_flush_failed",
			"Temporary metadata file flush failed.", path_text(path));
	}

	output.close();
	if (!output) {
		return make_diagnostic(
			core::DiagnosticSeverity::WriteBlockingError, "temp_close_failed",
			"Temporary metadata file close failed.", path_text(path));
	}

	return std::nullopt;
}

void remove_temp_if_owned(const std::filesystem::path& temp_path) noexcept {
	auto ignored = std::error_code{};
	std::filesystem::remove(temp_path, ignored);
}

[[nodiscard]] CatalogStorageResult prepare_validated_temp_file(
	const std::filesystem::path& active_catalog_root,
	const std::filesystem::path& relative_target_path, std::string_view content,
	std::string_view group_name, const MetadataTextValidator& validator,
	bool allow_replace) {
	if (!is_supported_metadata_relative_path(relative_target_path)) {
		return make_failure(
			core::OperationResultCategory::ValidationFailure,
			make_diagnostic(core::DiagnosticSeverity::ActionValidationError,
							"unsupported_metadata_path",
							"Metadata commit target is not a first-version "
							"canonical metadata file.",
							path_text(relative_target_path)));
	}

	const auto target_path = active_catalog_root / relative_target_path;
	const auto temp_path   = metadata_temp_file_path(
		active_catalog_root, relative_target_path, group_name);

	const auto target_kind = path_kind(target_path);
	if (active_catalog_root.empty()
		|| !directory_or_missing(active_catalog_root)
		|| !directory_or_missing(target_path.parent_path())
		|| (target_kind != fs::file_type::not_found
			&& target_kind != fs::file_type::regular)) {
		return make_failure(
			core::OperationResultCategory::DestinationUnavailable,
			make_diagnostic(core::DiagnosticSeverity::WriteBlockingError,
							"metadata_target_status_failed",
							"Metadata must use a regular file in the catalog.",
							path_text(target_path)),
			temp_path);
	}
	auto result = CatalogStorageResult{.temp_path = temp_path};

	if (auto diagnostic = create_directories_or_diagnostic(
			target_path.parent_path(), "metadata_parent_unavailable",
			"Canonical metadata parent directory could not be created.")) {
		return make_failure(
			core::OperationResultCategory::DestinationUnavailable,
			std::move(*diagnostic), temp_path);
	}

	auto error				 = std::error_code{};
	const auto target_exists = std::filesystem::exists(target_path, error);
	if (error) {
		return make_failure(
			core::OperationResultCategory::DestinationUnavailable,
			filesystem_diagnostic(
				core::DiagnosticSeverity::WriteBlockingError,
				"metadata_target_status_failed",
				"Canonical metadata target status could not be checked.",
				target_path, error),
			temp_path);
	}

	if (!allow_replace && target_exists) {
		return make_failure(
			core::OperationResultCategory::ValidationFailure,
			make_diagnostic(core::DiagnosticSeverity::ActionValidationError,
							"metadata_target_exists",
							"Empty catalog initialization would overwrite "
							"existing canonical metadata.",
							path_text(target_path)),
			temp_path);
	}

	if (auto diagnostic = write_text_file(temp_path, content)) {
		return make_failure(
			core::OperationResultCategory::TemporaryStorageFailure,
			std::move(*diagnostic), temp_path);
	}

	if (validator) {
		const auto temp_text =
			read_catalog_text(active_catalog_root, temp_path);
		if (!temp_text || *temp_text != content) {
			remove_temp_if_owned(temp_path);
			return make_failure(
				core::OperationResultCategory::TemporaryStorageFailure,
				make_diagnostic(
					core::DiagnosticSeverity::WriteBlockingError,
					"temp_validation_read_failed",
					"Temporary metadata did not match the complete write.",
					path_text(temp_path)),
				temp_path);
		}

		if (auto validation_diagnostic = validator(*temp_text)) {
			remove_temp_if_owned(temp_path);
			return make_failure(
				core::OperationResultCategory::ValidationFailure,
				std::move(*validation_diagnostic), temp_path);
		}
	}

	if (!allow_replace) {
		error.clear();
		if (std::filesystem::exists(target_path, error) || error) {
			remove_temp_if_owned(temp_path);
			return make_failure(
				core::OperationResultCategory::ValidationFailure,
				make_diagnostic(core::DiagnosticSeverity::ActionValidationError,
								"metadata_target_exists",
								"Empty catalog initialization target appeared "
								"before replacement.",
								path_text(target_path)),
				temp_path);
		}
	}

	return result;
}

[[nodiscard]] std::optional<core::Diagnostic> replace_temp_file(
	const std::filesystem::path& temp_path,
	const std::filesystem::path& target_path) {
	auto error = std::error_code{};
	std::filesystem::rename(temp_path, target_path, error);
	if (!error)
		return std::nullopt;

	remove_temp_if_owned(temp_path);
	return filesystem_diagnostic(core::DiagnosticSeverity::WriteBlockingError,
								 "metadata_replace_failed",
								 "Validated temporary metadata file could not "
								 "replace the canonical file.",
								 target_path, error);
}

struct PreviousCopyAttempt final {
	bool created{};
	std::filesystem::path directory;
	std::vector<core::Diagnostic> diagnostics;
};

[[nodiscard]] PreviousCopyAttempt create_previous_metadata_copy_group(
	const std::filesystem::path& active_catalog_root,
	std::string_view group_name) {
	auto attempt =
		PreviousCopyAttempt{.directory = previous_metadata_copy_directory(
								active_catalog_root, group_name)};

	auto error = std::error_code{};
	const auto root = attempt.directory.parent_path();
	const bool safe_root =
		directory_or_missing(root.parent_path()) && directory_or_missing(root);
	if (safe_root)
		fs::create_directories(root, error);
	if (!safe_root || error
		|| !fs::create_directory(attempt.directory, error)) {
		attempt.diagnostics.push_back(filesystem_diagnostic(
			core::DiagnosticSeverity::RecoverableWarning,
			"previous_copy_failed",
			"Previous metadata copy group could not be created.",
			attempt.directory, error));
		return attempt;
	}

	auto copied_count = std::size_t{};
	auto failed_count = std::size_t{};
	for (const auto relative_text : canonical_metadata_paths()) {
		const auto relative_path =
			std::filesystem::path{std::string{relative_text}};
		const auto source_path = active_catalog_root / relative_path;
		error.clear();
		if (path_kind(source_path.parent_path()) != fs::file_type::directory
			|| path_kind(source_path) != fs::file_type::regular)
			continue;

		const auto destination_path = attempt.directory / relative_path;
		error.clear();
		std::filesystem::create_directories(destination_path.parent_path(),
											error);
		if (error) {
			++failed_count;
			continue;
		}

		error.clear();
		std::filesystem::copy_file(source_path, destination_path,
								   std::filesystem::copy_options::none, error);
		if (error) {
			++failed_count;
			continue;
		}

		++copied_count;
	}

	if (copied_count == canonical_metadata_paths().size()
		&& failed_count == 0U) {
		attempt.created = true;
		return attempt;
	}

	attempt.diagnostics.push_back(make_diagnostic(
		core::DiagnosticSeverity::RecoverableWarning,
		"previous_copy_incomplete",
		"Previous metadata copy group was incomplete; metadata commit will "
		"continue.",
		"copied=" + std::to_string(copied_count)
			+ "; failed=" + std::to_string(failed_count)
			+ "; expected=" + std::to_string(canonical_metadata_paths().size())
			+ "; directory=" + path_text(attempt.directory)));
	return attempt;
}

[[nodiscard]] std::optional<core::Diagnostic> validate_manifest_text(
	std::string_view text) {
	const auto parsed = parse_manifest_json(text);
	if (parsed.succeeded())
		return std::nullopt;

	auto details = std::string{};
	if (parsed.diagnostic)
		details = parsed.diagnostic->message;
	return make_diagnostic(
		core::DiagnosticSeverity::WriteBlockingError,
		"manifest_validation_failed",
		"Serialized manifest failed validation before replacement.", details);
}

[[nodiscard]] std::optional<core::Diagnostic> validate_settings_text(
	std::string_view text) {
	const auto parsed = parse_settings_json(text);
	if (parsed.succeeded())
		return std::nullopt;

	auto details = std::string{};
	if (parsed.diagnostic)
		details = parsed.diagnostic->message;
	return make_diagnostic(
		core::DiagnosticSeverity::WriteBlockingError,
		"settings_validation_failed",
		"Serialized settings failed validation before replacement.", details);
}

[[nodiscard]] std::optional<core::Diagnostic> validate_empty_jsonl_text(
	std::string_view text) {
	if (text.empty())
		return std::nullopt;

	return make_diagnostic(
		core::DiagnosticSeverity::WriteBlockingError,
		"empty_jsonl_validation_failed",
		"Empty catalog initializer attempted to write non-empty entity JSONL.");
}

void append_cleanup_warning(CatalogStorageResult& result, std::string code,
							std::string message,
							const std::filesystem::path& path,
							const std::error_code& error) {
	result.add_diagnostic(filesystem_diagnostic(
		core::DiagnosticSeverity::RecoverableWarning, std::move(code),
		std::move(message), path, error));
}

[[nodiscard]] CatalogStorageResult interrupted_replacement_error(
	const fs::path& path, const std::error_code& error = {}) {
	return make_failure(
		core::OperationResultCategory::ReplacementFailure,
		filesystem_diagnostic(core::DiagnosticSeverity::FatalCatalogError,
							  "catalog-replacement-interrupted-blocked",
							  "The previous catalog could not be restored "
							  "safely. The remaining files have been kept.",
							  path, error));
}

// The Android and test providers may have recreated media/photos before
// startup. Only remove these known, empty directories, never a file, link
// or a tree. The final rename can replace an empty directory atomically.
[[nodiscard]] bool clear_empty_media_directories(const fs::path& root,
												 std::error_code& error) {
	const auto media = root / "media";
	if (!directory_or_missing(media) || !directory_or_missing(media / "photos"))
		return false;
	for (const auto& path : {media / "photos", media}) {
		if (path_kind(path) == fs::file_type::not_found)
			continue;
		if (!fs::remove(path, error) || error)
			return false;
	}
	return true;
}

void prune_empty_replacement_jobs(const fs::path& work) {
	if (path_kind(work) != fs::file_type::directory)
		return;
	std::error_code error;
	for (fs::directory_iterator it{work, error}, end; !error && it != end;
		 it.increment(error)) {
		if (path_kind(it->path()) != fs::file_type::directory
			|| !core::validate_file_safe_identifier_text(
				it->path().filename().string()))
			continue;
		// Never recurse. A nonempty job may be the only pre-import catalog.
		std::error_code ignored;
		fs::remove(it->path(), ignored);
	}
}

void cleanup_directory_contents(
	CatalogStorageResult& result, const std::filesystem::path& directory,
	const std::vector<std::filesystem::path>& protected_paths) {
	result.cleanup_attempted = true;
	if (!directory_or_missing(directory)
		|| !directory_or_missing(directory.parent_path())) {
		append_cleanup_warning(result, "temp_cleanup_failed",
							   "Temporary cleanup requires a real directory.",
							   directory, {});
		return;
	}
	auto error = std::error_code{};
	std::filesystem::create_directories(directory, error);
	if (error) {
		append_cleanup_warning(
			result, "temp_cleanup_failed",
			"Temporary directory could not be created for cleanup.", directory,
			error);
		return;
	}

	auto iterator = std::filesystem::directory_iterator{directory, error};
	if (error) {
		append_cleanup_warning(
			result, "temp_cleanup_failed",
			"Temporary directory could not be listed for cleanup.", directory,
			error);
		return;
	}

	for (const auto& entry : iterator) {
		if (path_has_cleanup_protection(entry.path(), protected_paths))
			continue;

		error.clear();
		std::filesystem::remove_all(entry.path(), error);
		if (error) {
			append_cleanup_warning(result, "temp_cleanup_failed",
								   "Temporary leftover could not be removed.",
								   entry.path(), error);
		} else {
			++result.cleanup_removed_entry_count;
		}
	}
}

void cleanup_metadata_temp_files(CatalogStorageResult& result,
								 const std::filesystem::path& directory) {
	result.cleanup_attempted = true;
	auto error				 = std::error_code{};
	if (path_kind(directory) != fs::file_type::directory
		|| !directory_or_missing(directory.parent_path()))
		return;

	auto iterator = std::filesystem::directory_iterator{directory, error};
	if (error) {
		append_cleanup_warning(
			result, "temp_cleanup_failed",
			"Metadata directory could not be listed for temp cleanup.",
			directory, error);
		return;
	}

	for (const auto& entry : iterator) {
		if (!is_metadata_temp_name(entry.path().filename())
			|| path_kind(entry.path()) != fs::file_type::regular)
			continue;

		error.clear();
		std::filesystem::remove(entry.path(), error);
		if (error) {
			append_cleanup_warning(
				result, "temp_cleanup_failed",
				"Metadata temp leftover could not be removed.", entry.path(),
				error);
		} else {
			++result.cleanup_removed_entry_count;
		}
	}
}

[[nodiscard]] bool active_catalog_contains_canonical_metadata(
	const std::filesystem::path& active_catalog_root,
	core::Diagnostic& diagnostic) {
	for (const auto relative_text : canonical_metadata_paths()) {
		const auto path	  = active_catalog_root
							/ std::filesystem::path{std::string{relative_text}};
		auto error		  = std::error_code{};
		const auto status = fs::symlink_status(path, error);
		if (status.type() == fs::file_type::not_found)
			continue;
		if (error) {
			diagnostic = filesystem_diagnostic(
				core::DiagnosticSeverity::WriteBlockingError,
				"metadata_target_status_failed",
				"Existing catalog metadata status could not be checked.", path,
				error);
			return true;
		}

		return true;
	}

	return false;
}

[[nodiscard]] CatalogStorageResult write_initial_file(
	const std::filesystem::path& active_catalog_root,
	const std::filesystem::path& relative_target_path, std::string_view text,
	std::string_view group_name, const MetadataTextValidator& validator) {
	auto prepared =
		prepare_validated_temp_file(active_catalog_root, relative_target_path,
									text, group_name, validator, false);
	if (prepared.failed())
		return prepared;

	const auto target_path = active_catalog_root / relative_target_path;
	if (auto diagnostic = replace_temp_file(*prepared.temp_path, target_path)) {
		remove_temp_if_owned(*prepared.temp_path);
		return make_failure(core::OperationResultCategory::ReplacementFailure,
							std::move(*diagnostic), prepared.temp_path);
	}

	prepared.changed_canonical_file = true;
	return prepared;
}

void cleanup_initialized_files(const std::vector<fs::path>& created,
							   CatalogStorageResult& result) {
	for (const auto& file : created) {
		std::error_code error;
		fs::remove(file, error);
		if (error)
			result.add_diagnostic(filesystem_diagnostic(
				core::DiagnosticSeverity::RecoverableWarning,
				"partial_init_cleanup_failed",
				"A new catalog file could not be removed after initialization "
				"failed.",
				file, error));
	}
}
}	 // namespace

bool CatalogStorageResult::succeeded() const noexcept {
	return category == core::OperationResultCategory::Success;
}

bool CatalogStorageResult::failed() const noexcept {
	return !succeeded();
}

bool CatalogStorageResult::has_warnings() const noexcept {
	return std::ranges::any_of(diagnostics, [](const auto& diagnostic) {
		return diagnostic.severity
			   == core::DiagnosticSeverity::RecoverableWarning;
	});
}

CatalogStorageResult::operator bool() const noexcept {
	return succeeded();
}

void CatalogStorageResult::add_diagnostic(core::Diagnostic diagnostic) {
	diagnostics.push_back(std::move(diagnostic));
}

CatalogContainerLayout make_catalog_container_layout(
	std::filesystem::path app_private_root) {
	auto layout				= CatalogContainerLayout{};
	layout.app_private_root = std::move(app_private_root);
	layout.active_catalog_root =
		layout.app_private_root
		/ std::filesystem::path{std::string{active_catalog_directory_name}};
	layout.catalog_rollbacks_root =
		layout.app_private_root
		/ std::filesystem::path{std::string{catalog_rollbacks_directory_name}};
	layout.operation_tmp_root =
		layout.app_private_root
		/ std::filesystem::path{std::string{operation_tmp_directory_name}};
	return layout;
}

std::string previous_copy_group_name(
	core::EpochMilliseconds timestamp,
	const core::OperationIdentifier& operation_id) {
	const auto count = timestamp.count();
	auto output		 = std::ostringstream{};
	output << (count < 0 ? 'n' : 'p') << std::setw(20) << std::setfill('0')
		   << absolute_milliseconds(count) << '-' << operation_id.value();
	return output.str();
}

std::optional<core::EpochMilliseconds> previous_copy_time(
	std::string_view name) noexcept {
	// Match exactly the positive/negative, zero-padded group name written by
	// previous_copy_group_name. Ignore user-created or malformed directories.
	if (name.size() <= 22 || (name.front() != 'p' && name.front() != 'n')
		|| name[21] != '-'
		|| !core::validate_file_safe_identifier_text(name.substr(22)))
		return std::nullopt;
	std::uint64_t magnitude{};
	const auto* end	  = name.data() + 21;
	const auto parsed = std::from_chars(name.data() + 1, end, magnitude);
	if (parsed.ec != std::errc{} || parsed.ptr != end)
		return std::nullopt;
	using Millis	   = core::EpochMilliseconds;
	using Rep		   = Millis::rep;
	constexpr auto max = static_cast<std::uint64_t>(Millis::max().count());
	if (name.front() == 'p') {
		if (magnitude > max)
			return std::nullopt;
		return Millis{static_cast<Rep>(magnitude)};
	}
	if (magnitude == 0 || magnitude > max + 1)
		return std::nullopt;
	if (magnitude == max + 1)
		return Millis::min();
	return Millis{-static_cast<Rep>(magnitude)};
}

std::optional<core::Diagnostic> prune_previous_copies(
	const fs::path& created_copy, std::size_t retention) {
	const auto root		= created_copy.parent_path();
	const auto rollback = root.filename() == catalog_rollbacks_directory_name;
	std::error_code error;
	const auto warning = [&](const fs::path& path) {
		return filesystem_diagnostic(
			core::DiagnosticSeverity::RecoverableWarning,
			rollback ? "catalog-rollback-retention-failed"
					 : "previous_copy_retention_failed",
			"Some old catalog copies could not be removed.", path, error);
	};
	if ((!rollback
		 && root.filename()
				!= fs::path{previous_data_copies_directory_path}.filename())
		|| path_kind(root) != fs::file_type::directory
		|| path_kind(created_copy) != fs::file_type::directory
		|| !previous_copy_time(created_copy.filename().string()))
		return warning(root);
	struct Entry final {
		core::EpochMilliseconds time;
		fs::path path;
	};
	std::vector<Entry> older;
	for (fs::directory_iterator it{root, error}, end; !error && it != end;
		 it.increment(error)) {
		if (it->path() == created_copy
			|| path_kind(it->path()) != fs::file_type::directory)
			continue;
		if (const auto time =
				previous_copy_time(it->path().filename().string()))
			older.push_back({*time, it->path()});
	}
	if (error)
		return warning(root);
	if (older.size() < retention)
		return std::nullopt;
	// The device clock may have gone backwards or reused a timestamp. Always
	// reserve the first slot for the copy made by this successful operation.
	std::ranges::sort(older, [](const Entry& a, const Entry& b) {
		return a.time != b.time ? a.time > b.time : a.path > b.path;
	});
	for (std::size_t index = retention == 0 ? 0 : retention - 1;
		 index < older.size(); ++index) {
		fs::remove_all(older[index].path, error);
		if (error)
			return warning(older[index].path);
	}
	if (retention == 0) {
		fs::remove_all(created_copy, error);
		if (error)
			return warning(created_copy);
	}
	return std::nullopt;
}

std::filesystem::path previous_metadata_copy_directory(
	const std::filesystem::path& active_catalog_root,
	std::string_view group_name) {
	return active_catalog_root
		   / std::filesystem::path{std::string{
			   previous_data_copies_directory_path}}
		   / std::filesystem::path{std::string{group_name}};
}

std::filesystem::path metadata_temp_file_path(
	const std::filesystem::path& active_catalog_root,
	const std::filesystem::path& relative_target_path,
	std::string_view group_name) {
	const auto target_path = active_catalog_root / relative_target_path;
	auto temp_name = std::string{"."} + target_path.filename().string() + "."
					 + std::string{group_name} + ".tmp";
	return target_path.parent_path() / std::move(temp_name);
}

CatalogStorageResult initialize_empty_catalog(
	const EmptyCatalogInitializationRequest& request) {
	if (request.app_private_root.empty()
		|| !core::validate_file_safe_identifier_text(
			request.operation_id.value()))
		return make_failure(
			core::OperationResultCategory::ValidationFailure,
			make_diagnostic(core::DiagnosticSeverity::ActionValidationError,
							"invalid_initialization_target",
							"A private root and a file-safe operation "
							"identifier are required."));
	const auto layout = make_catalog_container_layout(request.app_private_root);
	const auto group_name =
		previous_copy_group_name(request.created_at, request.operation_id);

	auto status_diagnostic = core::Diagnostic{};
	if (active_catalog_contains_canonical_metadata(layout.active_catalog_root,
												   status_diagnostic)) {
		if (!status_diagnostic.code.empty()) {
			return make_failure(
				core::OperationResultCategory::DestinationUnavailable,
				std::move(status_diagnostic));
		}

		return make_failure(
			core::OperationResultCategory::ValidationFailure,
			make_diagnostic(core::DiagnosticSeverity::ActionValidationError,
							"catalog_already_initialized",
							"Empty catalog initialization would overwrite "
							"existing canonical metadata.",
							path_text(layout.active_catalog_root)));
	}

	if (auto diagnostic = create_directories_or_diagnostic(
			layout.app_private_root, "app_private_root_unavailable",
			"App-private catalog container directory could not be created.")) {
		return make_failure(
			core::OperationResultCategory::DestinationUnavailable,
			std::move(*diagnostic));
	}

	if (auto diagnostic = create_directories_or_diagnostic(
			layout.catalog_rollbacks_root, "rollback_root_unavailable",
			"Full-catalog rollback root directory could not be created.")) {
		return make_failure(
			core::OperationResultCategory::DestinationUnavailable,
			std::move(*diagnostic));
	}

	if (auto diagnostic = create_directories_or_diagnostic(
			layout.operation_tmp_root, "operation_tmp_unavailable",
			"Operation temporary directory could not be created.")) {
		return make_failure(
			core::OperationResultCategory::DestinationUnavailable,
			std::move(*diagnostic));
	}

	for (const auto relative_text : empty_catalog_directories()) {
		const auto directory =
			layout.active_catalog_root
			/ std::filesystem::path{std::string{relative_text}};
		if (auto diagnostic = create_directories_or_diagnostic(
				directory, "catalog_directory_unavailable",
				"Empty catalog directory could not be created.")) {
			auto result = make_failure(
				core::OperationResultCategory::DestinationUnavailable,
				std::move(*diagnostic));
			return result;
		}
	}

	const auto fixture =
		make_empty_catalog_fixture(request.catalog_id, request.created_at);
	const auto manifest_json = serialize_manifest_json(fixture.manifest);
	if (!manifest_json.succeeded()) {
		auto result = make_failure(
			core::OperationResultCategory::InternalError,
			make_diagnostic(core::DiagnosticSeverity::WriteBlockingError,
							"manifest_serialization_failed",
							"Empty catalog manifest could not be serialized."));
		return result;
	}

	const auto settings_json = serialize_settings_json(fixture.settings);
	if (!settings_json.succeeded()) {
		auto result = make_failure(
			core::OperationResultCategory::InternalError,
			make_diagnostic(core::DiagnosticSeverity::WriteBlockingError,
							"settings_serialization_failed",
							"Empty catalog settings could not be serialized."));
		return result;
	}

	const auto files = std::array{
		std::pair{std::filesystem::path{std::string{manifest_file_path}},
				  std::pair{std::string_view{manifest_json.json},
							MetadataTextValidator{validate_manifest_text}}},
		std::pair{std::filesystem::path{std::string{settings_file_path}},
				  std::pair{std::string_view{settings_json.json},
							MetadataTextValidator{validate_settings_text}}},
		std::pair{std::filesystem::path{std::string{items_data_file_path}},
				  std::pair{std::string_view{fixture.items_jsonl},
							MetadataTextValidator{validate_empty_jsonl_text}}},
		std::pair{std::filesystem::path{std::string{storages_data_file_path}},
				  std::pair{std::string_view{fixture.storages_jsonl},
							MetadataTextValidator{validate_empty_jsonl_text}}},
		std::pair{std::filesystem::path{std::string{photos_data_file_path}},
				  std::pair{std::string_view{fixture.photos_jsonl},
							MetadataTextValidator{validate_empty_jsonl_text}}}};

	auto result = CatalogStorageResult{};
	// The path provider may already own media and startup reports in this
	// root. Roll back only canonical files written by this initialization.
	std::vector<fs::path> created;
	for (const auto& [relative_path, text_and_validator] : files) {
		const auto& [text, validator] = text_and_validator;
		auto written =
			write_initial_file(layout.active_catalog_root, relative_path, text,
							   group_name, validator);
		if (written.failed()) {
			cleanup_initialized_files(created, written);
			return written;
		}

		created.push_back(layout.active_catalog_root / relative_path);
		result.changed_canonical_file = true;
	}

	return result;
}

CatalogStorageResult commit_metadata_file(
	const CatalogMetadataCommitRequest& request) {
	if (auto validation = validate_commit_target(request.relative_target_path,
												 request.operation_id);
		validation.failed()) {
		return validation;
	}

	const auto group_name =
		previous_copy_group_name(request.committed_at, request.operation_id);
	auto result = prepare_validated_temp_file(
		request.active_catalog_root, request.relative_target_path,
		request.serialized_content, group_name, request.validator, true);
	if (result.failed())
		return result;

	const auto target_path =
		request.active_catalog_root / request.relative_target_path;

	auto error				 = std::error_code{};
	const auto target_exists = std::filesystem::exists(target_path, error);
	if (error) {
		remove_temp_if_owned(*result.temp_path);
		return make_failure(
			core::OperationResultCategory::DestinationUnavailable,
			filesystem_diagnostic(core::DiagnosticSeverity::WriteBlockingError,
								  "metadata_target_status_failed",
								  "Canonical metadata target status could not "
								  "be checked before previous copy.",
								  target_path, error),
			result.temp_path);
	}

	if (request.create_previous_copy && target_exists) {
		auto previous = create_previous_metadata_copy_group(
			request.active_catalog_root, group_name);
		result.previous_copy_directory = previous.directory;
		result.previous_copy_created   = previous.created;
		for (auto& diagnostic : previous.diagnostics)
			result.add_diagnostic(std::move(diagnostic));
	}

	if (auto diagnostic = replace_temp_file(*result.temp_path, target_path)) {
		remove_temp_if_owned(*result.temp_path);
		result.category = core::OperationResultCategory::ReplacementFailure;
		result.add_diagnostic(std::move(*diagnostic));
		return result;
	}

	result.changed_canonical_file = true;

	if (result.previous_copy_created && result.previous_copy_directory
		&& request.previous_copy_retention > 0U) {
		if (auto diagnostic =
				prune_previous_copies(*result.previous_copy_directory,
									  request.previous_copy_retention)) {
			result.add_diagnostic(std::move(*diagnostic));
		}
	}

	return result;
}

bool is_real_directory(const fs::path& root, const fs::path& directory) {
	if (path_kind(root) != fs::file_type::directory)
		return false;
	if (directory == root)
		return true;
	const auto relative = directory.lexically_relative(root);
	if (relative.empty())
		return false;
	auto current = root;
	for (const auto& part : relative) {
		if (part.empty() || part == ".." || part == ".")
			return false;
		current /= part;
		if (path_kind(current) != fs::file_type::directory)
			return false;
	}
	return true;
}

std::optional<std::string> read_catalog_text(const fs::path& root,
											 const fs::path& path) {
	if (!is_real_directory(root, path.parent_path())
		|| path_kind(path) != fs::file_type::regular)
		return std::nullopt;

	std::error_code error;
	const auto bytes = fs::file_size(path, error);
	std::string text;
	if (error || bytes > text.max_size()
		|| bytes > static_cast<std::uintmax_t>(
			   std::numeric_limits<std::streamsize>::max()))
		return std::nullopt;

	std::ifstream input(path, std::ios::binary);
	if (!input)
		return std::nullopt;
	text.resize(static_cast<std::size_t>(bytes));
	// Streaming the file buffer into an ostringstream can silently retain a
	// prefix on a read failure. Check both the full length and the final EOF.
	if (!input.read(text.data(), static_cast<std::streamsize>(bytes))
		|| input.peek() != std::char_traits<char>::eof() || input.bad())
		return std::nullopt;
	return text;
}

bool is_regular_catalog_tree(const fs::path& root) {
	if (path_kind(root) != fs::file_type::directory)
		return false;
	std::error_code error;
	for (fs::recursive_directory_iterator it{root, error}, end;
		 !error && it != end; it.increment(error)) {
		const auto status = it->symlink_status(error);
		if (error
			|| (!fs::is_regular_file(status) && !fs::is_directory(status)))
			return false;
	}
	return !error;
}

CatalogStorageResult recover_interrupted_catalog_replacement(
	const std::filesystem::path& app_private_root) {
	const auto layout  = make_catalog_container_layout(app_private_root);
	const auto& active = layout.active_catalog_root;
	if (app_private_root.empty() || !directory_or_missing(app_private_root)
		|| !directory_or_missing(active)
		|| !directory_or_missing(layout.operation_tmp_root))
		return interrupted_replacement_error(app_private_root);
	const auto work =
		layout.operation_tmp_root / replacement_work_directory_name;
	if (path_kind(work) == fs::file_type::not_found)
		return {};
	core::Diagnostic existing;
	if (active_catalog_contains_canonical_metadata(active, existing)) {
		if (!existing.code.empty())
			return interrupted_replacement_error(active);
		// Even incomplete active metadata takes precedence. Recovery must
		// never roll a later edit back or silently choose between catalogs.
		return {};
	}
	if (path_kind(work) != fs::file_type::directory)
		return interrupted_replacement_error(work);

	std::optional<fs::path> parked;
	std::error_code error;
	for (fs::directory_iterator it{work, error}, end; !error && it != end;
		 it.increment(error)) {
		if (path_kind(it->path()) != fs::file_type::directory)
			return interrupted_replacement_error(it->path());
		const auto candidate = it->path() / parked_catalog_directory_name;
		const auto kind		 = path_kind(candidate);
		if (kind == fs::file_type::not_found)
			continue;
		if (parked || kind != fs::file_type::directory
			|| !core::validate_file_safe_identifier_text(
				it->path().filename().string())
			|| path_kind(candidate / manifest_file_path)
				   != fs::file_type::regular
			|| !is_regular_catalog_tree(candidate))
			return interrupted_replacement_error(candidate);
		parked = candidate;
	}
	if (error)
		return interrupted_replacement_error(work, error);
	if (!parked)
		return {};
	if (!clear_empty_media_directories(active, error))
		return interrupted_replacement_error(active, error);

	fs::rename(*parked, active, error);
	if (error)
		return interrupted_replacement_error(active, error);
	return {.diagnostics			= {make_diagnostic(
				   core::DiagnosticSeverity::RecoverableWarning,
				   "catalog-replacement-interrupted-restored",
				   "An interrupted import left no active catalog. The previous "
						   "catalog was restored.")},
			.changed_canonical_file = true};
}

CatalogStorageResult cleanup_startup_temporary_files(
	const CatalogStartupCleanupRequest& request) {
	const auto layout = make_catalog_container_layout(request.app_private_root);
	auto result		  = CatalogStorageResult{};

	result.active_catalog_tmp_cleanup_attempted = true;
	cleanup_directory_contents(result,
							   layout.active_catalog_root
								   / std::filesystem::path{std::string{
									   active_catalog_tmp_directory_path}},
							   request.protected_paths);
	result.operation_tmp_cleanup_attempted = true;
	auto protected_paths				   = request.protected_paths;
	const auto work =
		layout.operation_tmp_root / replacement_work_directory_name;
	protected_paths.push_back(work);
	if (directory_or_missing(layout.operation_tmp_root)
		&& !path_has_cleanup_protection(work, request.protected_paths))
		prune_empty_replacement_jobs(work);
	cleanup_directory_contents(result, layout.operation_tmp_root,
							   protected_paths);
	result.metadata_temp_cleanup_attempted = true;
	cleanup_metadata_temp_files(result, layout.active_catalog_root);
	cleanup_metadata_temp_files(
		result, layout.active_catalog_root
					/ std::filesystem::path{std::string{data_directory_path}});
	return result;
}

CatalogStorageResult cleanup_startup_temporary_files(
	const std::filesystem::path& app_private_root) {
	return cleanup_startup_temporary_files(
		CatalogStartupCleanupRequest{.app_private_root = app_private_root});
}
}	 // namespace shuba::persistence
