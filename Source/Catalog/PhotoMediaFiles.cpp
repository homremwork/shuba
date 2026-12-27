#include "Catalog/PhotoMediaFiles.hpp"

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
}	 // namespace shuba::catalog
