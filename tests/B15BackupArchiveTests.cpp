#include "Catalog/BackupArchive.hpp"
#include "Platform/JuceZipArchive.hpp"
#include "Platform/LinuxFakes.hpp"

#include <juce_core/juce_core.h>
#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace {
class TemporaryDirectory final {
public:
	explicit TemporaryDirectory(std::string leaf_prefix)
		: path_value(std::filesystem::temp_directory_path()
					 / (std::move(leaf_prefix) + "-"
						+ std::to_string(std::chrono::steady_clock::now()
											 .time_since_epoch()
											 .count()))) {
		std::error_code ignored;
		std::filesystem::remove_all(path_value, ignored);
		std::filesystem::create_directories(path_value);
	}

	TemporaryDirectory(const TemporaryDirectory&)				 = delete;
	TemporaryDirectory& operator=(const TemporaryDirectory&)	 = delete;
	TemporaryDirectory(TemporaryDirectory&&) noexcept			 = delete;
	TemporaryDirectory& operator=(TemporaryDirectory&&) noexcept = delete;

	~TemporaryDirectory() {
		std::error_code ignored;
		std::filesystem::remove_all(path_value, ignored);
	}

	[[nodiscard]] const std::filesystem::path& path() const noexcept {
		return path_value;
	}

private:
	std::filesystem::path path_value;
};

[[nodiscard]] shuba::core::StableIdentifier make_id(std::string text) {
	std::optional<shuba::core::StableIdentifier> identifier =
		shuba::core::StableIdentifier::try_create_file_safe(std::move(text));
	REQUIRE(identifier.has_value());
	return *identifier;
}

[[nodiscard]] shuba::core::OperationIdentifier make_operation_id(
	std::string text) {
	std::optional<shuba::core::OperationIdentifier> identifier =
		shuba::core::OperationIdentifier::try_create_file_safe(std::move(text));
	REQUIRE(identifier.has_value());
	return *identifier;
}

[[nodiscard]] shuba::domain::RecordTimestamps make_timestamps(
	std::int64_t created_at, std::int64_t updated_at) {
	return shuba::domain::RecordTimestamps{
		.created_at = shuba::core::EpochMilliseconds{created_at},
		.updated_at = shuba::core::EpochMilliseconds{updated_at}};
}

[[nodiscard]] shuba::persistence::ItemEnvelope make_item(std::string id) {
	return shuba::persistence::ItemEnvelope{
		.record =
			shuba::domain::ItemRecord{.id			= make_id(std::move(id)),
									  .display_name = "Backup item",
									  .category		= "other",
									  .timestamps	= make_timestamps(1, 2)}};
}

[[nodiscard]] shuba::persistence::PhotoEnvelope make_photo(
	std::string id, const shuba::core::StableIdentifier& owner_id) {
	return shuba::persistence::PhotoEnvelope{
		.record = shuba::domain::PhotoRecord{
			.id				  = make_id(std::move(id)),
			.owner_type		  = shuba::domain::PhotoOwnerType::Item,
			.owner_id		  = owner_id,
			.media_format	  = shuba::domain::PhotoMediaFormat::JpegXl,
			.sort_order		  = 1000,
			.is_main		  = true,
			.width			  = 2,
			.height			  = 2,
			.encoded_bytes	  = std::uint64_t{12},
			.source_mime_type = "image/jpeg",
			.timestamps		  = make_timestamps(10, 11)}};
}

void write_text(const std::filesystem::path& path, std::string_view text) {
	std::filesystem::create_directories(path.parent_path());
	std::ofstream output{path, std::ios::binary | std::ios::trunc};
	REQUIRE(output.good());
	output << text;
}

[[nodiscard]] std::string read_text(const std::filesystem::path& path) {
	std::ifstream input{path, std::ios::binary};
	REQUIRE(input.good());
	return std::string{std::istreambuf_iterator<char>{input},
					   std::istreambuf_iterator<char>{}};
}

[[nodiscard]] bool contains(const std::vector<std::string>& values,
							std::string_view expected) {
	return std::ranges::find(values, std::string{expected}) != values.end();
}

[[nodiscard]] shuba::platform::PlatformOperationContext zip_context(
	std::string operation_id) {
	return shuba::platform::PlatformOperationContext{
		.operation_id	= make_operation_id(std::move(operation_id)),
		.operation_type = shuba::platform::ProgressOperationType::BackupImport};
}

void write_catalog_files(const std::filesystem::path& catalog_root,
						 const shuba::persistence::ItemEnvelope& item,
						 const shuba::persistence::PhotoEnvelope& photo,
						 bool write_photo_media,
						 std::string_view raw_item_suffix = {}) {
	const shuba::persistence::EmptyCatalogFixture fixture =
		shuba::persistence::make_empty_catalog_fixture(
			make_id("catalog-b15"), shuba::core::EpochMilliseconds{1000});
	const shuba::persistence::SchemaWriteResult manifest =
		shuba::persistence::serialize_manifest_json(fixture.manifest);
	const shuba::persistence::SchemaWriteResult settings =
		shuba::persistence::serialize_settings_json(fixture.settings);
	const shuba::persistence::SchemaWriteResult item_json =
		shuba::persistence::serialize_item_record_json(item);
	const shuba::persistence::SchemaWriteResult photo_json =
		shuba::persistence::serialize_photo_record_json(photo);
	REQUIRE(manifest.succeeded());
	REQUIRE(settings.succeeded());
	REQUIRE(item_json.succeeded());
	REQUIRE(photo_json.succeeded());

	write_text(catalog_root / "manifest.json", manifest.json);
	write_text(catalog_root / "settings.json", settings.json);
	write_text(catalog_root / "data/items.jsonl",
			   item_json.json + "\n" + std::string{raw_item_suffix});
	write_text(catalog_root / "data/storages.jsonl", "");
	write_text(catalog_root / "data/photos.jsonl", photo_json.json + "\n");
	if (write_photo_media)
		write_text(catalog_root / "media/photos/photo-001.jxl", "photo-bytes");
}

[[nodiscard]] shuba::catalog::CatalogRepositoryState state_for_backup(
	const shuba::persistence::ItemEnvelope& item,
	const shuba::persistence::PhotoEnvelope& photo,
	std::vector<std::string> readable_media) {
	return shuba::catalog::build_catalog_repository(
		shuba::catalog::CatalogRepositoryInput{
			.items	= {item},
			.photos = {photo},
			.media	= shuba::catalog::CatalogMediaSnapshot{
				.complete_scan_available	= true,
				.readable_photo_media_files = std::move(readable_media)}});
}

struct BackupHarness final {
	TemporaryDirectory temporary{"shuba-b15-backup"};
	shuba::platform::LinuxFakePathProvider path_provider{temporary.path()};
	shuba::platform::AppPrivatePaths paths{
		*path_provider.resolve_app_private_paths().value};
	shuba::platform::JuceZipArchiveService zip;
	shuba::platform::LinuxFakeDocumentExportService document_export;
	shuba::platform::LinuxFakeContentStagingService staging;
	shuba::core::ManualClock clock{shuba::core::EpochMilliseconds{2000}};
	shuba::core::OperationGate gate;
	shuba::platform::ScriptedIdentifierSource identifiers;
	shuba::platform::ProgressCollector progress;
	shuba::platform::ManualCancellationToken cancellation;

	[[nodiscard]] shuba::catalog::BackupArchiveUseCase use_case() {
		return shuba::catalog::BackupArchiveUseCase{
			identifiers, clock, gate, zip, document_export, staging};
	}
};

void write_malicious_zip(const std::filesystem::path& archive_path) {
	std::filesystem::create_directories(archive_path.parent_path());
	juce::ZipFile::Builder builder;
	const std::string payload = "escape";
	builder.addEntry(std::make_unique<juce::MemoryInputStream>(
						 payload.data(), payload.size(), true),
					 0, "../evil.txt", juce::Time{});
	juce::FileOutputStream output{
		juce::File{juce::String{archive_path.string()}}};
	REQUIRE(output.openedOk());
	REQUIRE(builder.writeToStream(output, nullptr));
	output.flush();
}
}	 // namespace

TEST_CASE(
	"B15 normal backup preserves raw degraded metadata and excludes "
	"diagnostics",
	"[b15][backup][normal]") {
	BackupHarness harness;
	harness.identifiers.script_operation_identifier("operation-b15-normal");
	const shuba::persistence::ItemEnvelope item = make_item("item-001");
	const shuba::persistence::PhotoEnvelope photo =
		make_photo("photo-001", item.record.id);
	write_catalog_files(harness.paths.active_catalog_root, item, photo, true,
						"{not-json-but-raw}\n");
	write_text(
		harness.paths.active_catalog_root / "media/photos/orphan-media.jxl",
		"orphan-bytes");
	write_text(
		harness.paths.active_catalog_root / "recovery/last-load-report.json",
		"recovery-report");
	write_text(harness.paths.active_catalog_root
				   / "backup/previous-data-copies/old/items.jsonl",
			   "old-copy");

	const shuba::catalog::CatalogRepositoryState state = state_for_backup(
		item, photo,
		{"media/photos/photo-001.jxl", "media/photos/orphan-media.jxl"});
	const std::filesystem::path destination =
		harness.temporary.path() / "normal-backup.zip";
	shuba::catalog::BackupArchiveUseCase use_case = harness.use_case();
	shuba::catalog::BackupExportResult result = use_case.export_normal_backup(
		shuba::catalog::BackupExportRequest{
			.current_state = state,
			.current_load_status =
				shuba::persistence::CatalogLoadStatus::Degraded,
			.paths = harness.paths,
			.destination =
				shuba::platform::make_local_file_destination(destination),
			.keep_temp_zip = true},
		harness.progress, harness.cancellation);

	REQUIRE(result.succeeded());
	REQUIRE(result.temp_zip_built);
	REQUIRE(result.temp_zip_validated);
	REQUIRE(result.destination_copied);
	REQUIRE(result.degraded_warning_required);
	REQUIRE(result.diagnostic_companion_recommended);
	REQUIRE(result.archive_byte_count > 0U);
	REQUIRE(result.largest_entry_byte_count > 0U);
	REQUIRE_FALSE(result.classic_zip64_risk_observed);
	REQUIRE(contains(result.included_entries, "manifest.json"));
	REQUIRE(contains(result.included_entries, "settings.json"));
	REQUIRE(contains(result.included_entries, "data/items.jsonl"));
	REQUIRE(contains(result.included_entries, "data/storages.jsonl"));
	REQUIRE(contains(result.included_entries, "data/photos.jsonl"));
	REQUIRE(contains(result.included_entries, "media/photos/photo-001.jxl"));
	REQUIRE_FALSE(
		contains(result.included_entries, "media/photos/orphan-media.jxl"));
	REQUIRE_FALSE(
		contains(result.included_entries, "recovery/last-load-report.json"));

	const std::filesystem::path extracted =
		harness.temporary.path() / "extracted";
	shuba::platform::PlatformValueResult<shuba::platform::ZipArchiveInspection>
		extracted_zip = harness.zip.extract_zip_archive(
			shuba::platform::ZipArchiveExtractRequest{
				.archive_path = destination, .target_directory = extracted},
			zip_context("operation-b15-normal-read"), harness.progress,
			harness.cancellation);
	REQUIRE(extracted_zip.succeeded());
	REQUIRE(read_text(extracted / "data/items.jsonl").find("{not-json-but-raw}")
			!= std::string::npos);
	REQUIRE_FALSE(
		std::filesystem::exists(extracted / "media/photos/orphan-media.jxl"));
	REQUIRE_FALSE(
		std::filesystem::exists(extracted / "recovery/last-load-report.json"));
	REQUIRE_FALSE(std::filesystem::exists(
		extracted / "backup/previous-data-copies/old/items.jsonl"));
}

TEST_CASE(
	"B15 diagnostic archive includes orphan media recovery files and report",
	"[b15][backup][diagnostic]") {
	BackupHarness harness;
	harness.identifiers.script_operation_identifier("operation-b15-diagnostic");
	const shuba::persistence::ItemEnvelope item = make_item("item-001");
	const shuba::persistence::PhotoEnvelope photo =
		make_photo("photo-001", item.record.id);
	write_catalog_files(harness.paths.active_catalog_root, item, photo, true);
	write_text(
		harness.paths.active_catalog_root / "media/photos/orphan-media.jxl",
		"orphan-bytes");
	write_text(
		harness.paths.active_catalog_root / "recovery/last-load-report.json",
		"recovery-report");
	write_text(harness.paths.active_catalog_root
				   / "recovery/quarantine/items.invalid.jsonl",
			   "bad-row");
	write_text(harness.paths.active_catalog_root
				   / "backup/previous-data-copies/old/items.jsonl",
			   "old-copy");

	const shuba::catalog::CatalogRepositoryState state = state_for_backup(
		item, photo,
		{"media/photos/photo-001.jxl", "media/photos/orphan-media.jxl"});
	const std::filesystem::path destination =
		harness.temporary.path() / "diagnostic.zip";
	shuba::catalog::BackupArchiveUseCase use_case = harness.use_case();
	shuba::catalog::BackupExportResult result =
		use_case.export_diagnostic_archive(
			shuba::catalog::BackupExportRequest{
				.current_state = state,
				.current_load_status =
					shuba::persistence::CatalogLoadStatus::Fatal,
				.paths = harness.paths,
				.destination =
					shuba::platform::make_local_file_destination(destination),
				.keep_temp_zip = true},
			harness.progress, harness.cancellation);

	REQUIRE(result.succeeded());
	REQUIRE(contains(result.included_entries, "media/photos/photo-001.jxl"));
	REQUIRE(contains(result.included_entries, "media/photos/orphan-media.jxl"));
	REQUIRE(
		contains(result.included_entries, "recovery/last-load-report.json"));
	REQUIRE(contains(result.included_entries,
					 "recovery/quarantine/items.invalid.jsonl"));
	REQUIRE(
		contains(result.included_entries, "diagnostic/archive-report.json"));
	REQUIRE_FALSE(contains(result.included_entries,
						   "backup/previous-data-copies/old/items.jsonl"));

	const std::filesystem::path extracted =
		harness.temporary.path() / "diagnostic-extracted";
	shuba::platform::PlatformValueResult<shuba::platform::ZipArchiveInspection>
		extracted_zip = harness.zip.extract_zip_archive(
			shuba::platform::ZipArchiveExtractRequest{
				.archive_path = destination, .target_directory = extracted},
			zip_context("operation-b15-diagnostic-read"), harness.progress,
			harness.cancellation);
	REQUIRE(extracted_zip.succeeded());
	REQUIRE(read_text(extracted / "media/photos/orphan-media.jxl")
			== "orphan-bytes");
	const std::string report =
		read_text(extracted / "diagnostic/archive-report.json");
	REQUIRE(report.find("diagnostic") != std::string::npos);
	REQUIRE(report.find("orphan-media.jxl") != std::string::npos);
}

TEST_CASE("B15 import staging rejects unsafe ZIP paths before extraction",
		  "[b15][backup][unsafe]") {
	BackupHarness harness;
	harness.identifiers.script_operation_identifier("operation-b15-unsafe");
	const std::filesystem::path malicious_zip =
		harness.temporary.path() / "malicious.zip";
	write_malicious_zip(malicious_zip);

	shuba::catalog::BackupArchiveUseCase use_case = harness.use_case();
	shuba::catalog::BackupImportStagingResult result =
		use_case.stage_and_validate_import(
			shuba::catalog::BackupImportStagingRequest{
				.source =
					shuba::platform::make_local_file_source(malicious_zip),
				.paths					= harness.paths,
				.keep_extracted_catalog = true},
			harness.progress, harness.cancellation);

	REQUIRE(result.failed());
	REQUIRE(result.category
			== shuba::core::OperationResultCategory::ValidationFailure);
	REQUIRE(result.staged_zip_copied);
	REQUIRE_FALSE(result.zip_extracted);
	REQUIRE_FALSE(std::filesystem::exists(harness.paths.operation_tmp_root
										  / "import-staging" / "evil.txt"));
	REQUIRE_FALSE(
		std::filesystem::exists(harness.paths.operation_tmp_root / "evil.txt"));
}

TEST_CASE(
	"B15 staged catalog validation classifies normal degraded and fatal "
	"imports",
	"[b15][backup][validation]") {
	TemporaryDirectory temporary{"shuba-b15-validation"};
	const shuba::persistence::ItemEnvelope item = make_item("item-001");
	const shuba::persistence::PhotoEnvelope photo =
		make_photo("photo-001", item.record.id);

	const std::filesystem::path normal_root = temporary.path() / "normal";
	write_catalog_files(normal_root, item, photo, true);
	shuba::catalog::StagedCatalogValidationResult normal =
		shuba::catalog::validate_staged_catalog(
			normal_root, shuba::core::EpochMilliseconds{3000});
	REQUIRE(normal.load_status
			== shuba::persistence::CatalogLoadStatus::Normal);
	REQUIRE(normal.import_allowed());
	REQUIRE_FALSE(normal.explicit_warning_required());
	REQUIRE(normal.items_accepted == 1U);
	REQUIRE(normal.photos_accepted == 1U);

	const std::filesystem::path degraded_root = temporary.path() / "degraded";
	write_catalog_files(degraded_root, item, photo, false);
	shuba::catalog::StagedCatalogValidationResult degraded =
		shuba::catalog::validate_staged_catalog(
			degraded_root, shuba::core::EpochMilliseconds{3000});
	REQUIRE(degraded.load_status
			== shuba::persistence::CatalogLoadStatus::Degraded);
	REQUIRE(degraded.import_allowed());
	REQUIRE(degraded.explicit_warning_required());
	REQUIRE(degraded.photos_accepted == 1U);

	const std::filesystem::path fatal_root = temporary.path() / "fatal";
	write_catalog_files(fatal_root, item, photo, true);
	std::string manifest = read_text(fatal_root / "manifest.json");
	const std::size_t version_position = manifest.find(R"("schemaVersion":1)");
	REQUIRE(version_position != std::string::npos);
	manifest.replace(version_position,
					 std::string_view{R"("schemaVersion":1)"}.size(),
					 R"("schemaVersion":99)");
	write_text(fatal_root / "manifest.json", manifest);
	shuba::catalog::StagedCatalogValidationResult fatal =
		shuba::catalog::validate_staged_catalog(
			fatal_root, shuba::core::EpochMilliseconds{3000});
	REQUIRE(fatal.load_status == shuba::persistence::CatalogLoadStatus::Fatal);
	REQUIRE_FALSE(fatal.import_allowed());
}

TEST_CASE(
	"B15 staged catalog validation degrades missing settings and entity files",
	"[b15][backup][validation]") {
	TemporaryDirectory temporary{"shuba-b15-validation-missing-files"};
	const shuba::persistence::ItemEnvelope item = make_item("item-001");
	const shuba::persistence::PhotoEnvelope photo =
		make_photo("photo-001", item.record.id);
	const std::filesystem::path staged_root =
		temporary.path() / "missing-files";
	write_catalog_files(staged_root, item, photo, true);

	std::filesystem::remove(staged_root / "settings.json");
	std::filesystem::remove(staged_root / "data/storages.jsonl");
	std::filesystem::remove(staged_root / "data/photos.jsonl");

	shuba::catalog::StagedCatalogValidationResult validation =
		shuba::catalog::validate_staged_catalog(
			staged_root, shuba::core::EpochMilliseconds{3000});

	REQUIRE(validation.load_status
			== shuba::persistence::CatalogLoadStatus::Degraded);
	REQUIRE(validation.import_allowed());
	REQUIRE(validation.explicit_warning_required());
	REQUIRE(validation.items_accepted == 1U);
	REQUIRE(validation.storages_accepted == 0U);
	REQUIRE(validation.photos_accepted == 0U);
	REQUIRE(validation.derived_recovery_summary.orphan_media_count == 1U);
}

namespace {
[[nodiscard]] shuba::catalog::BackupExportRequest backup_request(
	BackupHarness& harness, const std::filesystem::path& destination) {
	using namespace shuba;
	const auto item	 = make_item("item-001");
	const auto photo = make_photo("photo-001", item.record.id);
	write_catalog_files(harness.paths.active_catalog_root, item, photo, true);
	return {.current_state =
				state_for_backup(item, photo, {"media/photos/photo-001.jxl"}),
			.current_load_status = persistence::CatalogLoadStatus::Normal,
			.paths				 = harness.paths,
			.destination = platform::make_local_file_destination(destination)};
}
}	 // namespace

TEST_CASE(
	"Import reserves a fresh review directory and never adopts another "
	"operation's staging files",
	"[b15][backup][staging]") {
	using namespace shuba;
	BackupHarness harness;
	const auto backup  = harness.temporary.path() / "catalog.zip";
	const auto request = backup_request(harness, backup);
	harness.identifiers.script_operation_identifier("export");
	auto use_case = harness.use_case();
	REQUIRE(use_case
				.export_normal_backup(request, harness.progress,
									  harness.cancellation)
				.succeeded());
	const auto& work  = harness.paths.operation_tmp_root;
	const auto review = work / "import-staging";
	std::filesystem::path existing;
	SECTION("an earlier review remains available") {
		existing = review / "occupied/data/items.jsonl";
	}
	SECTION("a symlink cannot redirect a staging write") {
		const auto external = harness.temporary.path() / "elsewhere";
		std::filesystem::create_directories(external);
		std::filesystem::create_directory_symlink(external, review);
		existing = external / "occupied/data/items.jsonl";
	}
	SECTION("a ZIP copy area cannot be reused") {
		existing = work / "imports/occupied/backup.zip";
	}
	write_text(existing, "earlier data");
	harness.identifiers.script_operation_identifier("occupied");
	const auto staged = use_case.stage_and_validate_import(
		{.source = platform::make_local_file_source(backup),
		 .paths	 = harness.paths},
		harness.progress, harness.cancellation);
	CHECK(staged.failed());
	CHECK_FALSE(staged.zip_extracted);
	CHECK_FALSE(staged.staging_catalog_root.has_value());
	REQUIRE(std::filesystem::exists(existing));
	CHECK(read_text(existing) == "earlier data");
	CHECK(std::filesystem::is_regular_file(backup));
	CHECK_FALSE(harness.gate.is_busy());
}

TEST_CASE(
	"An untrusted staging result cannot nominate the original ZIP for cleanup",
	"[b15][backup][staging]") {
	using namespace shuba;
	struct UnexpectedPath final : platform::ContentStagingService {
		std::filesystem::path source;
		platform::PlatformValueResult<platform::StagedContent> stage_content(
			const platform::ContentStagingRequest&,
			const platform::PlatformOperationContext&, platform::ProgressSink&,
			platform::CancellationToken&) override {
			return platform::platform_value_success(
				platform::StagedContent{.staged_path = source});
		}
	} staging;
	BackupHarness harness;
	staging.source = harness.temporary.path() / "still-needed.zip";
	write_text(staging.source, "original bytes");
	catalog::BackupArchiveUseCase use_case{
		harness.identifiers, harness.clock,			  harness.gate,
		harness.zip,		 harness.document_export, staging};
	const auto staged = use_case.stage_and_validate_import(
		{.source = platform::make_local_file_source(staging.source),
		 .paths	 = harness.paths},
		harness.progress, harness.cancellation);
	CHECK(staged.failed());
	CHECK_FALSE(staged.staged_zip_copied);
	REQUIRE(std::filesystem::is_regular_file(staging.source));
	CHECK(read_text(staging.source) == "original bytes");
}

TEST_CASE(
	"An invalid backup releases extracted files even if valid imports would be "
	"kept for review",
	"[b15][backup][cleanup]") {
	using namespace shuba;
	BackupHarness harness;
	auto use_case	   = harness.use_case();
	const auto archive = harness.temporary.path() / "invalid.zip";
	harness.identifiers.script_operation_identifier("invalid");
	SECTION("unsafe entries") {
		write_malicious_zip(archive);
	}
	SECTION("valid container without a catalog") {
		juce::ZipFile::Builder builder;
		const std::string payload = "not a catalog";
		builder.addEntry(std::make_unique<juce::MemoryInputStream>(
							 payload.data(), payload.size(), true),
						 0, "unrelated.txt", juce::Time{});
		juce::FileOutputStream stream{
			juce::File{juce::String{archive.string()}}};
		REQUIRE(stream.openedOk());
		REQUIRE(builder.writeToStream(stream, nullptr));
		stream.flush();
	}
	const auto staged = use_case.stage_and_validate_import(
		{.source = platform::make_local_file_source(archive),
		 .paths	 = harness.paths},
		harness.progress, harness.cancellation);
	CHECK(staged.failed());
	CHECK(staged.staged_zip_cleanup_attempted);
	CHECK(staged.extracted_catalog_cleanup_attempted);
	CHECK_FALSE(std::filesystem::exists(harness.paths.operation_tmp_root
										/ "import-staging/invalid"));
	CHECK_FALSE(std::filesystem::exists(harness.paths.operation_tmp_root
										/ "imports/invalid"));
	CHECK(std::filesystem::exists(archive));
}

TEST_CASE(
	"Export workspaces isolate temporary ZIPs and remove private diagnostic "
	"reports",
	"[b15][backup][cleanup]") {
	BackupHarness harness;
	const auto destination = harness.temporary.path() / "result.zip";
	auto request		   = backup_request(harness, destination);
	const auto& paths	   = harness.paths;
	harness.identifiers.script_operation_identifier("test-job");
	auto use_case = harness.use_case();
	SECTION("a normal export avoids existing validation trees and files") {
		const auto validation =
			paths.operation_tmp_root / "zip-validation/test-job/keep.txt";
		const auto previous_zip = paths.export_tmp_root / "backup-test-job.zip";
		write_text(validation, "existing validation");
		write_text(previous_zip, "other export");
		auto result = use_case.export_normal_backup(request, harness.progress,
													harness.cancellation);
		REQUIRE(result.succeeded());
		CHECK(result.temp_cleanup_attempted);
		REQUIRE(std::filesystem::exists(previous_zip));
		CHECK(read_text(previous_zip) == "other export");
		CHECK(read_text(validation) == "existing validation");
	}
	SECTION("a diagnostic archive leaves no loose report") {
		auto result = use_case.export_diagnostic_archive(
			request, harness.progress, harness.cancellation);
		REQUIRE(result.succeeded());
		CHECK(result.temp_cleanup_attempted);
		CHECK(std::filesystem::is_empty(paths.export_tmp_root));
	}
}

TEST_CASE(
	"Catalog backup skips links in diagnostics and refuses a required linked "
	"file",
	"[b15][backup][links]") {
	BackupHarness harness;
	const auto destination = harness.temporary.path() / "result.zip";
	auto request		   = backup_request(harness, destination);
	const auto& root	   = harness.paths.active_catalog_root;
	const auto external	   = harness.temporary.path() / "external.json";
	write_text(external, read_text(root / "manifest.json"));
	std::filesystem::rename(root / "manifest.json", root / "manifest.original");
	std::filesystem::create_symlink(external, root / "manifest.json");
	std::filesystem::create_directories(root / "recovery");
	std::filesystem::create_symlink(external, root / "recovery/linked.json");
	auto use_case = harness.use_case();
	auto normal	  = use_case.export_normal_backup(request, harness.progress,
												  harness.cancellation);
	CHECK(normal.failed());
	CHECK_FALSE(std::filesystem::exists(destination));
	auto report = use_case.export_diagnostic_archive(request, harness.progress,
													 harness.cancellation);
	REQUIRE(report.succeeded());
	CHECK_FALSE(contains(report.included_entries, "manifest.json"));
	CHECK_FALSE(contains(report.included_entries, "recovery/linked.json"));
	CHECK(contains(report.included_entries, "data/items.jsonl"));
	CHECK_FALSE(
		shuba::catalog::validate_staged_catalog(root, harness.clock.now())
			.import_allowed());
}

TEST_CASE("Cancelling a backup review removes only its private catalog",
		  "[b15][backup][review]") {
	using namespace shuba;
	namespace fs = std::filesystem;
	BackupHarness harness;
	const auto& paths  = harness.paths;
	const auto parent  = paths.operation_tmp_root / "import-staging";
	const auto stage   = parent / "selected";
	const auto backup  = harness.temporary.path() / "original.zip";
	const auto sibling = parent / "other";
	const auto active  = paths.active_catalog_root;
	const auto parked  = paths.operation_tmp_root
						/ "catalog-replacement/job/active-before-replacement";
	for (const auto& root : {sibling, active, parked})
		write_text(root / "keep", "mine");
	write_text(backup, "source");
	auto discard = [&](const auto& directory) {
		return catalog::discard_import_staging(paths, directory, harness.gate);
	};
	SECTION("an opened review including a link to a different directory") {
		write_text(stage / "data/items.jsonl", "review");
		fs::create_directory_symlink(sibling, stage / "link");
		REQUIRE(discard(stage).succeeded());
		CHECK_FALSE(fs::exists(stage));
		CHECK(discard(stage).succeeded());
	}
	SECTION("do not clean up behind a running replacement") {
		write_text(stage / "keep", "staged");
		auto lease =
			harness.gate.try_acquire(core::OperationKind::CatalogReplacement,
									 make_operation_id("running"));
		REQUIRE(lease);
		REQUIRE(discard(stage).failed());
		CHECK(read_text(stage / "keep") == "staged");
	}
	SECTION("reject other roots and aliases before recursive deletion") {
		fs::create_directory_symlink(active, stage);
		for (const auto& path :
			 {active, sibling / "keep", paths.operation_tmp_root, parked,
			  backup, stage, parent, parent / "../catalog-replacement",
			  parent / "."})
			CHECK(discard(path).failed());
		CHECK(fs::is_symlink(stage));
	}
	SECTION("a symlink cannot redirect the parent") {
		fs::rename(parent, paths.operation_tmp_root / "different");
		fs::create_directory_symlink(paths.operation_tmp_root / "different",
									 parent);
		CHECK(discard(sibling).failed());
	}
	CHECK_FALSE(harness.gate.is_busy());
	for (const auto& root : {sibling, active, parked})
		CHECK(read_text(root / "keep") == "mine");
	CHECK(read_text(backup) == "source");
}

TEST_CASE("The backup review distinguishes skipped lines from readable records",
		  "[b15][backup][review]") {
	BackupHarness harness;
	const auto item	 = make_item("item-1");
	const auto photo = make_photo("photo-1", item.record.id);
	write_catalog_files(harness.paths.active_catalog_root, item, photo, true,
						"{unfinished\n{also-broken\n");
	const auto validated = shuba::catalog::validate_staged_catalog(
		harness.paths.active_catalog_root, harness.clock.now());
	REQUIRE(validated.explicit_warning_required());
	CHECK(validated.items_accepted == 1);
	CHECK(validated.items_skipped == 2);
	CHECK(validated.storages_skipped == 0);
	CHECK(validated.photos_skipped == 0);
}

TEST_CASE(
	"A diagnostic archive can recover catalog data without reviving startup "
	"state",
	"[b15][backup][diagnostic][review]") {
	using namespace shuba;
	BackupHarness harness;
	const auto archive = harness.temporary.path() / "reports.zip";
	const auto request = backup_request(harness, archive);
	auto service	   = harness.use_case();
	const auto& active = harness.paths.active_catalog_root;
	const auto marker  = "recovery/startup/active-startup-attempt.json";
	write_text(active / marker, "stale startup marker");
	write_text(active / "recovery/quarantine/items.invalid.jsonl",
			   "old report");
	harness.identifiers.script_operation_identifier("reports");
	REQUIRE(service
				.export_diagnostic_archive(request, harness.progress,
										   harness.cancellation)
				.succeeded());
	const auto input = read_text(archive);
	harness.identifiers.script_operation_identifier("checking");
	auto staged = service.stage_and_validate_import(
		{.source = platform::make_local_file_source(archive),
		 .paths	 = harness.paths},
		harness.progress, harness.cancellation);
	REQUIRE(staged.succeeded());
	REQUIRE(staged.staging_catalog_root);
	const auto& root = *staged.staging_catalog_root;
	CHECK(staged.validation.explicit_warning_required());
	CHECK_FALSE(std::filesystem::exists(root / "diagnostic"));
	CHECK_FALSE(std::filesystem::exists(root / "recovery"));
	CHECK(read_text(root / "data/items.jsonl")
		  == read_text(active / "data/items.jsonl"));
	CHECK(read_text(root / "media/photos/photo-001.jxl") == "photo-bytes");
	CHECK(read_text(archive) == input);
	CHECK(read_text(active / marker) == "stale startup marker");
}

TEST_CASE("Only reserved top-level paths are removed from an import review",
		  "[b15][backup][review]") {
	using namespace shuba;
	BackupHarness harness;
	const auto archive = harness.temporary.path() / "mixed.zip";
	(void)backup_request(harness, archive);
	const auto& active = harness.paths.active_catalog_root;
	platform::ZipArchiveBuildRequest build{.output_path = archive};
	for (const auto* path :
		 {"manifest.json", "settings.json", "data/items.jsonl",
		  "data/photos.jsonl", "data/storages.jsonl",
		  "media/photos/photo-001.jxl"})
		build.entries.push_back({active / path, path});
	std::vector<std::string> paths{"extras/backup/proof.txt", "data/extra.txt",
								   "media/photos/unused.jxl"};
	std::vector<std::string> excluded;
	SECTION("an archive with no runtime folders") {}
	SECTION("previous work files are not current data") {
		excluded = {"tmp/loose",
					"backup/previous-data-copies/group/data/items.jsonl",
					"recovery/startup/marker", "diagnostic/report.json"};
	}
	SECTION("a file occupying a reserved directory name") {
		excluded = {"recovery", "tmp", "backup", "diagnostic"};
	}
	for (const auto& group : {paths, excluded})
		for (const auto& path : group)
			build.entries.push_back({active / "manifest.json", path});
	REQUIRE(harness.zip
				.build_zip_archive(build, zip_context("compose"),
								   harness.progress, harness.cancellation)
				.succeeded());
	harness.identifiers.script_operation_identifier("check");
	auto staged = harness.use_case().stage_and_validate_import(
		{.source = platform::make_local_file_source(archive),
		 .paths	 = harness.paths},
		harness.progress, harness.cancellation);
	REQUIRE(staged.succeeded());
	REQUIRE(staged.staging_catalog_root);
	if (!excluded.empty())
		CHECK(staged.validation.explicit_warning_required());
	for (const auto& path : paths)
		CHECK(std::filesystem::is_regular_file(*staged.staging_catalog_root
											   / path));
	for (const auto* path : {"recovery", "tmp", "backup", "diagnostic"})
		CHECK_FALSE(
			std::filesystem::exists(*staged.staging_catalog_root / path));
}
