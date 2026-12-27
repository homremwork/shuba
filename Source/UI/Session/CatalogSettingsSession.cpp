#include "UI/Session/CatalogSettingsSession.hpp"

#include "Core/Utf8.hpp"
#include "Domain/Domain.hpp"
#include "Persistence/CatalogStorage.hpp"

#include <algorithm>
#include <charconv>
#include <string_view>
#include <system_error>
#include <utility>

namespace shuba::ui {
namespace {
using Issue = CatalogSettingsIssue;

[[nodiscard]] Issue read_fields(const CatalogSettingsFields& fields,
								persistence::SettingsRecord& settings) {
	auto currency = domain::trim_ascii_copy(fields.currency);
	if (currency.empty() || !core::is_valid_utf8(currency)
		|| std::ranges::any_of(currency, [](unsigned char ch) {
		return ch < 0x20U || ch == 0x7fU;
	}))
		return Issue::Currency;
	const auto quality = domain::trim_ascii_copy(fields.jpeg_quality);
	int percent{};
	const auto* end	  = quality.data() + quality.size();
	const auto parsed = std::from_chars(quality.data(), end, percent);
	if (parsed.ec != std::errc{} || parsed.ptr != end || percent < 1
		|| percent > 100)
		return Issue::Quality;
	settings.default_currency	 = std::move(currency);
	settings.jpeg_export.quality = percent;
	return Issue::None;
}
}	 // namespace

CatalogSettingsFields catalog_settings_fields(
	const persistence::SettingsRecord& settings) {
	return {.currency	  = settings.default_currency,
			.jpeg_quality = std::to_string(settings.jpeg_export.quality)};
}

CatalogSettingsIssue validate_catalog_settings(
	const CatalogSettingsFields& fields) {
	persistence::SettingsRecord settings;
	return read_fields(fields, settings);
}

CatalogSettingsResult save_catalog_settings(
	const CatalogSettingsRequest& request, core::OperationGate& gate,
	core::IdentifierSource& identifiers, const core::Clock& clock) {
	auto next = request.expected;
	if (const auto issue = read_fields(request.fields, next);
		issue != Issue::None)
		return {.issue = issue};

	const auto operation = identifiers.next_operation_identifier();
	const auto lease =
		gate.try_acquire(core::OperationKind::MetadataWrite, operation);
	if (!lease)
		return {.issue = Issue::Busy};

	const auto manifest_text = persistence::read_catalog_text(
		request.root, request.root / persistence::manifest_file_path);
	const auto settings_text = persistence::read_catalog_text(
		request.root, request.root / persistence::settings_file_path);
	if (!manifest_text || !settings_text)
		return {.issue = Issue::Unavailable};
	const auto manifest = persistence::parse_manifest_json(*manifest_text);
	auto current		= persistence::parse_settings_json(*settings_text);
	if (!manifest || !current)
		return {.issue = Issue::Unavailable};
	if (manifest.value->catalog_id != request.catalog_id
		|| *current.value != request.expected)
		return {.issue = Issue::Changed};
	if (*current.value == next)
		return {.saved = std::move(*current.value)};

	auto text = persistence::serialize_settings_json(next);
	if (!text)
		return {.issue = Issue::WriteFailed};
	auto result = persistence::commit_metadata_file(
		{.active_catalog_root  = request.root,
		 .relative_target_path = persistence::settings_file_path,
		 .serialized_content   = std::move(text.json),
		 .committed_at		   = clock.now(),
		 .operation_id		   = operation,
		 .validator			   = [&next](std::string_view contents)
			 -> std::optional<core::Diagnostic> {
		const auto parsed = persistence::parse_settings_json(contents);
		if (parsed && *parsed.value == next)
			return std::nullopt;
		return core::Diagnostic{
			.severity = core::DiagnosticSeverity::WriteBlockingError,
			.code	  = "settings_round_trip_failed",
			.message  = "Saved settings must match the reviewed values."};
	}});
	if (result.failed())
		return {.issue		 = Issue::WriteFailed,
				.diagnostics = std::move(result.diagnostics)};
	return {.saved		 = std::move(next),
			.diagnostics = std::move(result.diagnostics)};
}
}	 // namespace shuba::ui
