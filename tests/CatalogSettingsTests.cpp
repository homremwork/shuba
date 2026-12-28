#include "B02TestSupport.hpp"
#include "Persistence/CatalogStorage.hpp"
#include "Platform/LinuxFakes.hpp"
#include "UI/Session/CatalogSettingsSession.hpp"
#include "UI/Session/CatalogStartupSession.hpp"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <string>
#include <utility>

namespace {
using namespace shuba;
using Issue	 = ui::CatalogSettingsIssue;
namespace fs = std::filesystem;

struct Fixture final {
	core::RandomIdentifierSource random;
	test_support::b02::FakePathProvider files =
		test_support::b02::FakePathProvider::create_under_system_temp(
			"shuba-settings-" + random.next_stable_identifier().value());
	platform::LinuxFakePathProvider paths{files.root()};
	platform::ScriptedIdentifierSource identifiers;
	core::ManualClock clock{core::EpochMilliseconds{10000}};
	core::OperationGate gate;
	ui::CatalogSessionState session =
		ui::load_catalog_session({paths, identifiers, clock, false});
	fs::path root	  = files.active_catalog_root();
	fs::path settings = root / persistence::settings_file_path;
	fs::path copies	  = root / persistence::previous_data_copies_directory_path;

	ui::CatalogSettingsRequest request() const {
		return {.root		= root,
				.catalog_id = session.catalog_id.value(),
				.expected	= session.settings,
				.fields		= {.currency = " EUR ", .jpeg_quality = " 75 "}};
	}

	ui::CatalogSettingsResult save(const ui::CatalogSettingsRequest& edit) {
		return ui::save_catalog_settings(edit, gate, identifiers, clock);
	}

	std::string read(const fs::path& path) const {
		const auto contents = persistence::read_catalog_text(root, path);
		REQUIRE(contents);
		return *contents;
	}
};

TEST_CASE(
	"Settings accept explicit labels and whole JPEG quality values from 1 to "
	"100",
	"[settings][validation]") {
	using ui::validate_catalog_settings;
	CHECK(ui::catalog_settings_fields({})
		  == ui::CatalogSettingsFields{"BYN", "90"});
	for (const auto* currency : {"BYN", "руб.", " € ", "US $", "¥"})
		for (const auto* percent : {"1", "70", " 85 ", "100"})
			CHECK(validate_catalog_settings({currency, percent})
				  == Issue::None);
	for (const auto* percent : {"", " ", "0", "00", "-1", "101", "+9", "2.5",
								"90%", "8,0", "1e2", "99999999999999999999999"})
		CHECK(validate_catalog_settings({"CHF", percent}) == Issue::Quality);
	for (const auto& currency :
		 {std::string{}, std::string{"  "}, std::string{"BY\nN"},
		  std::string{"N\0L", 3}, std::string{"\xc0\xaf"}})
		CHECK(validate_catalog_settings({currency, "75"}) == Issue::Currency);
}

TEST_CASE(
	"A catalog keeps its own settings and opaque options through commit and "
	"reload",
	"[settings][session]") {
	Fixture fixture;
	REQUIRE(fixture.session.ready_for_browsing());
	REQUIRE(fixture.session.settings == persistence::SettingsRecord{});
	const auto original = std::string{
		R"({"custom":{"future":true},"defaultCurrency":"USD","jpegExport":{"profile":"display","quality":42}})"};
	std::ofstream{fixture.settings} << original;
	fixture.session = ui::reload_catalog_session(std::move(fixture.session));
	REQUIRE(fixture.session.ready_for_browsing());
	CHECK(fixture.session.settings.default_currency == "USD");
	CHECK(fixture.session.settings.jpeg_export.quality == 42);
	const auto manifest =
		fixture.read(fixture.root / persistence::manifest_file_path);
	const auto edit = fixture.request();
	fixture.identifiers.script_operation_identifier("settings-update");
	const auto result = fixture.save(edit);
	REQUIRE(result.saved);
	CHECK(result.issue == Issue::None);
	CHECK_FALSE(fixture.gate.is_busy());
	CHECK(result.saved->default_currency == "EUR");
	CHECK(result.saved->jpeg_export.quality == 75);
	CHECK(result.saved->unknown_fields.at("custom") == R"({"future":true})");
	CHECK(result.saved->jpeg_export.unknown_fields.at("profile")
		  == R"("display")");
	CHECK(fixture.read(fixture.root / persistence::manifest_file_path)
		  == manifest);
	const auto group = persistence::previous_copy_group_name(
		fixture.clock.now(),
		core::OperationIdentifier::try_create_file_safe("settings-update")
			.value());
	CHECK(fixture.read(fixture.copies / group / "settings.json") == original);
	const auto reopened = ui::load_catalog_session(
		{fixture.paths, fixture.identifiers, fixture.clock, false});
	CHECK(reopened.catalog_id == fixture.session.catalog_id);
	CHECK(reopened.settings == *result.saved);
	CHECK(fixture.save(edit).issue == Issue::Changed);
}

TEST_CASE(
	"Saving settings protects unchanged data, unavailable files and unrelated "
	"catalogs",
	"[settings][safety]") {
	Fixture fixture;
	REQUIRE(fixture.session.ready_for_browsing());
	auto edit	  = fixture.request();
	auto expected = fixture.read(fixture.settings);
	REQUIRE(fs::is_empty(fixture.copies));
	auto issue = Issue::None;
	std::optional<core::OperationGate::Lease> busy;
	SECTION("an unchanged form does not create a previous copy") {
		edit.fields = ui::catalog_settings_fields(edit.expected);
	}
	SECTION("bad input") {
		edit.fields.jpeg_quality = "40.5";
		issue					 = Issue::Quality;
	}
	SECTION("another operation owns the catalog") {
		busy = fixture.gate.try_acquire(
			core::OperationKind::BackupImport,
			fixture.identifiers.next_operation_identifier());
		REQUIRE(busy);
		issue = Issue::Busy;
	}
	SECTION("the active catalog has changed") {
		edit.catalog_id = fixture.identifiers.next_stable_identifier();
		issue			= Issue::Changed;
	}
	SECTION("another edit only changed an opaque setting") {
		expected = R"({"future":true})";
		std::ofstream{fixture.settings} << expected;
		issue = Issue::Changed;
	}
	SECTION("an unreadable setting must not be repaired by an edit") {
		expected = "{bad";
		std::ofstream{fixture.settings} << expected;
		issue = Issue::Unavailable;
	}
	SECTION("a symlink cannot redirect a settings write") {
		const auto moved = fixture.root / "elsewhere.json";
		fs::rename(fixture.settings, moved);
		fs::create_symlink(moved, fixture.settings);
		CHECK(fixture.save(edit).issue == Issue::Unavailable);
		CHECK(fs::is_symlink(fixture.settings));
		CHECK(fixture.read(moved) == expected);
		return;
	}
	SECTION("a failed temp reservation preserves the settings") {
		fixture.identifiers.script_operation_identifier("collision");
		const auto group = persistence::previous_copy_group_name(
			fixture.clock.now(),
			core::OperationIdentifier::try_create_file_safe("collision")
				.value());
		const auto temp = persistence::metadata_temp_file_path(
			fixture.root, "settings.json", group);
		std::ofstream{temp} << "preexisting";
		CHECK(fixture.save(edit).issue == Issue::WriteFailed);
		CHECK(fixture.read(temp) == "preexisting");
		CHECK(fixture.read(fixture.settings) == expected);
		CHECK_FALSE(fixture.gate.is_busy());
		return;
	}
	const auto actual = fixture.save(edit);
	CHECK(actual.issue == issue);
	CHECK(actual.saved.has_value() == (issue == Issue::None));
	CHECK(fixture.gate.is_busy() == busy.has_value());
	CHECK(fixture.read(fixture.settings) == expected);
	CHECK(fs::is_empty(fixture.copies));
}
}	 // namespace
