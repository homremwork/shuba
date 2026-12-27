#pragma once

#include "Catalog/CatalogRepository.hpp"

#include <cstdint>
#include <filesystem>
#include <system_error>

namespace shuba::catalog {
enum class PhotoScanIssue : std::uint8_t {
	None,
	InvalidDirectory,
	ReadError,
	IgnoredEntry
};

struct PhotoMediaScan final {
	CatalogMediaSnapshot media;
	PhotoScanIssue issue{PhotoScanIssue::None};
};

// A restored archive can legitimately contain no media directories.
[[nodiscard]] PhotoMediaScan scan_photo_media_files(
	const std::filesystem::path& root);
[[nodiscard]] bool prepare_photo_directory(const std::filesystem::path& root);
[[nodiscard]] bool is_photo_file(const std::filesystem::path& root,
								 const std::filesystem::path& file);
// Missing data needs no cleanup. Leave unexpected paths untouched and report
// them so a successful metadata commit can still surface a cleanup warning.
[[nodiscard]] std::error_code remove_photo_file(
	const std::filesystem::path& root, const std::filesystem::path& file);
}	 // namespace shuba::catalog
