#include "Platform/LinuxFakes.hpp"
#include "UI/Session/CatalogStartupSession.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <system_error>

namespace {
class TemporaryDirectory final {
public:
	explicit TemporaryDirectory(std::string leaf_name)
		: root(std::filesystem::temp_directory_path() / std::move(leaf_name)) {
		reset();
	}

	TemporaryDirectory(const TemporaryDirectory&)			 = delete;
	TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

	~TemporaryDirectory() {
		std::error_code error;
		std::filesystem::remove_all(root, error);
	}

	void reset() {
		std::error_code error;
		std::filesystem::remove_all(root, error);
		std::filesystem::create_directories(root, error);
		REQUIRE(!error);
	}

	[[nodiscard]] const std::filesystem::path& path() const noexcept {
		return root;
	}

private:
	std::filesystem::path root;
};

[[nodiscard]] shuba::ui::CatalogSessionState load_session(
	shuba::platform::LinuxFakePathProvider& path_provider,
	shuba::platform::ScriptedIdentifierSource& identifiers,
	shuba::core::ManualClock& clock, bool debug_demo_seed_enabled) {
	return shuba::ui::load_catalog_session(shuba::ui::CatalogSessionLoadRequest{
		.path_provider			 = path_provider,
		.identifiers			 = identifiers,
		.clock					 = clock,
		.debug_demo_seed_enabled = debug_demo_seed_enabled});
}
}	 // namespace

TEST_CASE("B17 debug startup seeds canonical demo catalog once") {
	TemporaryDirectory temporary{"shuba-b17-debug-demo"};
	shuba::platform::LinuxFakePathProvider path_provider{temporary.path()};
	shuba::platform::ScriptedIdentifierSource identifiers;
	identifiers.script_stable_identifier("catalog-debug-demo");
	identifiers.script_operation_identifier("operation-init-demo");
	identifiers.script_operation_identifier("operation-demo-storages");
	identifiers.script_operation_identifier("operation-demo-items");
	identifiers.script_operation_identifier("operation-demo-photos");
	shuba::core::ManualClock clock{
		shuba::core::EpochMilliseconds{1760000000000}};

	shuba::ui::CatalogSessionState first =
		load_session(path_provider, identifiers, clock, true);

	REQUIRE(first.source
			== shuba::ui::CatalogSessionStartupSource::SeededDemoCatalog);
	REQUIRE(first.ready_for_browsing());
	REQUIRE(first.demo_catalog_seeded);
	REQUIRE(first.demo_catalog_active);
	REQUIRE(first.repository.items.size() >= 5U);
	REQUIRE(first.repository.storages.size() >= 4U);
	REQUIRE(first.repository.photos.size() >= 5U);
	REQUIRE(first.degraded());
	REQUIRE(first.search_index.items.size() == first.repository.items.size());
	REQUIRE(
		std::filesystem::exists(first.paths->active_catalog_root
								/ std::filesystem::path{std::string{
									shuba::ui::debug_demo_marker_file_name}}));

	shuba::ui::CatalogSessionState second =
		load_session(path_provider, identifiers, clock, true);

	REQUIRE(second.source
			== shuba::ui::CatalogSessionStartupSource::ExistingCatalog);
	REQUIRE(second.ready_for_browsing());
	REQUIRE_FALSE(second.demo_catalog_seeded);
	REQUIRE(second.demo_catalog_active);
	REQUIRE(second.repository.items.size() == first.repository.items.size());
}

TEST_CASE("B17 release startup initializes empty catalog without demo seed") {
	TemporaryDirectory temporary{"shuba-b17-release-empty"};
	shuba::platform::LinuxFakePathProvider path_provider{temporary.path()};
	shuba::platform::ScriptedIdentifierSource identifiers;
	identifiers.script_stable_identifier("catalog-release-empty");
	identifiers.script_operation_identifier("operation-release-init");
	shuba::core::ManualClock clock{
		shuba::core::EpochMilliseconds{1760000000000}};

	shuba::ui::CatalogSessionState state =
		load_session(path_provider, identifiers, clock, false);

	REQUIRE(state.source
			== shuba::ui::CatalogSessionStartupSource::InitializedEmptyCatalog);
	REQUIRE(state.ready_for_browsing());
	REQUIRE(state.initialized_empty_catalog);
	REQUIRE_FALSE(state.demo_catalog_seeded);
	REQUIRE_FALSE(state.demo_catalog_active);
	REQUIRE(state.repository.items.empty());
	REQUIRE(state.repository.storages.empty());
	REQUIRE(state.repository.photos.empty());
	REQUIRE(state.load_status == shuba::persistence::CatalogLoadStatus::Normal);
}

TEST_CASE("B17 debug startup preserves existing canonical empty catalog") {
	TemporaryDirectory temporary{"shuba-b17-debug-existing"};
	shuba::platform::LinuxFakePathProvider path_provider{temporary.path()};
	shuba::platform::ScriptedIdentifierSource initializer_identifiers;
	initializer_identifiers.script_stable_identifier("catalog-existing-empty");
	initializer_identifiers.script_operation_identifier(
		"operation-existing-init");
	shuba::core::ManualClock clock{
		shuba::core::EpochMilliseconds{1760000000000}};

	shuba::ui::CatalogSessionState initialized =
		load_session(path_provider, initializer_identifiers, clock, false);
	REQUIRE(initialized.ready_for_browsing());
	REQUIRE(initialized.repository.items.empty());

	shuba::platform::ScriptedIdentifierSource debug_identifiers;
	shuba::ui::CatalogSessionState debug_load =
		load_session(path_provider, debug_identifiers, clock, true);

	REQUIRE(debug_load.source
			== shuba::ui::CatalogSessionStartupSource::ExistingCatalog);
	REQUIRE(debug_load.ready_for_browsing());
	REQUIRE_FALSE(debug_load.demo_catalog_seeded);
	REQUIRE_FALSE(debug_load.demo_catalog_active);
	REQUIRE(debug_load.repository.items.empty());
	REQUIRE(debug_load.repository.storages.empty());
}

TEST_CASE(
	"An interruption between catalog renames restores a unique parked catalog "
	"before initialization",
	"[b17][interruption]") {
	using namespace shuba;
	TemporaryDirectory temp{"shuba-b17-interrupted-replacement"};
	platform::LinuxFakePathProvider provider{temp.path()};
	platform::ScriptedIdentifierSource identifiers;
	core::ManualClock clock{core::EpochMilliseconds{10000}};
	const auto before = load_session(provider, identifiers, clock, true);
	REQUIRE(before.ready_for_browsing());
	REQUIRE_FALSE(before.repository.items.empty());
	const auto active = before.paths->active_catalog_root;
	const auto work = before.paths->operation_tmp_root / "catalog-replacement";
	const auto parked = work / "op-110" / "active-before-replacement";
	std::filesystem::create_directories(parked.parent_path());
	std::filesystem::rename(active, parked);
	REQUIRE_FALSE(std::filesystem::exists(active));
	const auto has_notice = [](const ui::CatalogSessionState& current,
							   std::string_view code) {
		return std::ranges::any_of(
			current.startup_diagnostics,
			[&](const auto& issue) { return issue.code == code; });
	};
	auto guarded = [&] {
		return ui::load_guarded_catalog_session(
			{.path_provider			  = provider,
			 .identifiers			  = identifiers,
			 .clock					  = clock,
			 .app_version			  = "test",
			 .platform				  = "host",
			 .debug_demo_seed_enabled = true});
	};
	const auto check_recovery = [&](const ui::CatalogSessionState& after) {
		CHECK(after.ready_for_browsing());
		CHECK(after.source == ui::CatalogSessionStartupSource::ExistingCatalog);
		CHECK_FALSE(after.initialized_empty_catalog);
		CHECK_FALSE(after.demo_catalog_seeded);
		CHECK(after.demo_catalog_active);
		CHECK(has_notice(after, "catalog-replacement-interrupted-restored"));
		CHECK(after.repository.items.size() == before.repository.items.size());
		CHECK(std::filesystem::is_regular_file(active / "manifest.json"));
		CHECK_FALSE(std::filesystem::exists(parked));
	};
	SECTION("Normal startup") {
		check_recovery(load_session(provider, identifiers, clock, false));
		const auto again = load_session(provider, identifiers, clock, false);
		CHECK(again.ready_for_browsing());
		CHECK_FALSE(
			has_notice(again, "catalog-replacement-interrupted-restored"));
	}
	SECTION(
		"Guarded Android startup writes its marker only after restoring the "
		"old root") {
		check_recovery(guarded());
		CHECK(std::filesystem::exists(
			active / "recovery/startup/active-startup-attempt.json"));
	}
	SECTION("Multiple candidates are left in place for recovery") {
		const auto second = work / "op-111" / "active-before-replacement";
		std::filesystem::create_directories(second.parent_path());
		std::filesystem::copy(parked, second,
							  std::filesystem::copy_options::recursive);
		const auto result = guarded();
		CHECK(result.fatal());
		CHECK_FALSE(result.initialized_empty_catalog);
		CHECK(has_notice(result, "catalog-replacement-interrupted-blocked"));
		CHECK(std::filesystem::exists(second / "manifest.json"));
		CHECK(std::filesystem::exists(parked / "manifest.json"));
		CHECK_FALSE(std::filesystem::exists(active / "manifest.json"));
	}
	SECTION("An unexpected existing file is never overwritten") {
		std::filesystem::create_directories(active / "media/photos");
		std::ofstream(active / "media/photos/leftover.jxl") << "evidence";
		const auto result = load_session(provider, identifiers, clock, false);
		CHECK(result.fatal());
		CHECK(has_notice(result, "catalog-replacement-interrupted-blocked"));
		CHECK(std::filesystem::exists(parked / "manifest.json"));
		CHECK_FALSE(std::filesystem::exists(active / "manifest.json"));
		CHECK(std::filesystem::exists(active / "media/photos/leftover.jxl"));
	}
	SECTION("A symlink cannot be promoted in place of a catalog") {
		const auto external = temp.path() / "external";
		std::filesystem::rename(parked, external);
		std::filesystem::create_directory_symlink(external, parked);
		auto result = guarded();
		CHECK(result.fatal());
		CHECK(std::filesystem::is_symlink(parked));
		CHECK(std::filesystem::exists(external / "manifest.json"));
		CHECK_FALSE(std::filesystem::is_symlink(active));
		CHECK_FALSE(std::filesystem::exists(active / "manifest.json"));
	}
	SECTION("A link inside the parked catalog blocks automatic recovery") {
		std::filesystem::create_directory_symlink(temp.path(), parked / "loop");
		auto result = guarded();
		CHECK(result.fatal());
		CHECK(std::filesystem::is_symlink(parked / "loop"));
		CHECK_FALSE(std::filesystem::exists(active / "manifest.json"));
	}
	SECTION("A restored startup marker still opens crash safe mode") {
		const auto marker =
			parked / "recovery/startup/active-startup-attempt.json";
		std::filesystem::create_directories(marker.parent_path());
		std::ofstream(marker) << "invalid interrupted marker";
		auto result = guarded();
		CHECK(result.source
			  == ui::CatalogSessionStartupSource::StartupCrashSafeMode);
		CHECK(std::filesystem::exists(active / "manifest.json"));
		CHECK_FALSE(std::filesystem::exists(parked));
		CHECK_FALSE(result.demo_catalog_seeded);
	}
	SECTION(
		"An already installed catalog takes precedence and recovery evidence "
		"is preserved") {
		std::filesystem::create_directories(active);
		std::filesystem::copy(parked, active,
							  std::filesystem::copy_options::recursive);
		std::ofstream(active / "data/items.jsonl", std::ios::trunc);
		const auto result = load_session(provider, identifiers, clock, false);
		CHECK(result.ready_for_browsing());
		CHECK(result.repository.items.empty());
		CHECK_FALSE(
			has_notice(result, "catalog-replacement-interrupted-restored"));
		CHECK(std::filesystem::exists(parked / "manifest.json"));
	}
}

TEST_CASE("Startup refuses non-files and indirect canonical catalog paths",
		  "[b17][integrity]") {
	using namespace shuba;
	namespace fs = std::filesystem;
	TemporaryDirectory temp{"shuba-b17-physical-metadata"};
	platform::LinuxFakePathProvider provider{temp.path()};
	platform::ScriptedIdentifierSource identifiers;
	core::ManualClock clock{core::EpochMilliseconds{10000}};
	const auto before = load_session(provider, identifiers, clock, true);
	REQUIRE(before.ready_for_browsing());
	REQUIRE_FALSE(before.repository.items.empty());
	const auto& root	= before.paths->active_catalog_root;
	const auto items	= root / "data/items.jsonl";
	const auto external = temp.path() / "kept-outside";
	SECTION("a directory cannot stand in for an empty table") {
		fs::rename(items, external);
		fs::create_directories(items);
	}
	SECTION("an item table cannot be read from outside the active catalog") {
		fs::rename(items, external);
		fs::create_symlink(external, items);
	}
	SECTION("a real file cannot be loaded through a linked data directory") {
		fs::rename(root / "data", external);
		fs::create_directory_symlink(external, root / "data");
	}
	SECTION("a link to an otherwise valid manifest is rejected") {
		fs::rename(root / "manifest.json", external);
		fs::create_symlink(external, root / "manifest.json");
	}
	const auto check = [&](const ui::CatalogSessionState& current) {
		CHECK(current.fatal());
		CHECK_FALSE(current.ready_for_browsing());
		CHECK_FALSE(current.initialized_empty_catalog);
		CHECK_FALSE(current.demo_catalog_seeded);
		CHECK(std::ranges::any_of(current.load_result.diagnostics,
								  [](const auto& issue) {
			return issue.code == "canonical_file_unavailable";
		}));
		CHECK(fs::exists(external));
	};
	check(load_session(provider, identifiers, clock, false));
	check(ui::reload_catalog_session(before));
}

TEST_CASE("Startup excludes redirected photo media from the catalog scan",
		  "[b17][integrity]") {
	using namespace shuba;
	namespace fs = std::filesystem;
	TemporaryDirectory temp{"shuba-b17-physical-media"};
	platform::LinuxFakePathProvider provider{temp.path()};
	platform::ScriptedIdentifierSource identifiers;
	core::ManualClock clock{core::EpochMilliseconds{10000}};
	const auto before = load_session(provider, identifiers, clock, true);
	REQUIRE(before.ready_for_browsing());
	const auto& root	= before.paths->active_catalog_root;
	const auto photos	= root / "media/photos";
	const auto external = temp.path() / "kept-outside";
	fs::create_directories(photos);
	const auto source = photos / "provided.jxl";
	std::ofstream(source) << "provided";
	SECTION("linked file") {
		fs::rename(source, external);
		fs::create_symlink(external, source);
	}
	SECTION("linked photo directory") {
		fs::rename(photos, external);
		fs::create_directory_symlink(external, photos);
	}
	SECTION("linked media directory") {
		fs::rename(root / "media", external);
		fs::create_directory_symlink(external, root / "media");
	}
	const auto current = ui::reload_catalog_session(before);
	CHECK(current.degraded());
	CHECK(current.ready_for_browsing());
	CHECK(
		std::ranges::any_of(current.startup_diagnostics, [](const auto& issue) {
		return issue.code == "media_scan_unavailable";
	}));
	CHECK(current.repository.recovery_summary.orphan_media_count == 0);
	CHECK(fs::exists(external));
	CHECK(fs::exists(source));
}

TEST_CASE("Private path setup checks every component before creating children",
		  "[b17][paths][integrity]") {
	using namespace shuba;
	namespace fs = std::filesystem;
	TemporaryDirectory temp{"shuba-b17-private-links"};
	platform::LinuxFakePathProvider provider{temp.path()};
	const auto root	   = temp.path() / "app-private";
	const auto outside = temp.path() / "outside";
	fs::create_directory(outside);
	fs::path link;
	SECTION("an app root cannot be redirected") {
		link = root;
	}
	SECTION("a redirected catalog must not receive new media directories") {
		link = root / "active-catalog";
	}
	SECTION("a linked operation directory cannot redirect staging and export") {
		link = root / "operation-tmp";
	}
	SECTION("a linked staging area cannot hold files claimed by this app") {
		link = root / "operation-tmp/staged-content";
	}
	SECTION("a linked export area is not usable") {
		link = root / "operation-tmp/exports";
	}
	fs::create_directories(link.parent_path());
	fs::create_directory_symlink(outside, link);
	const auto paths = provider.resolve_app_private_paths();
	CHECK(paths.failed());
	CHECK_FALSE(paths.value);
	CHECK(fs::is_symlink(link));
	CHECK(fs::is_empty(outside));
}

TEST_CASE(
	"A broken media location leaves catalog data available without following "
	"it",
	"[b17][paths][integrity]") {
	using namespace shuba;
	namespace fs = std::filesystem;
	TemporaryDirectory temp{"shuba-b17-unavailable-media"};
	platform::LinuxFakePathProvider provider{temp.path()};
	platform::ScriptedIdentifierSource identifiers;
	core::ManualClock clock{core::EpochMilliseconds{10000}};
	const auto before = load_session(provider, identifiers, clock, true);
	REQUIRE(before.ready_for_browsing());
	const auto& root   = before.paths->active_catalog_root;
	const auto outside = temp.path() / "untouched";
	fs::create_directory(outside);
	fs::rename(root / "media", temp.path() / "original");
	SECTION("a linked media root without a photos subdirectory") {
		fs::create_directory_symlink(outside, root / "media");
	}
	SECTION("a plain file in place of a media directory") {
		std::ofstream{root / "media"} << "unrecognized";
	}
	SECTION("a plain file in place of photos") {
		fs::create_directory(root / "media");
		std::ofstream{root / "media/photos"} << "unrecognized";
	}
	const auto after = load_session(provider, identifiers, clock, false);
	CHECK(fs::is_empty(outside));
	CHECK(after.ready_for_browsing());
	CHECK(after.degraded());
	CHECK(after.catalog_id == before.catalog_id);
	CHECK(after.repository.items.size() == before.repository.items.size());
	CHECK(after.repository.photos.size() == before.repository.photos.size());
	CHECK(fs::exists(root / "media"));
}

TEST_CASE("A fresh parent can be created before the private path layout",
		  "[b17][paths]") {
	TemporaryDirectory temp{"shuba-b17-new-parent"};
	shuba::platform::LinuxFakePathProvider provider{temp.path() / "fresh"};
	const auto paths = provider.resolve_app_private_paths();
	REQUIRE(paths.succeeded());
	CHECK(std::filesystem::is_directory(paths.value->media_root));
}
