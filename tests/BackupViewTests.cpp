#include "ScreenHarness.hpp"
#include "UI/Guide/GuideBook.hpp"
#include "UI/Session/CatalogStartupSession.hpp"
#include "UI/View/ScreenText.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace {
using namespace shuba;
using test_support::ScreenHarness;
using Message  = localization::MessageId;
using Language = localization::Language;
using Target   = ui::GuideTarget;
using Status   = persistence::CatalogLoadStatus;

void draw(ScreenHarness& screen) {
	screen.route.destination = ui::RootDestination::BackupRecovery;
	screen.draw(&ui::ScreenRenderer::build_backup_recovery_content);
	for (auto* child : screen.content.getChildren()) {
		CHECK(screen.content.getLocalBounds().contains(child->getBounds()));
		if (dynamic_cast<juce::Button*>(child))
			CHECK(child->getHeight() >= 44);
	}
}

juce::String all_text(ScreenHarness& screen) {
	juce::String result;
	for (auto* child : screen.content.getChildren())
		result += child->getTitle() + "\n";
	return result;
}

TEST_CASE(
	"Recovery links select the affected album and stay out of incoming reviews",
	"[ui][backup][guide]") {
	const auto id = [](const std::string& value) {
		return *core::StableIdentifier::try_create_file_safe(value);
	};
	for (const auto language : {Language::English, Language::Russian}) {
		ScreenHarness screen(language, 264);
		const auto shared = id("shared");
		catalog::CatalogRepositoryInput input{
			.items	  = {{.record = {.id		   = shared,
									 .display_name = "Coat",
									 .storage_id   = id("lost")}}},
			.storages = {{.record = {.id				= shared,
									 .display_name		= "Bedroom",
									 .parent_storage_id = id("missing")}}},
			.photos =
				{{.record = {.id	   = id("cover"),
							 .owner_id = shared,
							 .is_main  = true}},
				 {.record = {.id		 = id("second"),
							 .owner_id	 = shared,
							 .sort_order = 1}},
				 {.record = {.id		 = id("third"),
							 .owner_type = domain::PhotoOwnerType::Storage,
							 .owner_id	 = shared}},
				 {.record = {.id = id("orphan"), .owner_id = id("absent")}}},
			.media = {
				.readable_photo_media_files = {"media/photos/cover.jxl"}}};
		screen.load(std::move(input));
		screen.session.load_status	  = Status::Degraded;
		screen.backup.report.expanded = true;
		std::vector<domain::PhotoOwner> owners;
		std::vector<std::optional<core::StableIdentifier>> photos;
		screen.actions.open_report_record = [&](const auto& owner,
												const auto& photo) {
			owners.push_back(owner);
			photos.push_back(photo);
		};
		draw(screen);
		auto* link =
			ui::find_guide_target(screen.content, Target::AffectedRecord);
		REQUIRE(link);
		REQUIRE(ui::find_guide_target(screen.content, Target::IssueDetails));
		CHECK(ui::guide_page(screen.session, screen.route, screen.filters,
							 screen.item, screen.storage, screen.display,
							 screen.backup)
			  == ui::GuidePage::IssueList);
		CHECK_FALSE(all_text(screen).contains("missing_photo_media"));
		CHECK(all_text(screen).contains(
			ui::juce_text(screen.loc.text(Message::RecoveryNoOwner))));
		for (auto* button : screen.children<juce::Button>()) {
			if (button->getButtonText() == "Coat"
				|| button->getButtonText() == "Bedroom") {
				REQUIRE(button->onClick);
				button->onClick();
			}
		}
		REQUIRE(owners.size() == 4);
		CHECK(owners[0].type == domain::PhotoOwnerType::Item);
		CHECK(owners[1].type == domain::PhotoOwnerType::Storage);
		CHECK(photos[0] == id("second"));
		CHECK(photos[1] == id("third"));
		CHECK_FALSE(photos[2]);
		CHECK_FALSE(photos[3]);
		screen.backup.pending_import_staging.emplace();
		draw(screen);
		CHECK_FALSE(
			ui::find_guide_target(screen.content, Target::AffectedRecord));
		CHECK_FALSE(
			ui::find_guide_target(screen.content, Target::IssueDetails));
	}
}

TEST_CASE("An issue page stays in range after a correction", "[ui][backup]") {
	ScreenHarness screen;
	catalog::CatalogRepositoryInput input;
	const auto make_id = [](int n) {
		return *core::StableIdentifier::try_create_file_safe(
			"row-" + std::to_string(n));
	};
	for (int n = 0; n < 6; ++n)
		input.items.push_back(
			{.record = {.id			  = make_id(n),
						.display_name = "Lost " + std::to_string(n),
						.storage_id	  = make_id(20)}});
	screen.load(input);
	screen.session.load_status	  = Status::Degraded;
	screen.backup.report.expanded = true;
	draw(screen);
	CHECK(all_text(screen).contains("Lost 4"));
	CHECK_FALSE(all_text(screen).contains("Lost 5"));
	const auto next =
		ui::juce_text(screen.loc.text(Message::RecoveryRecordsNext));
	const auto previous =
		ui::juce_text(screen.loc.text(Message::RecoveryRecordsBack));
	const auto buttons = screen.children<juce::Button>();
	const auto found   = std::ranges::find_if(buttons, [&](const auto* button) {
		  return button->getButtonText() == next + "  1 / 2";
	  });
	REQUIRE(found != buttons.end());
	REQUIRE((*found)->isEnabled());
	const auto advance = (*found)->onClick;
	REQUIRE(advance);
	advance();
	draw(screen);
	CHECK(all_text(screen).contains(previous + "  2 / 2"));
	CHECK(all_text(screen).contains("Lost 5"));
	CHECK_FALSE(all_text(screen).contains("Lost 4"));
	input.items.back().record.storage_id.reset();
	screen.load(std::move(input));
	draw(screen);
	CHECK(screen.backup.report.records_page == 0);
	CHECK(all_text(screen).contains("Lost 4"));
	CHECK_FALSE(all_text(screen).contains(next));
	CHECK_FALSE(all_text(screen).contains(previous));
}

TEST_CASE(
	"Recovery actions are visible before technical details at narrow widths",
	"[ui][backup]") {
	for (auto lang : {Language::English, Language::Russian}) {
		ScreenHarness screen(lang, 300);
		screen.session.load_status = Status::Degraded;
		screen.session.repository.recovery_summary.broken_reference_count = 3;
		screen.session.repository.diagnostics.push_back(
			{.code		 = "missing_photo_media",
			 .subject_id = "photo-12",
			 .message	 = "file missing"});
		for (int i = 1; i <= 12; ++i)
			screen.session.startup_diagnostics.push_back(
				{.code	  = "test_issue_" + std::to_string(i),
				 .message = "technical entry"});
		draw(screen);
		auto* restore = screen.find(Message::ImportBackupButton);
		REQUIRE(restore);
		CHECK(restore->getBottom() <= 465);
		REQUIRE(screen.find(Message::BackupExportButton));
		REQUIRE(screen.find(Message::BackupLocalFind));
		REQUIRE(screen.find(Message::DiagnosticExportButton));
		CHECK_FALSE(all_text(screen).contains("test_issue"));
		CHECK_FALSE(all_text(screen).contains("missing_photo_media"));
		CHECK_FALSE(all_text(screen).contains("items="));
		CHECK(ui::make_recovery_ui_summary(screen.session, false)
				  .technical_details.empty());
		screen.press(Message::RecoveryReportShow);
		draw(screen);
		const auto text = [&](Message m) {
			return ui::juce_text(screen.loc.text(m));
		};
		CHECK(all_text(screen).contains(text(Message::RecoveryMediaMissing)
										+ " 1"));
		CHECK(all_text(screen).contains(text(Message::RecoveryBroken) + " 2"));
		CHECK_FALSE(all_text(screen).contains("test_issue"));
		screen.press(Message::RecoveryReportDetails);
		draw(screen);
		CHECK(all_text(screen).contains("photo-12"));
		CHECK(all_text(screen).contains("test_issue_3"));
		CHECK_FALSE(all_text(screen).contains("test_issue_4"));
		bool more = false;
		for (auto* button : screen.children<juce::Button>()) {
			if (!button->getButtonText().startsWith(
					text(Message::RecoveryReportAdditional)))
				continue;
			const auto action = button->onClick;
			action();
			more = true;
			break;
		}
		REQUIRE(more);
		draw(screen);
		CHECK(all_text(screen).contains("test_issue_4"));
		CHECK_FALSE(all_text(screen).contains("photo-12"));
		screen.press(Message::Previous);
		draw(screen);
		CHECK(all_text(screen).contains("photo-12"));
		screen.press(Message::RecoveryReportHide);
		draw(screen);
		CHECK_FALSE(all_text(screen).contains("test_issue"));
		CHECK_FALSE(screen.backup.report.technical);
	}
}

TEST_CASE(
	"A valid empty copy warns only when the current catalog could have data",
	"[ui][backup][review][empty-copy]") {
	for (const auto lang : {Language::English, Language::Russian}) {
		ScreenHarness screen(lang, 260);
		auto& review =
			screen.backup.pending_import_staging.emplace().validation;
		review.load_status = Status::Normal;
		const auto warning =
			ui::juce_text(screen.loc.text(Message::BackupEmptyReplacement));
		draw(screen);
		CHECK_FALSE(all_text(screen).contains(warning));
		REQUIRE(screen.find(Message::ConfirmValidatedBackupReplacement));
		for (auto status : {Status::Fatal, Status::Degraded}) {
			screen.session.load_status = status;
			draw(screen);
			CHECK(all_text(screen).contains(warning));
			CHECK_FALSE(
				screen.find(Message::ConfirmValidatedBackupReplacement));
			REQUIRE(screen.find(Message::AcknowledgeDegradedImport));
		}
		screen.session.load_status = Status::Normal;
		screen.session.repository.items.push_back(
			{.record = {
				 .id = core::StableIdentifier::try_create_file_safe("jacket")
						   .value()}});
		draw(screen);
		CHECK(all_text(screen).contains(warning));
		const auto* button = screen.find(Message::AcknowledgeDegradedImport);
		REQUIRE(button);
		const auto previous						  = button->getBounds();
		screen.backup.import_warning_acknowledged = true;
		draw(screen);
		CHECK(all_text(screen).contains(warning));
		CHECK_FALSE(screen.find(Message::AcknowledgeDegradedImport));
		auto* replace = screen.find(Message::ConfirmValidatedBackupReplacement);
		REQUIRE(replace);
		CHECK(replace->getY() >= previous.getBottom() + 44);
		screen.backup.close_review();
		CHECK_FALSE(screen.backup.import_warning_acknowledged);
		screen.backup.pending_import_staging.emplace().validation = {
			.load_status = Status::Normal, .storages_accepted = 1};
		draw(screen);
		CHECK_FALSE(all_text(screen).contains(warning));
		CHECK(screen.find(Message::ConfirmValidatedBackupReplacement));
	}
}

TEST_CASE(
	"Only the reviewed catalog and explicit decision are available during "
	"import",
	"[ui][backup][review]") {
	for (auto lang : {Language::English, Language::Russian}) {
		ScreenHarness screen(lang, 260);
		auto& review	   = screen.backup.pending_import_staging.emplace();
		review.source_name = "Архив.zip";
		review.archive_byte_count = 3145728;
		review.validation		  = {.load_status		= Status::Degraded,
									 .items_accepted	= 13,
									 .storages_accepted = 2,
									 .photos_accepted	= 5,
									 .items_skipped		= 19};
		screen.actions.confirm_staged_backup_import = [&] {
			screen.backup.import_warning_acknowledged = true;
		};
		bool discarded								= false;
		screen.actions.discard_staged_backup_import = [&] { discarded = true; };
		draw(screen);
		CHECK(screen.renderer->screen_title()
			  == ui::juce_text(screen.loc.text(Message::BackupReviewTitle)));
		CHECK(all_text(screen).contains(ui::juce_text("Архив.zip")));
		CHECK(all_text(screen).contains(
			ui::localized_file_size(review.archive_byte_count, screen.loc)));
		CHECK(all_text(screen).contains(
			ui::juce_text(screen.loc.text(Message::RecoveryItemsSkipped))
			+ " 19"));
		const auto* compare =
			ui::find_guide_target(screen.content, Target::Review);
		REQUIRE(compare);
		CHECK(compare->getTitle().contains(
			ui::juce_text(screen.loc.text(Message::CatalogHeadingItems))
			+ " 13"));
		CHECK_FALSE(screen.find(Message::ImportBackupButton));
		CHECK_FALSE(screen.find(Message::BackupExportButton));
		CHECK_FALSE(screen.find(Message::BackupLocalFind));
		CHECK_FALSE(screen.find(Message::DiagnosticExportButton));
		CHECK_FALSE(screen.find(Message::ConfirmValidatedBackupReplacement));
		const auto* acknowledge =
			ui::find_guide_target(screen.content, Target::AcknowledgeImport);
		REQUIRE(acknowledge);
		const auto warning_button = acknowledge->getBounds();
		screen.press(Message::AcknowledgeDegradedImport);
		draw(screen);
		const auto* replace =
			ui::find_guide_target(screen.content, Target::Replace);
		REQUIRE(replace);
		CHECK(replace->getY() >= warning_button.getBottom() + 44);
		CHECK_FALSE(warning_button.intersects(
			screen.find(Message::CancelStagedImport)->getBounds()));
		CHECK_FALSE(screen.find(Message::AcknowledgeDegradedImport));
		screen.operation.state = ui::ShellOperationState::Running;
		draw(screen);
		REQUIRE(screen.find(Message::ConfirmValidatedBackupReplacement));
		CHECK_FALSE(screen.find(Message::ConfirmValidatedBackupReplacement)
						->isEnabled());
		CHECK_FALSE(screen.find(Message::CancelStagedImport)->isEnabled());
		screen.operation.state	   = ui::ShellOperationState::Idle;
		screen.session.load_status = Status::Fatal;
		draw(screen);
		CHECK(all_text(screen).contains(juce::String::charToString(0x2014)));
		screen.press(Message::BackupCancelRecovery);
		CHECK(discarded);
	}
}

TEST_CASE(
	"A diagnostic ZIP identifies excluded content separately from unreadable "
	"records",
	"[ui][backup][review]") {
	for (const auto language : {Language::English, Language::Russian}) {
		ScreenHarness screen(language, 290);
		auto& review =
			screen.backup.pending_import_staging.emplace().validation;
		review.load_status			  = Status::Normal;
		review.runtime_files_excluded = true;
		draw(screen);
		const auto message = [&](Message m) {
			return ui::juce_text(screen.loc.text(m));
		};
		CHECK(all_text(screen).contains(
			message(Message::BackupRuntimeFilesExcluded)));
		CHECK_FALSE(all_text(screen).contains(
			message(Message::RecoveryDegradedImportConfirmation)));
		CHECK(screen.find(Message::AcknowledgeDegradedImport));
		CHECK_FALSE(screen.find(Message::ConfirmValidatedBackupReplacement));
		review.load_status = Status::Degraded;
		draw(screen);
		CHECK(all_text(screen).contains(
			message(Message::BackupRuntimeFilesExcluded)));
		CHECK(all_text(screen).contains(
			message(Message::RecoveryDegradedImportConfirmation)));
	}
}

TEST_CASE(
	"Partial import warnings identify each missing list and the settings "
	"fallback",
	"[ui][backup][review]") {
	for (const auto language : {Language::English, Language::Russian}) {
		ScreenHarness screen(language, 270);
		auto& review =
			screen.backup.pending_import_staging.emplace().validation;
		review.load_status = Status::Degraded;
		review.defaults	   = {.settings		  = catalog::SettingsRecovery::Missing,
							  .items_missing  = true,
							  .photos_missing = true};
		draw(screen);
		const auto text = [&](Message m) {
			return ui::juce_text(screen.loc.text(m));
		};
		const auto empty = " " + text(Message::BackupEmptyList);
		CHECK(
			all_text(screen).contains(text(Message::BackupUseDefaultSettings)));
		CHECK(all_text(screen).contains(text(Message::CatalogHeadingItems)
										+ empty));
		CHECK(all_text(screen).contains(text(Message::DeckHeading) + empty));
		CHECK_FALSE(all_text(screen).contains(
			text(Message::CatalogHeadingStorages) + empty));
		CHECK(screen.find(Message::AcknowledgeDegradedImport));
		CHECK_FALSE(screen.find(Message::ConfirmValidatedBackupReplacement));
		review.defaults.settings = catalog::SettingsRecovery::Invalid;
		draw(screen);
		CHECK(all_text(screen).contains(
			text(Message::BackupKeepInvalidSettings)));
		CHECK_FALSE(
			all_text(screen).contains(text(Message::BackupUseDefaultSettings)));
	}
}

TEST_CASE("Startup recovery recommends only actions available for this catalog",
		  "[ui][backup][recovery]") {
	ScreenHarness screen;
	screen.session.load_status = Status::Fatal;
	screen.session.source =
		ui::CatalogSessionStartupSource::StartupCrashSafeMode;
	draw(screen);
	CHECK_FALSE(screen.find(Message::BackupExportButton));
	REQUIRE(screen.find(Message::RetryNormalLaunchButton));
	REQUIRE(screen.find(Message::BackupLocalFind));
	REQUIRE(screen.find(Message::DiagnosticExportButton));
	REQUIRE(screen.find(Message::ImportBackupButton));
	screen.session.source = ui::CatalogSessionStartupSource::LoadFailed;
	screen.session.startup_diagnostics.push_back(
		{.code = "catalog-replacement-interrupted-blocked"});
	draw(screen);
	CHECK_FALSE(screen.find(Message::RetryNormalLaunchButton));
	CHECK(all_text(screen).contains(
		ui::juce_text(screen.loc.text(Message::RecoveryAmbiguous))));
	screen.session.paths.reset();
	draw(screen);
	CHECK_FALSE(screen.find(Message::BackupLocalFind));
	CHECK_FALSE(screen.find(Message::ImportBackupButton));
	CHECK_FALSE(screen.find(Message::DiagnosticExportButton));
	CHECK(all_text(screen).contains(
		ui::juce_text(screen.loc.text(Message::RecoveryNoFolder))));
	screen.session.paths			   = platform::AppPrivatePaths{};
	screen.session.load_status		   = Status::Normal;
	screen.session.startup_diagnostics = {
		{.code = "catalog-replacement-interrupted-restored"}};
	draw(screen);
	CHECK(all_text(screen).contains(
		ui::juce_text(screen.loc.text(Message::RecoveryInterrupted))));
	screen.route.destination = ui::RootDestination::Catalog;
	screen.draw(&ui::ScreenRenderer::build_catalog_content);
	CHECK(screen.find(Message::RecoveryInterruptedLink));
}

TEST_CASE(
	"Earlier catalogs show a bounded page with distinct labels and the "
	"selected copy on review",
	"[ui][backup][local]") {
	for (const auto language : {Language::English, Language::Russian}) {
		ScreenHarness screen(language, 276);
		auto& history = screen.backup.history.emplace();
		std::vector<std::optional<std::size_t>> requests;
		screen.actions.request_local_catalog = [&](auto index) {
			requests.push_back(index);
		};
		draw(screen);
		REQUIRE(ui::find_guide_target(screen.content, Target::EmptyLocal));
		CHECK(screen.find(Message::ImportBackupButton));
		screen.press(Message::BackupLocalRefresh);
		REQUIRE(requests.size() == 1);
		CHECK_FALSE(requests.back());
		for (int i = 1; i <= 5; ++i)
			history.copies.push_back(
				{.group	   = "private-name",
				 .saved_at = core::EpochMilliseconds{1'735'732'800'000}});
		history.copies.push_back(
			{.kind	= catalog::LocalCatalogKind::Interrupted,
			 .group = "private-name"});
		draw(screen);
		CHECK_FALSE(ui::find_guide_target(screen.content, Target::EmptyLocal));
		CHECK_FALSE(screen.find(Message::ImportBackupButton));
		CHECK_FALSE(screen.find(Message::Previous));
		CHECK_FALSE(all_text(screen).contains("private-name"));
		CHECK(all_text(screen).contains("2025-"));
		REQUIRE(screen.children<juce::Button>().size() == 7);
		screen.press(Message::Next);
		draw(screen);
		CHECK(history.page == 1);
		CHECK_FALSE(screen.find(Message::Next));
		CHECK_FALSE(all_text(screen).contains("2025-"));
		REQUIRE(screen.find(Message::Previous));
		auto* entry = dynamic_cast<juce::Button*>(
			ui::find_guide_target(screen.content, Target::LocalCopy));
		REQUIRE(entry);
		const auto title = entry->getTitle();
		CHECK(title.contains(
			ui::juce_text(screen.loc.text(Message::BackupLocalInterrupted))));
		REQUIRE(entry->onClick);
		entry->onClick();
		REQUIRE(requests.size() == 2);
		CHECK(requests.back() == 5);
		history.selection = requests.back();
		screen.backup.pending_import_staging.emplace().validation.load_status =
			Status::Normal;
		draw(screen);
		CHECK(all_text(screen).contains(title));
		CHECK_FALSE(screen.find(Message::BackupLocalRefresh));
		CHECK(ui::find_guide_target(screen.content, Target::Replace));
		screen.backup.close_review();
		draw(screen);
		CHECK(history.page == 1);
		CHECK_FALSE(history.selection);
		screen.press(Message::Previous);
		draw(screen);
		CHECK(history.page == 0);
		screen.operation.state = ui::ShellOperationState::Running;
		draw(screen);
		for (auto* button : screen.children<juce::Button>())
			CHECK_FALSE(button->isEnabled());
	}
}
}	 // namespace
