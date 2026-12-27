#include "ScreenHarness.hpp"
#include "UI/Guide/GuideBook.hpp"
#include "UI/View/ScreenText.hpp"

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {
using namespace shuba;
using test_support::ScreenHarness;
using Message = localization::MessageId;

[[nodiscard]] core::StableIdentifier id(std::string value) {
	return core::StableIdentifier::try_create_file_safe(std::move(value))
		.value();
}

void add_screen(ScreenHarness& screen) {
	screen.route.destination = ui::RootDestination::Add;
	screen.draw(&ui::ScreenRenderer::build_add_content);
}

[[nodiscard]] juce::Button* find_title(ScreenHarness& screen,
									   const juce::String& title) {
	for (auto* button : screen.children<juce::Button>())
		if (button->getButtonText() == title || button->getTitle() == title)
			return button;
	return nullptr;
}

TEST_CASE(
	"Add can begin with photos in a fresh draft and works without any storage",
	"[ui][add]") {
	ScreenHarness screen;
	std::vector<std::string> events;
	screen.actions.open_new_item_form = [&](auto storage) {
		CHECK_FALSE(storage);
		events.push_back("form");
		screen.route.destination = ui::RootDestination::ItemForm;
		screen.content.clear_rows();
	};
	screen.actions.request_add_pending_item_photos = [&] {
		REQUIRE(screen.route.destination == ui::RootDestination::ItemForm);
		events.push_back("picker");
	};
	add_screen(screen);
	CHECK_FALSE(screen.find(Message::AddUnassigned));
	auto* button = screen.find(Message::AddWithPhotos);
	REQUIRE(button);
	REQUIRE(button->onClick);
	button->onClick();
	CHECK(events == std::vector<std::string>{"form", "picker"});
	add_screen(screen);
	screen.press(Message::TitleAddItem);
	CHECK(events == std::vector<std::string>{"form", "picker", "form"});
	screen.actions.open_new_item_form = [&](auto) {
		screen.route.destination = ui::RootDestination::ItemForm;
		screen.item.mode		 = ui::FormMode::Edit;
	};
	add_screen(screen);
	screen.press(Message::AddWithPhotos);
	CHECK(events.size() == 3);
	screen.actions.open_new_item_form = {};
	add_screen(screen);
	screen.press(Message::AddWithPhotos);
	CHECK(events.size() == 3);
}

TEST_CASE(
	"Add remembers a chosen location across records and refuses vanished, "
	"archived or cyclic destinations",
	"[ui][add]") {
	ScreenHarness screen;
	screen.load({.storages = {
					 {.record = {.id = id("box"), .display_name = "Box"}},
					 {.record = {.id		   = id("archived"),
								 .display_name = "Archive",
								 .lifecycle_status =
									 domain::StorageLifecycleStatus::Archived}},
					 {.record = {.id				= id("cycle"),
								 .display_name		= "Cycle",
								 .parent_storage_id = id("cycle")}}}});
	std::vector<std::optional<core::StableIdentifier>> received;
	screen.actions.open_new_item_form = [&](auto selected) {
		received.push_back(selected);
	};
	screen.actions.open_new_storage_form = [&](auto selected) {
		received.push_back(selected);
	};
	add_screen(screen);
	screen.press(Message::AddUnassigned);
	add_screen(screen);
	for (const auto key : {"archived", "cycle"})
		CHECK_FALSE(find_title(
			screen,
			ui::storage_path(screen.session.repository, id(key), screen.loc)));
	const auto select_box = [&] {
		auto* button = find_title(screen, "Box");
		REQUIRE(button);
		REQUIRE(button->isEnabled());
		const auto press = button->onClick;
		REQUIRE(press);
		press();
		add_screen(screen);
	};
	select_box();
	CHECK(screen.route.add_location.selected == id("box"));
	CHECK_FALSE(screen.route.add_location.expanded);
	screen.press(Message::TitleAddItem);
	screen.press(Message::TitleAddStorage);
	REQUIRE(received.size() == 2);
	CHECK(received[0] == id("box"));
	CHECK(received[1] == id("box"));
	select_box();
	screen.press(Message::AddLocationClear);
	add_screen(screen);
	CHECK_FALSE(screen.route.add_location.selected);
	screen.route.add_location.selected = id("archived");
	add_screen(screen);
	CHECK_FALSE(screen.route.add_location.selected);
	screen.route.add_location.selected = id("box");
	screen.load({});
	add_screen(screen);
	CHECK_FALSE(screen.route.add_location.selected);
	screen.press(Message::TitleAddItem);
	CHECK_FALSE(received.back());
}

TEST_CASE(
	"Add and More actions explain themselves and fit compact screens in both "
	"languages",
	"[ui][add][more]") {
	for (auto language :
		 {localization::Language::English, localization::Language::Russian}) {
		ScreenHarness screen(language, 264);
		for (bool busy : {false, true}) {
			screen.operation.state = busy ? ui::ShellOperationState::Running
										  : ui::ShellOperationState::Idle;
			add_screen(screen);
			const auto card = [&](Message label) {
				CAPTURE(label);
				const auto* button = screen.find(label);
				REQUIRE(button);
				CHECK(button->getDescription().isNotEmpty());
				CHECK(button->isEnabled() != busy);
				CHECK(button->getHeight() >= 80);
				CHECK(screen.content.getLocalBounds().contains(
					button->getBounds()));
			};
			card(Message::TitleAddItem);
			card(Message::AddWithPhotos);
			card(Message::TitleAddStorage);
			bool guides				   = false;
			screen.actions.show_guides = [&] { guides = true; };
			screen.actions.select_root = [&](auto location) {
				screen.route.destination = location;
			};
			screen.route.destination = ui::RootDestination::More;
			screen.draw(&ui::ScreenRenderer::build_more_content);
			card(Message::GuideIndex);
			card(Message::MoreOpenRecovery);
			if (!busy) {
				screen.press(Message::GuideIndex);
				CHECK(guides);
				screen.press(Message::MoreOpenRecovery);
				CHECK(screen.route.destination
					  == ui::RootDestination::BackupRecovery);
			}
		}
	}
}
}	 // namespace
