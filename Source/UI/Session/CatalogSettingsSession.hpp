#pragma once

#include "Core/OperationGate.hpp"
#include "Core/Result.hpp"
#include "Persistence/MetadataSchema.hpp"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace shuba::ui {
struct CatalogSettingsFields final {
	std::string currency;
	std::string jpeg_quality;
	friend bool operator==(const CatalogSettingsFields&,
						   const CatalogSettingsFields&) = default;
};

enum class CatalogSettingsIssue : std::uint8_t {
	None,
	Currency,
	Quality,
	Busy,
	Changed,
	Unavailable,
	WriteFailed,
};

struct CatalogSettingsRequest final {
	std::filesystem::path root;
	core::StableIdentifier catalog_id;
	persistence::SettingsRecord expected;
	CatalogSettingsFields fields;
};

struct CatalogSettingsResult final {
	CatalogSettingsIssue issue{CatalogSettingsIssue::None};
	std::optional<persistence::SettingsRecord> saved;
	std::vector<core::Diagnostic> diagnostics;
};

[[nodiscard]] CatalogSettingsFields catalog_settings_fields(
	const persistence::SettingsRecord& settings);
[[nodiscard]] CatalogSettingsIssue validate_catalog_settings(
	const CatalogSettingsFields& fields);

// Verify the catalog and original settings under the metadata gate. Only a
// successful result may update the in-memory defaults used by later exports.
[[nodiscard]] CatalogSettingsResult save_catalog_settings(
	const CatalogSettingsRequest& request, core::OperationGate& gate,
	core::IdentifierSource& identifiers, const core::Clock& clock);
}	 // namespace shuba::ui
