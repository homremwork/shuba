#include "Catalog/PhotoMediaFiles.hpp"

#include "Persistence/CatalogStorage.hpp"
#include "Persistence/MetadataSchema.hpp"

#include <algorithm>

namespace shuba::catalog {
namespace {
namespace fs = std::filesystem;

enum class MissingDirectory { Keep, Create };

[[nodiscard]] std::error_code check_directory(const fs::path& root,
											  MissingDirectory missing) {
	std::error_code error;
	const auto directory = root / persistence::photo_media_directory_path;
	// Never create a directory through a link higher in the tree. Check
	// each level in order, even when the final directory looks normal.
	for (const auto& path : {root, directory.parent_path(), directory}) {
		auto type = fs::symlink_status(path, error).type();
		if (type == fs::file_type::not_found
			&& missing == MissingDirectory::Create && path != root) {
			fs::create_directory(path, error);
			if (error)
				return error;
			type = fs::symlink_status(path, error).type();
		}
		if (error)
			return error;
		if (type == fs::file_type::not_found)
			return std::make_error_code(std::errc::no_such_file_or_directory);
		if (type != fs::file_type::directory)
			return std::make_error_code(std::errc::not_a_directory);
	}
	return {};
}

[[nodiscard]] std::error_code check_file(const fs::path& root,
										 const fs::path& file) {
	if (file.parent_path() != root / persistence::photo_media_directory_path)
		return std::make_error_code(std::errc::invalid_argument);
	if (const auto error = check_directory(root, MissingDirectory::Keep))
		return error;
	std::error_code error;
	const auto type = fs::symlink_status(file, error).type();
	if (error)
		return error;
	if (type == fs::file_type::not_found)
		return std::make_error_code(std::errc::no_such_file_or_directory);
	if (type != fs::file_type::regular)
		return std::make_error_code(std::errc::invalid_argument);
	return {};
}
}	 // namespace

PhotoMediaScan scan_photo_media_files(const fs::path& root) {
	PhotoMediaScan result;
	auto error = check_directory(root, MissingDirectory::Keep);
	if (error == std::errc::no_such_file_or_directory)
		return result;
	if (error == std::errc::not_a_directory) {
		result.issue = PhotoScanIssue::InvalidDirectory;
		return result;
	}
	if (!error) {
		const auto directory = root / persistence::photo_media_directory_path;
		for (fs::directory_iterator it(directory, error), end;
			 !error && it != end; it.increment(error)) {
			const auto status = it->symlink_status(error);
			if (error)
				break;
			if (!fs::is_regular_file(status)) {
				result.issue = PhotoScanIssue::IgnoredEntry;
				continue;
			}
			result.media.readable_photo_media_files.push_back(
				it->path().lexically_relative(root).generic_string());
		}
	}
	// A genuine I/O failure leaves presence unknown. A link, however, is
	// never a usable photo, so missing-media projections must still be built.
	if (error) {
		result.media.complete_scan_available = false;
		result.issue						 = PhotoScanIssue::ReadError;
	}
	std::ranges::sort(result.media.readable_photo_media_files);
	return result;
}

bool prepare_photo_directory(const fs::path& root) {
	return !check_directory(root, MissingDirectory::Create);
}

bool is_photo_file(const fs::path& root, const fs::path& file) {
	return !check_file(root, file);
}

std::error_code remove_photo_file(const fs::path& root, const fs::path& file) {
	auto error = check_file(root, file);
	if (error == std::errc::no_such_file_or_directory)
		return {};
	if (!error)
		fs::remove(file, error);
	return error;
}

namespace {
[[nodiscard]] bool staging_path_allowed(
	const platform::AppPrivatePaths& paths, const fs::path& path,
	MissingDirectory missing = MissingDirectory::Keep) {
	const auto& root = paths.app_private_root;
	const auto& area = paths.staged_content_root;
	const bool located =
		!root.empty() && paths.operation_tmp_root.parent_path() == root
		&& paths.operation_tmp_root != paths.active_catalog_root
		&& area.parent_path() == paths.operation_tmp_root
		&& area != paths.export_tmp_root && path.parent_path() == area
		&& path.has_filename() && path.filename() != "."
		&& path.filename() != ".."
		&& persistence::is_real_directory(root, paths.operation_tmp_root);
	if (!located)
		return false;
	// Startup cleanup removes empty staging directories. Recreate only
	// the last component under the verified operation directory.
	std::error_code error;
	if (missing == MissingDirectory::Create
		&& fs::symlink_status(area, error).type() == fs::file_type::not_found)
		fs::create_directory(area, error);
	return !error && fs::is_directory(fs::symlink_status(area, error));
}
}	 // namespace

bool is_staged_photo(const platform::AppPrivatePaths& paths,
					 const fs::path& path) {
	if (!staging_path_allowed(paths, path))
		return false;
	std::error_code error;
	return fs::is_regular_file(fs::symlink_status(path, error)) && !error;
}

std::error_code remove_staged_photo(const platform::AppPrivatePaths& paths,
									const fs::path& path) {
	if (!staging_path_allowed(paths, path))
		return std::make_error_code(std::errc::invalid_argument);
	std::error_code error;
	const auto type = fs::symlink_status(path, error).type();
	if (type == fs::file_type::not_found)
		return {};
	if (error)
		return error;
	if (type != fs::file_type::regular)
		return std::make_error_code(std::errc::invalid_argument);
	fs::remove(path, error);
	return error;
}

platform::PlatformValueResult<platform::StagedContent> stage_photo_copy(
	const platform::AppPrivatePaths& paths,
	platform::ContentStagingService& service,
	const platform::ContentSourceDescriptor& source,
	const std::string& file_name,
	const platform::PlatformOperationContext& context,
	platform::ProgressSink& progress,
	platform::CancellationToken& cancellation) {
	if (cancellation.cancellation_requested())
		return platform::platform_value_user_cancelled<
			platform::StagedContent>();
	const auto invalid = [] {
		return platform::platform_value_failure<platform::StagedContent>(
			core::OperationResultCategory::TemporaryStorageFailure,
			{.severity = core::DiagnosticSeverity::WriteBlockingError,
			 .code	   = "invalid-photo-staging-file",
			 .message  = "A private copy of the selected photo could not be "
						 "verified."});
	};
	const auto expected = paths.staged_content_root / file_name;
	std::error_code error;
	if (file_name != platform::sanitize_platform_file_name(file_name, "photo")
		|| !staging_path_allowed(paths, expected, MissingDirectory::Create)
		|| fs::symlink_status(expected, error).type()
			   != fs::file_type::not_found)
		return invalid();
	auto staged =
		service.stage_content({.source			 = source,
							   .target_directory = paths.staged_content_root,
							   .target_file_name = file_name,
							   .allow_no_copy_optimization = false},
							  context, progress, cancellation);
	if (!staged.succeeded())
		return staged;
	if (staged.value->staged_path != expected
		|| !is_staged_photo(paths, expected))
		return invalid();
	const auto size = fs::file_size(expected, error);
	if (error || size == 0
		|| (staged.value->byte_count && *staged.value->byte_count != size)
		|| (source.byte_count && *source.byte_count > 0
			&& *source.byte_count != size))
		return invalid();
	staged.value->byte_count = size;
	return staged;
}
}	 // namespace shuba::catalog
