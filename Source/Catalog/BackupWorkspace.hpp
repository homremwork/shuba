#pragma once

#include "Platform/PlatformServices.hpp"

#include <cstdint>
#include <filesystem>
#include <vector>

namespace shuba::catalog::backup_detail {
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
