#pragma once

#include "Catalog/BackupArchive.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace shuba::catalog {
enum class LocalCatalogKind : std::uint8_t { BeforeReplacement, Interrupted };

// Opaque group name relative to a known app directory, never an arbitrary
// source path. A parked catalog has no reliable replacement timestamp.
struct LocalCatalogCopy final {
	LocalCatalogKind kind{LocalCatalogKind::BeforeReplacement};
	std::string group;
	std::optional<core::EpochMilliseconds> saved_at;
	friend bool operator==(const LocalCatalogCopy&,
						   const LocalCatalogCopy&) = default;
};

using LocalCatalogList =
	platform::PlatformValueResult<std::vector<LocalCatalogCopy>>;

[[nodiscard]] LocalCatalogList find_local_catalogs(
	const platform::AppPrivatePaths& paths, core::IdentifierSource& identifiers,
	core::OperationGate& gate, platform::ProgressSink& progress,
	platform::CancellationToken& cancellation);

[[nodiscard]] BackupImportStagingResult review_local_catalog(
	const platform::AppPrivatePaths& paths, const LocalCatalogCopy& copy,
	core::IdentifierSource& identifiers, const core::Clock& clock,
	core::OperationGate& gate, platform::ProgressSink& progress,
	platform::CancellationToken& cancellation);
}	 // namespace shuba::catalog
