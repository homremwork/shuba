#include "B02TestSupport.hpp"
#include "Catalog/CatalogReplacement.hpp"
#include "Catalog/LocalCatalogCopies.hpp"
#include "Persistence/CatalogStorage.hpp"
#include "Platform/LinuxFakes.hpp"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>

namespace {
using namespace shuba;
namespace fs = std::filesystem;
using Kind	 = catalog::LocalCatalogKind;

void write(const fs::path& path, std::string_view content) {
	fs::create_directories(path.parent_path());
	std::ofstream out(path, std::ios::binary);
	REQUIRE(out << content);
}

std::string read(const fs::path& path) {
	std::ifstream in(path, std::ios::binary);
	REQUIRE(in);
	return {std::istreambuf_iterator<char>(in), {}};
}

void make_catalog(const fs::path& root, std::string id) {
	auto fixture = persistence::make_empty_catalog_fixture(
		*core::StableIdentifier::try_create_file_safe(std::move(id)),
		core::EpochMilliseconds{1000});
	write(root / "manifest.json",
		  persistence::serialize_manifest_json(fixture.manifest).json);
	write(root / "settings.json",
		  persistence::serialize_settings_json(fixture.settings).json);
	write(
		root / "data/items.jsonl",
		R"({"id":"item","schemaVersion":1,"displayName":"Coat","category":"other","tags":[],"status":"draft","createdAt":1,"updatedAt":2})"
		"\n");
	write(root / "data/storages.jsonl", "");
	write(
		root / "data/photos.jsonl",
		R"({"id":"photo","schemaVersion":1,"ownerType":"item","ownerId":"item","mediaFormat":"jxl","sortOrder":1,"isMain":true,"createdAt":5,"updatedAt":6})"
		"\n");
	write(root / "media/photos/photo.jxl",
		  std::string(std::size_t{512} * 1024, 'x'));
}

struct LocalCopies {
	core::RandomIdentifierSource ids;
	test_support::b02::FakePathProvider files =
		test_support::b02::FakePathProvider::create_under_system_temp(
			"shuba-history-" + ids.next_stable_identifier().value());
	platform::LinuxFakePathProvider provider{files.root()};
	platform::AppPrivatePaths paths =
		*provider.resolve_app_private_paths().value;
	persistence::CatalogContainerLayout layout =
		persistence::make_catalog_container_layout(paths.app_private_root);
	core::ManualClock clock{core::EpochMilliseconds{5000}};
	core::OperationGate gate;
	platform::NeverCancelledToken token;
	platform::ProgressCollector events;
	const fs::path work = layout.operation_tmp_root
						  / persistence::replacement_work_directory_name;
	const fs::path review = layout.operation_tmp_root / "import-staging";
	const fs::path old =
		layout.catalog_rollbacks_root
		/ persistence::previous_copy_group_name(
			core::EpochMilliseconds{2000},
			*core::OperationIdentifier::try_create_file_safe("old"));
	LocalCopies() { make_catalog(layout.active_catalog_root, "current"); }
	auto list() {
		return catalog::find_local_catalogs(paths, ids, gate, events, token);
	}
	auto stage(const catalog::LocalCatalogCopy& copy) {
		return catalog::review_local_catalog(paths, copy, ids, clock, gate,
											 events, token);
	}
	catalog::LocalCatalogCopy first() {
		const auto result = list();
		REQUIRE(result.succeeded());
		REQUIRE(result.value->size() == 1);
		return result.value->front();
	}
};

TEST_CASE_METHOD(LocalCopies,
				 "Recovery lists only recognized previous or parked catalogs, "
				 "newest saved copy first",
				 "[backup][local]") {
	REQUIRE(list().value->empty());
	make_catalog(layout.catalog_rollbacks_root / "unrelated", "external");
	make_catalog(old, "old");
	make_catalog(layout.catalog_rollbacks_root / "p00000000000000003000-newer",
				 "newer");
	make_catalog(work / "a" / persistence::parked_catalog_directory_name,
				 "parked");
	make_catalog(work / "bad.name" / persistence::parked_catalog_directory_name,
				 "bad");
	make_catalog(work / "no-marker", "unknown");
	fs::create_directories(layout.catalog_rollbacks_root
						   / "p00000000000000009000-incomplete");
	fs::create_directory_symlink(
		layout.active_catalog_root,
		layout.catalog_rollbacks_root / "p00000000000000100000-link");
	fs::create_directory_symlink(work / "a", work / "b");
	const auto found = list();
	REQUIRE(found.succeeded());
	const auto& copies = *found.value;
	REQUIRE(copies.size() == 3);
	CHECK(copies[0].saved_at == core::EpochMilliseconds{3000});
	CHECK(copies[1].saved_at == core::EpochMilliseconds{2000});
	CHECK(copies[2].kind == Kind::Interrupted);
	CHECK(copies[2].group == "a");
	CHECK_FALSE(copies[2].saved_at);
	CHECK_FALSE(gate.is_busy());
}

TEST_CASE_METHOD(LocalCopies,
				 "Review copies data without reviving startup markers or "
				 "consuming rollback evidence",
				 "[backup][local]") {
	fs::path source;
	SECTION("successful import's previous catalog") {
		source = old;
	}
	SECTION("interrupted import") {
		source = work / "original" / persistence::parked_catalog_directory_name;
	}
	make_catalog(source, "previous");
	write(source / "recovery/startup/active-startup-attempt.json",
		  "stale startup");
	write(source / "backup/previous-data-copies/group/data/items.jsonl",
		  "stale data");
	write(source / "tmp/pending.jpg", "stale photo");
	write(source / "extras/receipt", "saved note");
	const auto current = read(layout.active_catalog_root / "manifest.json");
	const auto staged  = stage(first());
	REQUIRE(staged.succeeded());
	REQUIRE(staged.staging_catalog_root);
	const auto& root = *staged.staging_catalog_root;
	REQUIRE(root.parent_path() == review);
	CHECK(staged.validation.catalog_id->value() == "previous");
	CHECK(staged.validation.items_accepted == 1);
	CHECK(staged.validation.photos_accepted == 1);
	CHECK_FALSE(staged.validation.explicit_warning_required());
	CHECK(read(root / "media/photos/photo.jxl")
		  == read(source / "media/photos/photo.jxl"));
	CHECK(read(root / "extras/receipt") == "saved note");
	for (const auto& name : {"recovery", "tmp", "backup"}) {
		CHECK_FALSE(fs::exists(root / name));
		CHECK(fs::is_directory(source / name));
	}
	write(root / "data/items.jsonl", "changed privately");
	REQUIRE(catalog::discard_import_staging(paths, root, gate).succeeded());
	CHECK_FALSE(fs::exists(root));
	CHECK(read(source / "data/items.jsonl").contains("Coat"));
	CHECK(read(layout.active_catalog_root / "manifest.json") == current);
	CHECK_FALSE(gate.is_busy());
}

TEST_CASE_METHOD(LocalCopies,
				 "Recovery rechecks the selected source and refuses links, "
				 "stale entries and changed handles",
				 "[backup][local]") {
	make_catalog(old, "previous");
	auto copy = first();
	SECTION("saved directory disappeared") {
		fs::rename(old, files.root() / "moved");
	}
	SECTION("different timestamp") {
		copy.saved_at = core::EpochMilliseconds{42};
	}
	SECTION("selected a parent") {
		copy.group = "../active-catalog";
	}
	SECTION("redirected data directory") {
		fs::rename(old / "data", old / "data-origin");
		fs::create_directory_symlink(layout.active_catalog_root / "data",
									 old / "data");
	}
	SECTION("parent link") {
		fs::rename(layout.catalog_rollbacks_root, files.root() / "away");
		fs::create_directory_symlink(files.root() / "away",
									 layout.catalog_rollbacks_root);
	}
	SECTION("manifest is invalid") {
		write(old / "manifest.json", "invalid");
	}
	SECTION("untrusted temporary path") {
		paths.operation_tmp_root = files.root();
	}
	const auto current = read(layout.active_catalog_root / "manifest.json");
	const auto staged  = stage(copy);
	CHECK(staged.failed());
	CHECK_FALSE(staged.staging_catalog_root);
	CHECK_FALSE(staged.diagnostics.empty());
	CHECK((!fs::exists(review) || fs::is_empty(review)));
	CHECK(read(layout.active_catalog_root / "manifest.json") == current);
	CHECK_FALSE(gate.is_busy());
}

TEST_CASE_METHOD(LocalCopies,
				 "Cancelling during local copy leaves the original and "
				 "releases the operation gate",
				 "[backup][local]") {
	make_catalog(old, "previous");
	const auto copy = first();
	struct Cancel final : platform::CancellationToken {
		mutable int checks{};
		bool cancellation_requested() const noexcept override {
			return ++checks > 14;
		}
	} cancel;
	const auto staged = catalog::review_local_catalog(paths, copy, ids, clock,
													  gate, events, cancel);
	REQUIRE(staged.was_user_cancelled());
	CHECK_FALSE(staged.staging_catalog_root);
	CHECK(fs::is_empty(review));
	CHECK(fs::file_size(old / "media/photos/photo.jxl") == 512 * 1024);
	CHECK_FALSE(gate.is_busy());
	auto lease = gate.try_acquire(core::OperationKind::PhotoImport,
								  ids.next_operation_identifier());
	REQUIRE(lease);
	CHECK_FALSE(list().succeeded());
	CHECK_FALSE(stage(copy).succeeded());
}

TEST_CASE_METHOD(LocalCopies,
				 "Replacing from a saved copy preserves the just-replaced "
				 "catalog for another review",
				 "[backup][local]") {
	make_catalog(old, "previous");
	const auto staged = stage(first());
	REQUIRE(staged.succeeded());
	catalog::CatalogReplacementUseCase replace{ids, clock, gate};
	const auto commit = [&](bool confirmed) {
		return replace.replace_with_staged_import(
			{.app_private_root		= paths.app_private_root,
			 .staged_catalog_root	= *staged.staging_catalog_root,
			 .replacement_confirmed = confirmed},
			events, token);
	};
	REQUIRE_FALSE(commit(false).succeeded());
	CHECK(
		read(layout.active_catalog_root / "manifest.json").contains("current"));
	REQUIRE(commit(true).succeeded());
	CHECK(read(layout.active_catalog_root / "manifest.json")
			  .contains("previous"));
	const auto undo = stage(first());
	REQUIRE(undo.succeeded());
	CHECK(undo.validation.catalog_id->value() == "current");
}
}	 // namespace
