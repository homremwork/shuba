#pragma once

#include "Persistence/CatalogStorage.hpp"
#include "Persistence/JsonlCatalog.hpp"
#include "Platform/PlatformServices.hpp"

#include <array>
#include <cstdint>
#include <filesystem>
#include <string_view>
#include <vector>

namespace shuba::catalog::backup_detail {
// A catalog can be moved to another device. Its startup state, scratch
// files, earlier metadata copies and diagnostic reports cannot.
inline constexpr std::array<std::string_view, 4> runtime_areas{
	persistence::recovery_directory_path,
	persistence::active_catalog_tmp_directory_path,
	persistence::backup_directory_path, "diagnostic"};

enum class BackupArea : std::uint8_t { Export, Import, Review };

// Every operation must acquire a new private subdirectory. A previous job's
// files are never available for truncation, extraction or recursive cleanup.
class BackupWorkspace final {
public:
	BackupWorkspace()								   = default;
	BackupWorkspace(const BackupWorkspace&)			   = delete;
	BackupWorkspace& operator=(const BackupWorkspace&) = delete;
	~BackupWorkspace();

	[[nodiscard]] bool create(const platform::AppPrivatePaths& paths,
							  BackupArea area,
							  const core::OperationIdentifier& operation,
							  std::vector<core::Diagnostic>& diagnostics);
	[[nodiscard]] const std::filesystem::path& path() const noexcept {
		return folder;
	}
	void retain() noexcept { owned = false; }

private:
	std::filesystem::path folder;
	bool owned{};
};
}	 // namespace shuba::catalog::backup_detail
