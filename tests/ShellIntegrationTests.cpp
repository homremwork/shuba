#include "B02TestSupport.hpp"
#include "Localization/EmbeddedCatalog.hpp"
#include "Platform/JpegXlPhotoCodec.hpp"
#include "Platform/LinuxFakes.hpp"
#include "UI/AppShell/Component.hpp"
#include "UI/Guide/GuideOverlay.hpp"
#include "UI/Session/CatalogStartupSession.hpp"
#include "UI/View/Primitives/Palette.hpp"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <string_view>
#include <utility>

namespace {
using namespace shuba;
using Message = localization::MessageId;

struct ShellFixture final {
	juce::ScopedJuceInitialiser_GUI gui;
	core::RandomIdentifierSource identifiers;
	core::ManualClock clock{core::EpochMilliseconds{10000}};
	test_support::b02::FakePathProvider files =
		test_support::b02::FakePathProvider::create_under_system_temp(
			"shuba-guide-" + identifiers.next_stable_identifier().value());
	platform::LinuxFakePathProvider paths{files.root()};
	platform::NoOpAndroidPreviousExitService previous;
	platform::MarkerInternalPhotoCodec codec;
	localization::Localization loc = localization::make_localization(
		localization::Language::English,
		localization::embedded_russian_catalog());
	ui::Component::PlatformServices services{
		.internal_photo_codec		   = codec,
		.path_provider				   = paths,
		.android_previous_exit_service = previous,
		.localization				   = loc,
		.app_version				   = "test",
		.platform_name				   = "host"};

	ui::CatalogSessionState load() {
		return ui::load_catalog_session({paths, identifiers, clock, false});
	}

	[[nodiscard]] std::map<std::string, std::string> snapshot() const {
		std::map<std::string, std::string> result;
		for (const auto& entry :
			 std::filesystem::recursive_directory_iterator(files.root())) {
			if (!entry.is_regular_file())
				continue;
			std::ifstream input(entry.path(), std::ios::binary);
			result.emplace(
				entry.path().string(),
				std::string{std::istreambuf_iterator<char>(input), {}});
		}
		return result;
	}

	void press(juce::Component& parent, Message message) {
		press(parent, ui::juce_text(loc.text(message)));
	}

	void press(juce::Component& parent, const juce::String& text) {
		const auto visit = [&](auto&& self,
							   juce::Component& component) -> juce::Button* {
			for (auto* child : component.getChildren()) {
				if (!child->isVisible())
					continue;
				if (auto* button = dynamic_cast<juce::Button*>(child);
					button && button->getButtonText() == text)
					return button;
				if (auto* match = self(self, *child))
					return match;
			}
			return nullptr;
		};
		CAPTURE(text.toStdString());
		auto* button = visit(visit, parent);
		REQUIRE(button);
		REQUIRE(button->isEnabled());
		const auto action = button->onClick;
		REQUIRE(action);
		action();
	}
};

TEST_CASE(
	"Demo media decodes at the recorded size and a second launch preserves it",
	"[ui][shell][demo][jpeg-xl]") {
	ShellFixture fixture;
	const auto load = [&] {
		return ui::load_catalog_session(
			{fixture.paths, fixture.identifiers, fixture.clock, true});
	};
	auto session = load();
	REQUIRE(session.demo_catalog_seeded);
	REQUIRE(session.paths);
	const auto original = fixture.snapshot();
	platform::JpegXlInternalPhotoCodec decoder;
	platform::ProgressCollector events;
	platform::NeverCancelledToken cancellation;
	const platform::PlatformOperationContext context{
		.operation_id	= fixture.identifiers.next_operation_identifier(),
		.operation_type = platform::ProgressOperationType::PhotoImport};
	std::size_t missing = 0;
	std::size_t ready	= 0;
	for (const auto& entry : session.repository.photos) {
		const auto& photo = entry.record;
		const auto& id	  = photo.id.value();
		CAPTURE(id);
		const auto path =
			session.paths->active_catalog_root
			/ catalog::expected_photo_media_relative_path(photo.id);
		if (id == "photo-broken-cardigan" || id == "photo-sold-coat-missing") {
			CHECK_FALSE(std::filesystem::exists(path));
			++missing;
			continue;
		}
		REQUIRE(std::filesystem::is_regular_file(path));
		CHECK(photo.encoded_bytes == std::filesystem::file_size(path));
		const auto decoded = decoder.decode_internal_photo(
			{.input_path = path}, context, events, cancellation);
		REQUIRE(decoded.succeeded());
		CHECK(photo.width == decoded.value->width);
		CHECK(photo.height == decoded.value->height);
		++ready;
	}
	CHECK(ready == 4);
	CHECK(missing == 2);
	const auto reopened = load();
	CHECK_FALSE(reopened.demo_catalog_seeded);
	CHECK(reopened.demo_catalog_active);
	CHECK(fixture.snapshot() == original);
}

ui::GuideOverlay* active_guide(ui::Component& shell) {
	for (auto* child : shell.getChildren())
		if (auto* guide = dynamic_cast<ui::GuideOverlay*>(child);
			guide && guide->isVisible())
			return guide;
	return nullptr;
}

TEST_CASE(
	"A new catalog gets one automatic tour and every topic is safe to replay "
	"from More",
	"[ui][shell][guide]") {
	ShellFixture fixture;
	{
		auto session = fixture.load();
		REQUIRE(session.initialized_empty_catalog);
		ui::Component shell(std::move(session), fixture.services);
		shell.setSize(360, 680);
		auto* guide = active_guide(shell);
		REQUIRE(guide != nullptr);
		const auto original = fixture.snapshot();
		REQUIRE_FALSE(original.empty());
		const auto count =
			ui::guide_chapter(ui::GuideTopic::Overview).steps.size();
		for (std::size_t step = 0; step < count; ++step) {
			CAPTURE(step);
			CHECK(guide->position()
				  == ui::GuidePosition{ui::GuideTopic::Overview, step});
			CHECK_FALSE(guide->current_layout().example);
			fixture.press(*guide, step + 1 == count ? Message::GuideDone
													: Message::GuideNext);
		}
		CHECK_FALSE(active_guide(shell));
		CHECK(fixture.snapshot() == original);
	}
	auto session = fixture.load();
	CHECK_FALSE(session.initialized_empty_catalog);
	REQUIRE(session.repository.items.empty());
	REQUIRE(session.repository.storages.empty());
	ui::Component shell(std::move(session), fixture.services);
	shell.setSize(320, 568);
	REQUIRE_FALSE(active_guide(shell));
	fixture.press(shell, Message::NavigationMore);
	fixture.press(shell, Message::GuideIndex);
	auto* guide = active_guide(shell);
	REQUIRE(guide != nullptr);
	REQUIRE(guide->showing_index());
	const auto original = fixture.snapshot();
	for (const auto& chapter : ui::guide_chapters()) {
		CAPTURE(fixture.loc.text(chapter.title));
		fixture.press(*guide, chapter.title);
		CHECK(guide->position() == ui::GuidePosition{chapter.topic, 0});
		for (std::size_t step = 1; step < chapter.steps.size(); ++step)
			fixture.press(*guide, Message::GuideNext);
		CHECK(guide->position().step == chapter.steps.size() - 1);
		fixture.press(*guide, Message::GuideIndex);
	}
	REQUIRE(shell.handle_system_back());
	CHECK_FALSE(guide->showing_index());
	REQUIRE(shell.handle_system_back());
	CHECK_FALSE(active_guide(shell));
	CHECK(fixture.snapshot() == original);
}

TEST_CASE(
	"Back closes contextual help before it can cancel an edit or leave a "
	"filter panel",
	"[ui][shell][guide]") {
	ShellFixture fixture;
	ui::Component shell(fixture.load(), fixture.services);
	shell.setSize(360, 680);
	REQUIRE(shell.handle_system_back());
	fixture.press(shell, Message::Filters);
	fixture.press(shell, Message::GuideOpen);
	REQUIRE(active_guide(shell) != nullptr);
	CHECK(active_guide(shell)->position().topic == ui::GuideTopic::Find);
	REQUIRE(shell.handle_system_back());
	CHECK_FALSE(active_guide(shell));
	fixture.press(shell, Message::Close);
	fixture.press(shell, Message::NavigationAdd);
	fixture.press(shell, Message::TitleAddItem);
	auto* field = ui::find_guide_target(shell, ui::GuideTarget::Name);
	REQUIRE(field);
	juce::Component* editor = nullptr;
	for (auto* control : field->getChildren())
		if (dynamic_cast<juce::TextEditor*>(control))
			editor = control;
	auto* name = dynamic_cast<juce::TextEditor*>(editor);
	REQUIRE(name);
	name->setText("My unsaved jacket", false);
	fixture.press(shell, Message::GuideOpen);
	REQUIRE(active_guide(shell) != nullptr);
	CHECK(active_guide(shell)->position().topic == ui::GuideTopic::NewItem);
	shell.setSize(670, 330);
	shell.handle_application_suspended();
	shell.handle_application_resumed();
	REQUIRE(active_guide(shell) != nullptr);
	REQUIRE(shell.handle_system_back());
	CHECK_FALSE(active_guide(shell));
	REQUIRE(shell.handle_system_back());
	shell.setSize(360, 680);
	fixture.press(shell, Message::GuideOpen);
	auto* review = active_guide(shell);
	REQUIRE(review);
	CHECK(review->position() == ui::guide_entry(ui::GuidePage::Discard));
	CHECK_FALSE(review->current_layout().example);
	fixture.press(*review, Message::GuideNext);
	CHECK_FALSE(review->current_layout().example);
	REQUIRE(shell.handle_system_back());
	CHECK_FALSE(active_guide(shell));
	fixture.press(shell, Message::FormsContinue);
	CHECK(name->getText() == "My unsaved jacket");
}

TEST_CASE("Back closes tag help, then keeps the rows without leaving the form",
		  "[ui][shell][guide][tags]") {
	for (const auto kind : {Message::TitleAddItem, Message::TitleAddStorage}) {
		ShellFixture fixture;
		ui::Component shell(fixture.load(), fixture.services);
		shell.setSize(360, 680);
		REQUIRE(shell.handle_system_back());
		const auto before = fixture.snapshot();
		fixture.press(shell, Message::NavigationAdd);
		fixture.press(shell, kind);
		fixture.press(shell, Message::FormsTagsAddRow);
		fixture.press(shell, Message::FormsTagsAddRow);
		fixture.press(shell, Message::FormsTagsClearAll);
		const auto can_save = [&] {
			auto* save = ui::find_guide_target(shell, ui::GuideTarget::Save);
			REQUIRE(save);
			return save->isEnabled();
		};
		CHECK_FALSE(can_save());
		fixture.press(shell, Message::GuideOpen);
		auto* guide = active_guide(shell);
		REQUIRE(guide);
		CHECK(guide->position() == ui::guide_entry(ui::GuidePage::ClearTags));
		CHECK_FALSE(guide->current_layout().example);
		REQUIRE(shell.handle_system_back());
		CHECK_FALSE(active_guide(shell));
		CHECK_FALSE(can_save());
		REQUIRE(ui::find_guide_target(shell, ui::GuideTarget::KeepTags));
		REQUIRE(shell.handle_system_back());
		CHECK(can_save());
		CHECK_FALSE(ui::find_guide_target(shell, ui::GuideTarget::KeepTags));
		fixture.press(shell, Message::FormsTagsClearAll);
		fixture.press(shell, Message::FormsTagKeep);
		CHECK(can_save());
		CHECK(ui::find_guide_target(shell, ui::GuideTarget::ClearTags));
		CHECK(fixture.snapshot() == before);
	}
}

using Target = ui::GuideTarget;
namespace fs = std::filesystem;

void wait_for_control(ui::Component& shell, Target target) {
	auto ready = [&] {
		auto* control = ui::find_guide_target(shell, target);
		return control && control->isVisible() && control->isEnabled();
	};
	for (int i = 0; i < 500 && !ready(); ++i)
		REQUIRE(juce::MessageManager::getInstance()->runDispatchLoopUntil(5));
	CAPTURE(static_cast<int>(target));
	REQUIRE(ready());
}

bool has_title(juce::Component& parent, const juce::String& text) {
	for (auto* child : parent.getChildren())
		if (child->isVisible()
			&& (child->getTitle() == text || has_title(*child, text)))
			return true;
	return false;
}

juce::TextEditor& guided_input(ui::Component& shell, Target target,
							   int index = 0) {
	CAPTURE(static_cast<int>(target), index);
	auto* field = ui::find_guide_target(shell, target);
	REQUIRE(field);
	for (auto* child : field->getChildren()) {
		auto* editor = dynamic_cast<juce::TextEditor*>(child);
		if (editor && index-- == 0)
			return *editor;
	}
	FAIL("Missing editor in the highlighted row");
}

void check_form_help(ShellFixture& fixture, ui::Component& shell,
					 ui::GuidePage page) {
	REQUIRE_FALSE(active_guide(shell));
	fixture.press(shell, Message::GuideOpen);
	auto* guide = active_guide(shell);
	REQUIRE(guide);
	const auto expected = ui::guide_entry(page);
	CHECK(guide->position() == expected);
	CHECK_FALSE(guide->current_layout().example);
	const auto target =
		ui::guide_chapter(expected.topic).steps[expected.step].target;
	auto* actual = ui::find_guide_target(shell, target);
	REQUIRE(actual);
	const auto area = guide->getLocalArea(actual, actual->getLocalBounds());
	CHECK(guide->current_layout().highlight.intersects(area));
	if (page == ui::GuidePage::OptionalWarning
		|| page == ui::GuidePage::InvalidDate) {
		fixture.press(*guide, Message::GuideLocate);
		CHECK(ui::find_guide_target(shell, target) == actual);
	} else {
		REQUIRE(shell.handle_system_back());
	}
	REQUIRE_FALSE(active_guide(shell));
}

TEST_CASE(
	"Storage search keeps its own draft, live count, guidance, and Back "
	"behavior",
	"[ui][shell][storage][filters]") {
	ShellFixture fixture;
	auto session  = fixture.load();
	const auto id = [](std::string value) {
		return core::StableIdentifier::try_create_file_safe(std::move(value))
			.value();
	};
	session.repository = catalog::build_catalog_repository(
		{.storages = {{.record = {.id			= id("home"),
								  .display_name = "Home",
								  .storage_type = "Room"}},
					  {.record = {.id				 = id("red"),
								  .display_name		 = "Red crate",
								  .storage_type		 = "Box",
								  .parent_storage_id = id("home")}},
					  {.record = {.id				 = id("blue"),
								  .display_name		 = "Blue crate",
								  .storage_type		 = "Box",
								  .parent_storage_id = id("red")}},
					  {.record = {.id				 = id("door"),
								  .display_name		 = "Hall closet",
								  .storage_type		 = "Closet",
								  .parent_storage_id = id("home")}}}});
	session.search_index = catalog::build_search_index(session.repository);
	ui::Component shell(std::move(session), fixture.services);
	shell.setSize(360, 680);
	const auto original		= fixture.snapshot();
	const auto press_choice = [&](Target target, const juce::String& text) {
		auto* group = ui::find_guide_target(shell, target);
		REQUIRE(group);
		for (auto* child : group->getChildren()) {
			auto* button = dynamic_cast<juce::Button*>(child);
			if (!button || button->getButtonText() != text)
				continue;
			const auto handler = button->onClick;
			REQUIRE(handler);
			handler();
			return;
		}
		FAIL("Missing storage filter option");
	};
	const auto count = [&](std::uint64_t total) {
		CAPTURE(total);
		CHECK(has_title(shell, ui::juce_text(fixture.loc.result_count(total))));
	};
	const auto search = [&]() -> juce::TextEditor& {
		auto* editor = dynamic_cast<juce::TextEditor*>(
			ui::find_guide_target(shell, Target::Search));
		REQUIRE(editor);
		return *editor;
	};
	fixture.press(shell, Message::NavigationStorages);
	check_form_help(fixture, shell, ui::GuidePage::Storages);
	search().setText("crate", false);
	fixture.press(shell, Message::Filters);
	CHECK_FALSE(ui::find_guide_target(shell, Target::Search));
	count(2);
	check_form_help(fixture, shell, ui::GuidePage::StorageFilters);
	press_choice(Target::StorageParents, "Home");
	count(1);
	press_choice(Target::StorageTypes, "Room");
	count(0);
	fixture.press(shell, Message::GuideOpen);
	REQUIRE(active_guide(shell));
	REQUIRE(shell.handle_system_back());
	count(0);
	REQUIRE(shell.handle_system_back());
	CHECK(search().getText() == "crate");
	CHECK_FALSE(ui::find_guide_target(shell, Target::ResetSearch));
	fixture.press(shell, Message::Filters);
	count(2);
	press_choice(Target::StorageParents, "Home");
	press_choice(Target::StorageTypes, "Room");
	count(0);
	fixture.press(shell, Message::ApplyFilters);
	CHECK(ui::find_guide_target(shell, Target::ResetSearch));
	fixture.press(shell, Message::GuideOpen);
	auto* help = active_guide(shell);
	REQUIRE(help);
	const auto position = help->position();
	CHECK(position.topic == ui::GuideTopic::StorageFind);
	CHECK(ui::guide_chapter(position.topic).steps[position.step].target
		  == Target::ResetSearch);
	CHECK_FALSE(help->current_layout().example);
	REQUIRE(shell.handle_system_back());
	fixture.press(shell, Message::Filters);
	fixture.press(shell, Message::ClearFilters);
	count(2);
	fixture.press(shell, Message::Close);
	CHECK(ui::find_guide_target(shell, Target::ResetSearch));
	fixture.press(shell, Message::NavigationCatalog);
	CHECK(search().isEmpty());
	CHECK_FALSE(ui::find_guide_target(shell, Target::ResetSearch));
	fixture.press(shell, Message::NavigationStorages);
	CHECK(search().getText() == "crate");
	fixture.press(shell, Message::CatalogResetSearch);
	CHECK(search().isEmpty());
	CHECK_FALSE(ui::find_guide_target(shell, Target::ResetSearch));
	fixture.press(shell, Message::Filters);
	count(4);
	press_choice(Target::StorageParents, "Home");
	count(2);
	fixture.press(shell, Message::ApplyFilters);
	fixture.press(shell, Message::GuideOpen);
	help = active_guide(shell);
	REQUIRE(help);
	const auto current = help->position();
	CHECK(ui::guide_chapter(current.topic).steps[current.step].target
		  == Target::AppliedFilters);
	CHECK_FALSE(help->current_layout().example);
	fixture.press(*help, Message::GuideLocate);
	REQUIRE_FALSE(active_guide(shell));
	press_choice(Target::AppliedFilters, "Home");
	CHECK_FALSE(ui::find_guide_target(shell, Target::AppliedFilters));
	fixture.press(shell, Message::Filters);
	count(4);
	CHECK(fixture.snapshot() == original);
}

TEST_CASE(
	"Help follows required fields, prices and warnings until a new item saves",
	"[ui][shell][guide][validation]") {
	using Page = ui::GuidePage;
	ShellFixture fixture;
	ui::Component shell(fixture.load(), fixture.services);
	shell.setSize(360, 680);
	REQUIRE(shell.handle_system_back());
	const auto before = fixture.snapshot();
	fixture.press(shell, Message::NavigationAdd);
	fixture.press(shell, Message::TitleAddItem);
	const auto save = [&] { fixture.press(shell, Message::SaveItem); };
	save();
	check_form_help(fixture, shell, Page::MissingName);
	guided_input(shell, Target::Name).setText("New coat", false);
	save();
	check_form_help(fixture, shell, Page::MissingClass);
	guided_input(shell, Target::Classification).setText("Outerwear", false);
	fixture.press(shell, Message::FormsListingExpand);
	guided_input(shell, Target::ListedDate).setText("2026-02-30", false);
	save();
	check_form_help(fixture, shell, Page::InvalidDate);
	auto& date = guided_input(shell, Target::FinanceError);
	CHECK(date.getText() == "2026-02-30");
	date.setText("2026-02-28", false);
	guided_input(shell, Target::AskingPrice).setText("85", false);
	save();
	check_form_help(fixture, shell, Page::CurrencyError);
	guided_input(shell, Target::FinanceError, 1).setText("USD", false);
	guided_input(shell, Target::FinanceError).setText("85,2.0", false);
	save();
	check_form_help(fixture, shell, Page::AmountError);
	guided_input(shell, Target::FinanceError).setText("85,21", false);
	save();
	check_form_help(fixture, shell, Page::OptionalWarning);
	CHECK(fixture.snapshot() == before);
	fixture.press(shell, Message::FormsSaveAnyway);
	const auto loaded = fixture.load();
	REQUIRE(loaded.repository.items.size() == 1);
	const auto& record = loaded.repository.items.front().record;
	CHECK(record.display_name == "New coat");
	CHECK(record.category == "Outerwear");
	CHECK(record.listing.listed_on == domain::BusinessDate{"2026-02-28"});
	REQUIRE(record.listing.price);
	CHECK(record.listing.price->currency == "USD");
	CHECK(record.listing.price->units == 8521);
	CHECK(record.listing.price->scale == 2);
}

TEST_CASE(
	"Storage help uses the live type and missing tag controls and keeps edits",
	"[ui][shell][guide][validation]") {
	using Page = ui::GuidePage;
	ShellFixture fixture;
	ui::Component shell(fixture.load(), fixture.services);
	shell.setSize(320, 568);
	REQUIRE(shell.handle_system_back());
	const auto before = fixture.snapshot();
	fixture.press(shell, Message::NavigationAdd);
	fixture.press(shell, Message::TitleAddStorage);
	fixture.press(shell, Message::SaveStorage);
	check_form_help(fixture, shell, Page::MissingName);
	guided_input(shell, Target::Name).setText("Hall", false);
	fixture.press(shell, Message::SaveStorage);
	check_form_help(fixture, shell, Page::MissingClass);
	guided_input(shell, Target::Classification).setText("Room", false);
	fixture.press(shell, Message::FormsTagsAddRow);
	fixture.press(shell, Message::SaveStorage);
	check_form_help(fixture, shell, Page::MissingTag);
	auto& editor = guided_input(shell, Target::TagError);
	editor.setText("Floor", false);
	editor.onTextChange();
	CHECK(fixture.snapshot() == before);
	fixture.press(shell, Message::SaveStorage);
	const auto loaded = fixture.load();
	REQUIRE(loaded.repository.storages.size() == 1);
	const auto& record = loaded.repository.storages.front().record;
	CHECK(record.display_name == "Hall");
	REQUIRE(record.tags.size() == 1);
	CHECK(record.tags.front().key == "Floor");
}

TEST_CASE("Only the picker opened by the current draft can update it",
		  "[ui][shell][photo][picker]") {
	struct DeferredPhotos final : platform::PhotoSelectionService {
		std::vector<platform::PhotoSelectionCompletion> callbacks;
		core::OperationResult request_photo_selection(
			const platform::PhotoSelectionRequest&,
			platform::PhotoSelectionCompletion completion) override {
			callbacks.push_back(std::move(completion));
			return core::OperationResult::success();
		}
	} picker;
	ShellFixture fixture;
	fixture.services.photo_selection = &picker;
	const auto original				 = fixture.load();
	const auto before				 = fixture.snapshot();
	const auto cancelled			 = platform::platform_value_user_cancelled<
					std::vector<platform::ContentSourceDescriptor>>();
	const auto notice =
		ui::juce_text(fixture.loc.text(Message::PhotosSelectionCancelled));
	{
		ui::Component shell(original, fixture.services);
		shell.setSize(360, 640);
		REQUIRE(shell.handle_system_back());
		fixture.press(shell, Message::NavigationAdd);
		fixture.press(shell, Message::AddWithPhotos);
		REQUIRE(picker.callbacks.size() == 1);
		REQUIRE(shell.handle_system_back());
		fixture.press(shell, Message::AddWithPhotos);
		REQUIRE(picker.callbacks.size() == 2);
		shell.handle_application_suspended();
		shell.handle_application_resumed();
		shell.setSize(640, 360);
		picker.callbacks.front()(cancelled);
		CHECK_FALSE(has_title(shell, notice));
		picker.callbacks.back()(cancelled);
		CHECK(has_title(shell, notice));
		fixture.press(shell, Message::PhotoAdd);
		REQUIRE(picker.callbacks.size() == 3);
		REQUIRE(shell.handle_system_back());
		fixture.press(shell, Message::TitleAddItem);
		picker.callbacks.back()(cancelled);
		CHECK_FALSE(has_title(shell, notice));
		fixture.press(shell, Message::PhotoAdd);
		REQUIRE(picker.callbacks.size() == 4);
	}
	picker.callbacks.back()(cancelled);
	CHECK(fixture.snapshot() == before);
}

TEST_CASE("JPEG exports use the active catalog quality after reload",
		  "[ui][shell][settings][jpeg-xl]") {
	ShellFixture fixture;
	platform::LinuxFakeDocumentExportService exports;
	platform::JpegXlInternalPhotoCodec decoder;
	auto session = ui::load_catalog_session(
		{fixture.paths, fixture.identifiers, fixture.clock, true});
	REQUIRE(session.demo_catalog_seeded);
	const auto root = session.paths->active_catalog_root;
	std::ofstream{root / "settings.json"} << R"({"jpegExport":{"quality":24}})";
	session = ui::reload_catalog_session(std::move(session));
	REQUIRE(session.ready_for_browsing());
	const auto output	= fixture.files.root() / "export.jpg";
	const auto expected = fixture.files.root() / "expected.jpg";
	platform::ProgressCollector events;
	platform::NeverCancelledToken cancellation;
	const platform::PlatformOperationContext context{
		.operation_id	= fixture.identifiers.next_operation_identifier(),
		.operation_type = platform::ProgressOperationType::JpegExport};
	const auto photo =
		core::StableIdentifier::try_create_file_safe("photo-red-dress-main")
			.value();
	const auto decoded = decoder.decode_internal_photo(
		{.input_path =
			 root / catalog::expected_photo_media_relative_path(photo)},
		context, events, cancellation);
	REQUIRE(decoded.succeeded());
	platform::JuceJpegExportService jpeg;
	REQUIRE(jpeg.write_jpeg({.pixels	  = *decoded.value,
							 .output_path = expected,
							 .quality	  = 24},
							context, events, cancellation)
				.succeeded());
	exports.script_export_destination_success(
		platform::make_local_file_destination(output));
	ui::Component shell(std::move(session),
						{.internal_photo_codec			= decoder,
						 .path_provider					= fixture.paths,
						 .android_previous_exit_service = fixture.previous,
						 .localization					= fixture.loc,
						 .app_version					= "test",
						 .platform_name					= "host",
						 .document_export				= &exports});
	shell.setSize(360, 680);
	fixture.press(shell, ui::juce_text("Red linen dress / Красное платье"));
	wait_for_control(shell, Target::Carousel);
	auto* carousel = dynamic_cast<juce::Button*>(
		ui::find_guide_target(shell, Target::Carousel));
	REQUIRE(carousel);
	const auto open = carousel->onClick;
	REQUIRE(open);
	open();
	wait_for_control(shell, Target::PhotoExport);
	fixture.press(shell, Message::DetailsExportPhoto);
	wait_for_control(shell, Target::PhotoExport);
	const auto snapshot = fixture.snapshot();
	REQUIRE(snapshot.contains(output.string()));
	REQUIRE(snapshot.contains(expected.string()));
	CHECK(snapshot.at(output.string()).size()
		  == snapshot.at(expected.string()).size());
	CHECK((snapshot.at(output.string()) == snapshot.at(expected.string())));
}

TEST_CASE(
	"Settings explain invalid fields and preserve edits until an explicit "
	"decision",
	"[ui][shell][settings][guide]") {
	ShellFixture fixture;
	ui::Component shell(fixture.load(), fixture.services);
	shell.setSize(320, 568);
	REQUIRE(shell.handle_system_back());
	fixture.press(shell, Message::NavigationMore);
	const auto original = fixture.snapshot();
	fixture.press(shell, Message::SettingsTitle);
	auto& currency = guided_input(shell, Target::SuggestedCurrency);
	auto& quality  = guided_input(shell, Target::ExportQuality);
	CHECK(currency.getText() == "BYN");
	CHECK(quality.getText() == "90");
	check_form_help(fixture, shell, ui::GuidePage::Settings);
	currency.setText(" ", false);
	quality.setText("105", false);
	fixture.press(shell, Message::SettingsSave);
	CHECK(currency.getDescription()
		  == ui::juce_text(fixture.loc.text(Message::SettingsCurrencyError)));
	check_form_help(fixture, shell, ui::GuidePage::Settings);
	currency.setText("EUR", false);
	fixture.press(shell, Message::SettingsSave);
	CHECK(quality.getDescription()
		  == ui::juce_text(fixture.loc.text(Message::SettingsQualityError)));
	check_form_help(fixture, shell, ui::GuidePage::Quality);
	shell.setSize(620, 320);
	fixture.press(shell, juce::String{"70%"});
	CHECK(quality.getText() == "70");
	CHECK(currency.getText() == "EUR");
	shell.setSize(320, 568);
	REQUIRE(shell.handle_system_back());
	REQUIRE(ui::find_guide_target(shell, Target::ContinueDraft));
	check_form_help(fixture, shell, ui::GuidePage::SettingsDiscard);
	REQUIRE(shell.handle_system_back());
	CHECK_FALSE(ui::find_guide_target(shell, Target::ContinueDraft));
	CHECK(quality.getText() == "70");
	CHECK(currency.getText() == "EUR");
	CHECK(fixture.snapshot() == original);

	SECTION("discarding does not create even a previous metadata copy") {
		fixture.press(shell, Message::Cancel);
		fixture.press(shell, Message::FormsDiscard);
		CHECK(fixture.snapshot() == original);
		fixture.press(shell, Message::SettingsTitle);
		CHECK(quality.getText() == "90");
		CHECK(currency.getText() == "BYN");
		REQUIRE(shell.handle_system_back());
		CHECK(ui::find_guide_target(shell, Target::Settings));
	}
	SECTION("a changed file blocks replacement without losing either edit") {
		const auto root = fixture.files.active_catalog_root();
		std::ofstream{root / "settings.json"} << R"({"defaultCurrency":"CHF"})";
		const auto changed = fixture.snapshot();
		fixture.press(shell, Message::SettingsSave);
		wait_for_control(shell, Target::Save);
		CHECK(has_title(
			shell, ui::juce_text(fixture.loc.text(Message::SettingsConflict))));
		CHECK(quality.getText() == "70");
		CHECK(currency.getText() == "EUR");
		CHECK(fixture.snapshot() == changed);
	}
	SECTION("saving changes future shortcuts and resetting still needs Save") {
		fixture.press(shell, Message::SettingsSave);
		wait_for_control(shell, Target::Settings);
		CHECK(has_title(
			shell, ui::juce_text(fixture.loc.text(Message::SettingsSaved))));
		auto stored = fixture.load();
		CHECK(stored.settings.default_currency == "EUR");
		CHECK(stored.settings.jpeg_export.quality == 70);
		const auto saved = fixture.snapshot();
		fixture.press(shell, Message::SettingsTitle);
		CHECK(quality.getText() == "70");
		CHECK(currency.getText() == "EUR");
		fixture.press(shell, Message::SettingsReset);
		CHECK(quality.getText() == "90");
		CHECK(currency.getText() == "BYN");
		REQUIRE(shell.handle_system_back());
		fixture.press(shell, Message::FormsDiscard);
		CHECK(fixture.snapshot() == saved);
		fixture.press(shell, Message::NavigationAdd);
		fixture.press(shell, Message::TitleAddItem);
		guided_input(shell, Target::Name).setText("New coat", false);
		guided_input(shell, Target::Classification).setText("Outerwear", false);
		fixture.press(shell, Message::FormsListingExpand);
		auto& amount = guided_input(shell, Target::AskingPrice);
		auto& unit	 = guided_input(shell, Target::AskingPrice, 1);
		CHECK_FALSE(ui::find_guide_target(shell, Target::CurrencyShortcut));
		amount.setText("85");
		wait_for_control(shell, Target::CurrencyShortcut);
		REQUIRE(unit.isEmpty());
		auto* shortcut = dynamic_cast<juce::Button*>(
			ui::find_guide_target(shell, Target::CurrencyShortcut));
		REQUIRE(shortcut);
		CHECK(shortcut->getTitle()
			  == ui::juce_text(fixture.loc.currency_shortcut("EUR")));
		const auto use = shortcut->onClick;
		REQUIRE(use);
		unit.setText("GBP", false);
		use();
		CHECK(unit.getText() == "GBP");
		unit.setText("", false);
		use();
		CHECK(unit.getText() == "EUR");
		CHECK_FALSE(ui::find_guide_target(shell, Target::CurrencyShortcut));
		fixture.press(shell, Message::SaveItem);
		fixture.press(shell, Message::FormsSaveAnyway);
		stored = fixture.load();
		REQUIRE(stored.repository.items.size() == 1);
		const auto& price =
			stored.repository.items.front().record.listing.price;
		REQUIRE(price);
		CHECK(price->currency == "EUR");
		CHECK(price->units == 85);
		CHECK(stored.settings.jpeg_export.quality == 70);
	}
}

void press_copy(ui::Component& shell) {
	auto* button = dynamic_cast<juce::Button*>(
		ui::find_guide_target(shell, Target::LocalCopy));
	REQUIRE(button);
	REQUIRE(button->isEnabled());
	const auto action = button->onClick;
	REQUIRE(action);
	action();
}

fs::path backup_for(ShellFixture& fixture,
					const ui::CatalogSessionState& session, bool incomplete,
					std::string_view omit = {}) {
	const auto destination = fixture.files.root() / "original.zip";
	if (incomplete)
		std::ofstream{session.paths->active_catalog_root / "data/items.jsonl"}
			<< "{incomplete\n";
	platform::ZipArchiveBuildRequest request{.output_path = destination};
	for (const auto* name :
		 {"manifest.json", "settings.json", "data/items.jsonl",
		  "data/storages.jsonl", "data/photos.jsonl"}) {
		if (omit == name)
			continue;
		request.entries.push_back(
			{session.paths->active_catalog_root / name, name});
	}
	platform::JuceZipArchiveService zip;
	platform::NeverCancelledToken token;
	platform::ProgressCollector events;
	REQUIRE(
		zip.build_zip_archive(
			   request,
			   {.operation_id = fixture.identifiers.next_operation_identifier(),
				.operation_type =
					platform::ProgressOperationType::BackupExport},
			   events, token)
			.succeeded());
	return destination;
}

TEST_CASE(
	"The shell exports and reviews a real ZIP and Back discards only the "
	"private review",
	"[ui][shell][backup]") {
	ShellFixture fixture;
	platform::LinuxFakeDocumentImportService imports;
	platform::LinuxFakeDocumentExportService exports;
	fixture.services.document_import = &imports;
	fixture.services.document_export = &exports;
	auto original					 = fixture.load();
	const auto output				 = fixture.files.root() / "my-backup.zip";
	exports.script_export_destination_success(
		platform::make_local_file_destination(output));
	ui::Component shell(original, fixture.services);
	shell.setSize(320, 568);
	REQUIRE(shell.handle_system_back());
	fixture.press(shell, Message::NavigationMore);
	fixture.press(shell, Message::MoreOpenRecovery);
	fixture.press(shell, Message::BackupExportButton);
	wait_for_control(shell, Target::Export);
	REQUIRE(fs::is_regular_file(output));
	CHECK(has_title(shell, ui::juce_text(fixture.loc.text(
							   Message::BackupZipExportCompleted))));
	const auto before = fixture.snapshot();
	imports.script_import_success(platform::make_local_file_source(output));
	fixture.press(shell, Message::ImportBackupButton);
	wait_for_control(shell, Target::Replace);
	CHECK_FALSE(ui::find_guide_target(shell, Target::Export));
	CHECK_FALSE(ui::find_guide_target(shell, Target::Import));
	const auto staged = fixture.snapshot();
	REQUIRE(staged.size() > before.size());
	fixture.press(shell, Message::GuideOpen);
	REQUIRE(active_guide(shell));
	CHECK(active_guide(shell)->position().topic == ui::GuideTopic::Backup);
	CHECK_FALSE(active_guide(shell)->current_layout().example);
	REQUIRE(shell.handle_system_back());
	CHECK_FALSE(active_guide(shell));
	CHECK(fixture.snapshot() == staged);
	REQUIRE(ui::find_guide_target(shell, Target::Review));
	REQUIRE(shell.handle_system_back());
	wait_for_control(shell, Target::Import);
	CHECK(fixture.snapshot() == before);
	CHECK(has_title(shell, ui::juce_text(fixture.loc.text(
							   Message::ValidatedStagedImportCleared))));
	REQUIRE(shell.handle_system_back());
	CHECK_FALSE(has_title(shell, ui::juce_text(fixture.loc.text(
									 Message::ValidatedStagedImportCleared))));
	CHECK(ui::find_guide_target(shell, Target::Recovery));
}

TEST_CASE(
	"A user can compare the catalog replaced by a ZIP, go back and restore it "
	"from the device",
	"[ui][shell][backup][local]") {
	ShellFixture fixture;
	ShellFixture second;
	auto original = fixture.load();
	auto source	  = second.load();
	REQUIRE(source.catalog_id != original.catalog_id);
	const auto archive = backup_for(second, source, false);
	platform::LinuxFakeDocumentImportService imports;
	imports.script_import_success(platform::make_local_file_source(archive));
	fixture.services.document_import = &imports;
	ui::Component shell(original, fixture.services);
	shell.setSize(360, 640);
	REQUIRE(shell.handle_system_back());
	fixture.press(shell, Message::NavigationMore);
	fixture.press(shell, Message::MoreOpenRecovery);
	const auto before = fixture.snapshot();
	fixture.press(shell, Message::BackupLocalFind);
	wait_for_control(shell, Target::EmptyLocal);
	CHECK_FALSE(ui::find_guide_target(shell, Target::Import));
	fixture.press(shell, Message::GuideOpen);
	REQUIRE(active_guide(shell));
	CHECK_FALSE(active_guide(shell)->current_layout().example);
	CHECK(active_guide(shell)->position().topic == ui::GuideTopic::Earlier);
	REQUIRE(shell.handle_system_back());
	REQUIRE(shell.handle_system_back());
	CHECK(before == fixture.snapshot());
	fixture.press(shell, Message::BackupLocalFind);
	wait_for_control(shell, Target::EmptyLocal);
	fixture.press(shell, Message::ImportBackupButton);
	wait_for_control(shell, Target::Replace);
	fixture.press(shell, Message::ConfirmValidatedBackupReplacement);
	wait_for_control(shell, Target::FindLocal);
	CHECK(fixture.load().catalog_id == source.catalog_id);
	const auto after = fixture.snapshot();
	fixture.press(shell, Message::BackupLocalFind);
	wait_for_control(shell, Target::LocalCopy);
	press_copy(shell);
	wait_for_control(shell, Target::Replace);
	fixture.press(shell, Message::GuideOpen);
	REQUIRE(active_guide(shell));
	CHECK_FALSE(active_guide(shell)->current_layout().example);
	CHECK(active_guide(shell)->position().topic == ui::GuideTopic::Earlier);
	REQUIRE(shell.handle_system_back());
	REQUIRE(shell.handle_system_back());
	wait_for_control(shell, Target::LocalCopy);
	CHECK(after == fixture.snapshot());
	press_copy(shell);
	wait_for_control(shell, Target::Replace);
	fixture.press(shell, Message::ConfirmValidatedBackupReplacement);
	wait_for_control(shell, Target::FindLocal);
	CHECK(fixture.load().catalog_id == original.catalog_id);
	CHECK_FALSE(ui::find_guide_target(shell, Target::LocalCopy));
	REQUIRE(fs::is_regular_file(archive));
}

TEST_CASE(
	"Replacing after the staged catalog changed closes the review and keeps "
	"the original",
	"[ui][shell][backup][local]") {
	ShellFixture fixture;
	ShellFixture second;
	auto original	   = fixture.load();
	auto source		   = second.load();
	const auto archive = backup_for(second, source, false);
	platform::LinuxFakeDocumentImportService imports;
	imports.script_import_success(platform::make_local_file_source(archive));
	fixture.services.document_import = &imports;
	ui::Component shell(original, fixture.services);
	shell.setSize(340, 620);
	REQUIRE(shell.handle_system_back());
	fixture.press(shell, Message::NavigationMore);
	fixture.press(shell, Message::MoreOpenRecovery);
	const auto before = fixture.snapshot();
	fixture.press(shell, Message::ImportBackupButton);
	wait_for_control(shell, Target::Replace);
	const auto parent = original.paths->operation_tmp_root / "import-staging";
	auto it			  = fs::directory_iterator(parent);
	REQUIRE(it != fs::directory_iterator{});
	// A second valid manifest with the same counts must not consume
	// confirmation for a different catalog.
	fs::copy_file(original.paths->active_catalog_root / "manifest.json",
				  it->path() / "manifest.json",
				  fs::copy_options::overwrite_existing);
	fixture.press(shell, Message::ConfirmValidatedBackupReplacement);
	wait_for_control(shell, Target::Import);
	CHECK(has_title(
		shell, ui::juce_text(fixture.loc.text(Message::BackupReviewChanged))));
	CHECK(before == fixture.snapshot());
	CHECK(fixture.load().catalog_id == original.catalog_id);
}

TEST_CASE(
	"Restoring an incomplete ZIP shows the defaults and can be reopened after "
	"the shell closes",
	"[ui][backup][shell][partial]") {
	ShellFixture fixture;
	ShellFixture second;
	auto original = fixture.load();
	auto incoming = second.load();
	std::ofstream{incoming.paths->active_catalog_root / "settings.json"}
		<< "{damaged";
	const auto archive =
		backup_for(second, incoming, false, "data/storages.jsonl");
	const auto untouched = second.snapshot();
	platform::LinuxFakeDocumentImportService imports;
	imports.script_import_success(platform::make_local_file_source(archive));
	fixture.services.document_import = &imports;
	{
		ui::Component shell(original, fixture.services);
		shell.setSize(320, 568);
		REQUIRE(shell.handle_system_back());
		fixture.press(shell, Message::NavigationMore);
		fixture.press(shell, Message::MoreOpenRecovery);
		fixture.press(shell, Message::ImportBackupButton);
		wait_for_control(shell, Target::AcknowledgeImport);
		CHECK(has_title(shell, ui::juce_text(fixture.loc.text(
								   Message::BackupKeepInvalidSettings))));
		CHECK_FALSE(ui::find_guide_target(shell, Target::Replace));
		fixture.press(shell, Message::AcknowledgeDegradedImport);
		fixture.press(shell, Message::ConfirmValidatedBackupReplacement);
		wait_for_control(shell, Target::Import);
		CHECK(has_title(shell, ui::juce_text(fixture.loc.text(
								   Message::BackupRestoredEmptyLists))));
	}
	const auto restored = fixture.load();
	REQUIRE(restored.ready_for_browsing());
	CHECK(restored.catalog_id == incoming.catalog_id);
	CHECK(fs::is_regular_file(restored.paths->active_catalog_root
							  / "recovery/quarantine/settings.invalid.json"));
	CHECK(second.snapshot() == untouched);
}

TEST_CASE(
	"Restoring an empty ZIP or local copy over saved records takes a separate "
	"acknowledgement",
	"[ui][shell][backup][empty-copy]") {
	ShellFixture fixture;
	ShellFixture second;
	auto original = fixture.load();
	auto source	  = second.load();
	REQUIRE(source.catalog_id != original.catalog_id);
	const auto archive = backup_for(second, source, false);
	platform::LinuxFakeDocumentImportService imports;
	imports.script_import_success(platform::make_local_file_source(archive));
	fixture.services.document_import = &imports;
	ui::Component shell(original, fixture.services);
	shell.setSize(360, 640);
	REQUIRE(shell.handle_system_back());
	fixture.press(shell, Message::NavigationAdd);
	fixture.press(shell, Message::TitleAddStorage);
	guided_input(shell, Target::Name).setText("Winter coats", false);
	guided_input(shell, Target::Classification).setText("Box", false);
	fixture.press(shell, Message::SaveStorage);
	REQUIRE(fixture.load().repository.storages.size() == 1);
	fixture.press(shell, Message::NavigationMore);
	fixture.press(shell, Message::MoreOpenRecovery);
	const auto before = fixture.snapshot();
	fixture.press(shell, Message::ImportBackupButton);
	const auto acknowledge = [&](ui::GuidePage page) {
		wait_for_control(shell, Target::Review);
		REQUIRE_FALSE(ui::find_guide_target(shell, Target::Replace));
		REQUIRE(ui::find_guide_target(shell, Target::AcknowledgeImport));
		const auto staged = fixture.snapshot();
		fixture.press(shell, Message::GuideOpen);
		auto* guide = active_guide(shell);
		REQUIRE(guide);
		CHECK_FALSE(guide->current_layout().example);
		CHECK(guide->position() == ui::guide_entry(page));
		fixture.press(*guide, Message::GuideLocate);
		REQUIRE_FALSE(active_guide(shell));
		REQUIRE_FALSE(ui::find_guide_target(shell, Target::Replace));
		fixture.press(shell, Message::AcknowledgeDegradedImport);
		REQUIRE(ui::find_guide_target(shell, Target::Replace));
		CHECK_FALSE(ui::find_guide_target(shell, Target::AcknowledgeImport));
		CHECK(fixture.snapshot() == staged);
	};
	acknowledge(ui::GuidePage::ReviewRisk);
	SECTION("Back cancels and asking again requires a fresh decision") {
		REQUIRE(shell.handle_system_back());
		wait_for_control(shell, Target::Import);
		CHECK(fixture.snapshot() == before);
		imports.script_import_success(
			platform::make_local_file_source(archive));
		fixture.press(shell, Message::ImportBackupButton);
		acknowledge(ui::GuidePage::ReviewRisk);
	}
	SECTION("A deliberate replacement leaves the populated copy recoverable") {
		fixture.press(shell, Message::ConfirmValidatedBackupReplacement);
		wait_for_control(shell, Target::FindLocal);
		CHECK(fixture.load().catalog_id == source.catalog_id);
		CHECK(fixture.load().repository.storages.empty());
		fixture.press(shell, Message::BackupLocalFind);
		wait_for_control(shell, Target::LocalCopy);
		press_copy(shell);
		wait_for_control(shell, Target::Replace);
		fixture.press(shell, Message::ConfirmValidatedBackupReplacement);
		wait_for_control(shell, Target::FindLocal);
		CHECK(fixture.load().catalog_id == original.catalog_id);
		REQUIRE(fixture.load().repository.storages.size() == 1);
		CHECK(fixture.load().repository.storages.front().record.display_name
			  == "Winter coats");
		fixture.press(shell, Message::BackupLocalFind);
		wait_for_control(shell, Target::LocalCopy);
		press_copy(shell);
		acknowledge(ui::GuidePage::ReviewLocalRisk);
		REQUIRE(shell.handle_system_back());
		wait_for_control(shell, Target::LocalCopy);
		CHECK(fixture.load().catalog_id == original.catalog_id);
	}
}

TEST_CASE(
	"A damaged review cannot replace the catalog on acknowledgement alone",
	"[ui][shell][backup]") {
	ShellFixture fixture;
	ShellFixture second;
	auto original = fixture.load();
	auto source	  = second.load();
	REQUIRE(source.catalog_id != original.catalog_id);
	const auto archive = backup_for(second, source, true);
	platform::LinuxFakeDocumentImportService imports;
	imports.script_import_success(platform::make_local_file_source(archive));
	fixture.services.document_import = &imports;
	const auto before				 = fixture.snapshot();
	ui::Component shell(original, fixture.services);
	shell.setSize(360, 640);
	REQUIRE(shell.handle_system_back());
	fixture.press(shell, Message::NavigationMore);
	fixture.press(shell, Message::MoreOpenRecovery);
	fixture.press(shell, Message::ImportBackupButton);
	wait_for_control(shell, Target::AcknowledgeImport);
	const auto staged = fixture.snapshot();
	CHECK_FALSE(ui::find_guide_target(shell, Target::Replace));
	fixture.press(shell, Message::GuideOpen);
	REQUIRE(active_guide(shell));
	CHECK_FALSE(active_guide(shell)->current_layout().example);
	auto pos = active_guide(shell)->position();
	CHECK(ui::guide_chapter(pos.topic).steps[pos.step].target
		  == Target::AcknowledgeImport);
	REQUIRE(shell.handle_system_back());
	fixture.press(shell, Message::RecoveryReportDetails);
	REQUIRE(ui::find_guide_target(shell, Target::AcknowledgeImport));
	fixture.press(shell, Message::AcknowledgeDegradedImport);
	CHECK(has_title(
		shell, ui::juce_text(fixture.loc.text(Message::RecoveryDetailsHide))));
	REQUIRE(ui::find_guide_target(shell, Target::Replace));
	CHECK_FALSE(ui::find_guide_target(shell, Target::AcknowledgeImport));
	CHECK(fixture.snapshot() == staged);
	SECTION("an explicit cancellation") {
		fixture.press(shell, Message::CancelStagedImport);
		wait_for_control(shell, Target::Import);
		CHECK(fixture.snapshot() == before);
		CHECK(fixture.load().catalog_id == original.catalog_id);
	}
	SECTION("an explicit replacement") {
		fixture.press(shell, Message::ConfirmValidatedBackupReplacement);
		wait_for_control(shell, Target::Import);
		CHECK_FALSE(ui::find_guide_target(shell, Target::Review));
		CHECK(has_title(shell, ui::juce_text(fixture.loc.text(
								   Message::BackupImportCompleted))));
		auto restored = fixture.load();
		CHECK(restored.catalog_id == source.catalog_id);
		CHECK(restored.degraded());
		CHECK(restored.load_result.items.summary.rejected_lines == 1);
	}
	CHECK(fs::is_regular_file(archive));
}

TEST_CASE(
	"Late picker results cannot open a review in another visit or after "
	"closing the shell",
	"[ui][shell][backup]") {
	struct DeferredPicker final : platform::DocumentImportService {
		std::vector<platform::DocumentImportCompletion> callbacks;
		core::OperationResult request_import_document_selection(
			const platform::DocumentImportRequest&,
			platform::DocumentImportCompletion completion) override {
			callbacks.push_back(std::move(completion));
			return core::OperationResult::success();
		}
	} picker;
	ShellFixture fixture;
	fixture.services.document_import = &picker;
	const auto original				 = fixture.load();
	const auto archive				 = backup_for(fixture, original, false);
	const auto before				 = fixture.snapshot();
	{
		ui::Component shell(original, fixture.services);
		shell.setSize(360, 640);
		REQUIRE(shell.handle_system_back());
		fixture.press(shell, Message::NavigationMore);
		fixture.press(shell, Message::MoreOpenRecovery);
		fixture.press(shell, Message::ImportBackupButton);
		REQUIRE(picker.callbacks.size() == 1);
		REQUIRE(shell.handle_system_back());
		fixture.press(shell, Message::MoreOpenRecovery);
		fixture.press(shell, Message::ImportBackupButton);
		REQUIRE(picker.callbacks.size() == 2);
		picker.callbacks.front()(platform::platform_value_success(
			platform::make_local_file_source(archive)));
		picker.callbacks.back()(platform::platform_value_user_cancelled<
								platform::ContentSourceDescriptor>());
		CHECK(has_title(shell, ui::juce_text(fixture.loc.text(
								   Message::BackupImportSourceCancelled))));
		CHECK_FALSE(ui::find_guide_target(shell, Target::Review));
		fixture.press(shell, Message::ImportBackupButton);
		REQUIRE(picker.callbacks.size() == 3);
	}
	picker.callbacks.back()(platform::platform_value_success(
		platform::make_local_file_source(archive)));
	CHECK(fixture.snapshot() == before);
}
}	 // namespace
