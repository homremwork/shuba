#pragma once

#include "Catalog/CatalogRepository.hpp"
#include "Platform/PlatformServices.hpp"

#include <cstdint>
#include <filesystem>
#include <string>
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

// A provider only supplies the requested private copy. Never adopt a
// provider-selected path as an import source or cleanup target.
[[nodiscard]] platform::PlatformValueResult<platform::StagedContent>
stage_photo_copy(const platform::AppPrivatePaths& paths,
				 platform::ContentStagingService& service,
				 const platform::ContentSourceDescriptor& source,
				 const std::string& file_name,
				 const platform::PlatformOperationContext& context,
				 platform::ProgressSink& progress,
				 platform::CancellationToken& cancellation);
[[nodiscard]] bool is_staged_photo(const platform::AppPrivatePaths& paths,
								   const std::filesystem::path& path);
[[nodiscard]] std::error_code remove_staged_photo(
	const platform::AppPrivatePaths& paths, const std::filesystem::path& path);
}	 // namespace shuba::catalog
