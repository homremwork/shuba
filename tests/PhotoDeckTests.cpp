#include "ScreenHarness.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace {
using namespace shuba;
using test_support::ScreenHarness;
using Message = localization::MessageId;

[[nodiscard]] core::StableIdentifier id(std::string value) {
	return core::StableIdentifier::try_create_file_safe(std::move(value))
		.value();
}

[[nodiscard]] ui::PendingPhotoSource staged(std::size_t index) {
	const auto name = "new-" + std::to_string(index) + ".jpg";
	return {.source_index  = index,
			.display_name  = name,
			.byte_count	   = 2048U,
			.status		   = ui::PendingPhotoStatus::Staged,
			.staged_source = platform::ContentSourceDescriptor{},
			.staged_path   = name};
}

void draw_item(ScreenHarness& screen) {
	screen.route.destination = ui::RootDestination::ItemForm;
	screen.draw(&ui::ScreenRenderer::build_item_form_content);
}

[[nodiscard]] ui::TextRowComponent* row_containing(ScreenHarness& screen,
												   const juce::String& text) {
	for (auto* row : screen.children<ui::TextRowComponent>())
		if (row->getTitle().contains(text))
			return row;
	return nullptr;
}

TEST_CASE(
	"A draft explains mixed photo results near the album with technical "
	"details hidden until requested",
	"[ui][photo-deck][feedback]") {
	for (auto language :
		 {localization::Language::English, localization::Language::Russian}) {
		ScreenHarness screen(language, 264);
		screen.item.pending_photos = {
			staged(0),
			{.display_name = "lost.jpg",
			 .status	   = ui::PendingPhotoStatus::Failed}};
		screen.feedback.photo_message =
			screen.loc.pending_photo_staging_completed(
				{.staged_count = 1, .failed_count = 1});
		screen.feedback.photo_diagnostics = {
			{.code	  = "technical-source-problem",
			 .message = "source unavailable"}};
		draw_item(screen);
		auto* outcome =
			ui::find_guide_target(screen.content, ui::GuideTarget::PhotoResult);
		const auto* album =
			ui::find_guide_target(screen.content, ui::GuideTarget::Pending);
		REQUIRE(outcome);
		REQUIRE(album);
		CHECK(outcome->getTitle()
			  == ui::juce_text(screen.feedback.photo_message));
		CHECK(outcome->getBottom() <= album->getY());
		CHECK(outcome->getY() > 100);
		CHECK_FALSE(row_containing(screen, "technical-source-problem"));
		screen.press(Message::FeedbackShowDetails);
		draw_item(screen);
		CHECK(row_containing(screen, "technical-source-problem"));
		screen.press(Message::FeedbackHideDetails);
		draw_item(screen);
		CHECK_FALSE(row_containing(screen, "technical-source-problem"));
		screen.press(Message::Next);
		draw_item(screen);
		CHECK(row_containing(screen, "lost.jpg"));
		screen.press(Message::FeedbackShowDetails);
		screen.feedback.clear_photo();
		draw_item(screen);
		CHECK_FALSE(screen.find(Message::FeedbackHideDetails));
		CHECK_FALSE(screen.feedback.photo_details_expanded);
		CHECK_FALSE(ui::find_guide_target(screen.content,
										  ui::GuideTarget::PhotoResult));
	}
}

TEST_CASE(
	"A duplicate hint follows the selected photo and disappears when the match "
	"is removed",
	"[ui][photo-deck][feedback]") {
	ScreenHarness screen;
	screen.item.pending_photos = {staged(0), staged(1), staged(2)};
	auto& photos			   = screen.item.pending_photos;
	const auto warning		   = [&](Message message) {
		return row_containing(screen, ui::juce_text(screen.loc.text(message)));
	};
	draw_item(screen);
	CHECK_FALSE(warning(Message::PhotosDuplicatePending));
	photos[0].source_md5 = "same";
	photos[1].source_md5 = "same";
	draw_item(screen);
	CHECK(warning(Message::PhotosDuplicatePending));
	CHECK(screen.find(Message::DeckChangeMain));
	screen.press(Message::Next);
	draw_item(screen);
	CHECK(warning(Message::PhotosDuplicatePending));
	screen.press(Message::Next);
	draw_item(screen);
	CHECK_FALSE(warning(Message::PhotosDuplicatePending));
	photos.erase(photos.begin());
	screen.item.photo_deck.selected_index = 0;
	draw_item(screen);
	CHECK_FALSE(warning(Message::PhotosDuplicatePending));
	screen.load(
		{.items	 = {{.record = {.id = id("coat"), .display_name = "Coat"}}},
		 .photos = {{.record = {.id			= id("stored"),
								.owner_id	= id("coat"),
								.source_md5 = "same"}}}});
	screen.item.mode			  = ui::FormMode::Edit;
	screen.item.draft.existing_id = id("coat");
	draw_item(screen);
	CHECK(warning(Message::PhotosDuplicateSaved));
	CHECK_FALSE(warning(Message::PhotosDuplicatePending));
	screen.load({});
	draw_item(screen);
	CHECK_FALSE(warning(Message::PhotosDuplicateSaved));
}

TEST_CASE(
	"A new item or storage can select a staged main photo and undo the choice",
	"[ui][photo-deck]") {
	for (const bool storage : {false, true}) {
		CAPTURE(storage);
		ScreenHarness screen(localization::Language::Russian, 276);
		auto& pending = storage ? screen.storage.pending_photos
								: screen.item.pending_photos;
		auto& deck =
			storage ? screen.storage.photo_deck : screen.item.photo_deck;
		auto& choose = storage
						   ? screen.actions.set_storage_pending_photo_as_main
						   : screen.actions.set_item_pending_photo_as_main;
		pending		 = {staged(0), staged(1)};
		std::optional<std::size_t> chosen;
		choose			= [&](auto index) { chosen = index; };
		const auto draw = [&] {
			if (storage) {
				screen.route.destination = ui::RootDestination::StorageForm;
				screen.draw(&ui::ScreenRenderer::build_storage_form_content);
			} else
				draw_item(screen);
		};
		draw();
		REQUIRE(deck.staged_selected);
		REQUIRE_FALSE(deck.staged_main_index);
		screen.press(Message::Next);
		draw();
		REQUIRE(deck.selected_index == 1);
		screen.press(Message::DeckChangeMain);
		draw();
		CHECK(chosen == 1);
		CHECK(deck.staged_main_index == 1);
		CHECK_FALSE(screen.find(Message::DeckChangeMain));
		screen.press(Message::DeckCancelMain);
		draw();
		CHECK_FALSE(deck.staged_main_index);
		REQUIRE(screen.find(Message::DeckChangeMain));
		REQUIRE(screen.find(Message::DeckRemove));
		CHECK(screen.find(Message::DeckChangeMain)->getHeight() >= 44);
		CHECK(screen.find(Message::DeckRemove)->getHeight() >= 44);
		CHECK(pending.size() == 2);
		CHECK(screen.session.repository.photos.empty());
	}
}

TEST_CASE(
	"An album of staged photos requests just the visible slide and bounds a "
	"stale selection",
	"[ui][photo-deck]") {
	ScreenHarness screen;
	for (std::size_t i = 0; i < 180; ++i)
		screen.item.pending_photos.push_back(staged(i));
	screen.item.photo_deck.selected_index	 = 197;
	screen.item.photo_deck.staged_main_index = 197;
	std::vector<std::size_t> requested;
	screen.actions.request_staged_preview = [&](const auto& source, auto,
												auto priority) {
		CHECK(priority == ui::ImagePreviewRequestPriority::High);
		requested.push_back(source.source_index);
	};
	draw_item(screen);
	CHECK(requested == std::vector<std::size_t>{179});
	CHECK_FALSE(screen.item.photo_deck.staged_main_index);
	CHECK(screen.item.photo_deck.selected_index == 179);
	auto slides = screen.children<ui::PhotoCarouselComponent>();
	REQUIRE(slides.size() == 1);
	CHECK(slides.front()->slide_count() == 180);
	CHECK(slides.front()->selected_index() == 179);
	screen.press(Message::Previous);
	draw_item(screen);
	CHECK(requested == std::vector<std::size_t>{179, 178});
	screen.operation.state = ui::ShellOperationState::Running;
	draw_item(screen);
	for (const auto label : {Message::DeckChangeMain, Message::DeckRemove,
							 Message::DeckClearAll, Message::Next}) {
		const auto* button = screen.find(label);
		REQUIRE(button);
		CHECK_FALSE(button->isEnabled());
	}
}

TEST_CASE(
	"A broken pending file is removable and cannot be made the main photo",
	"[ui][photo-deck]") {
	ScreenHarness screen;
	screen.item.pending_photos = {
		{.display_name = "lost.jpg", .status = ui::PendingPhotoStatus::Failed},
		staged(1)};
	screen.item.photo_deck.staged_main_index = 0;
	int requests							 = 0;
	std::optional<std::size_t> removed;
	screen.actions.request_staged_preview = [&](const auto&, auto, auto) {
		++requests;
	};
	screen.actions.remove_item_pending_photo = [&](auto index) {
		removed = index;
	};
	draw_item(screen);
	CHECK(requests == 0);
	CHECK_FALSE(screen.item.photo_deck.staged_main_index);
	CHECK_FALSE(screen.find(Message::DeckChangeMain));
	CHECK_FALSE(screen.find(Message::DeckCancelMain));
	screen.press(Message::DeckRemove);
	CHECK(removed == 0);
	screen.item.pending_photos.erase(screen.item.pending_photos.begin());
	draw_item(screen);
	CHECK(requests == 1);
	CHECK_FALSE(screen.find(Message::DeckChangeMain));
	CHECK_FALSE(screen.find(Message::DeckClearAll));
}

TEST_CASE(
	"Clearing new photos requires an explicit confirmation, separate from "
	"saved deletion",
	"[ui][photo-deck]") {
	ScreenHarness screen;
	screen.item.pending_photos				   = {staged(0), staged(1)};
	int cleared								   = 0;
	screen.actions.cleanup_item_pending_photos = [&] { ++cleared; };
	draw_item(screen);
	screen.press(Message::DeckClearAll);
	draw_item(screen);
	REQUIRE(screen.item.photo_deck.confirming_clear);
	CHECK_FALSE(screen.find(Message::DeckRemove));
	CHECK_FALSE(screen.find(Message::Next));
	CHECK_FALSE(screen.find(Message::ConfirmDelete));
	screen.press(Message::DeckKeepAll);
	draw_item(screen);
	CHECK_FALSE(screen.item.photo_deck.confirming_clear);
	CHECK(cleared == 0);
	screen.press(Message::DeckClearAll);
	draw_item(screen);
	CHECK(cleared == 0);
	screen.press(Message::DeckClearAll);
	CHECK(cleared == 1);
	CHECK_FALSE(screen.item.photo_deck.confirming_clear);
}

TEST_CASE(
	"Saved photo confirmation is scoped to the current photo and still offers "
	"Keep when media is missing",
	"[ui][photo-deck]") {
	ScreenHarness screen;
	screen.load(
		{.items	 = {{.record = {.id = id("coat"), .display_name = "Coat"}}},
		 .photos = {{.record = {.id		  = id("first"),
								.owner_id = id("coat"),
								.is_main  = true}},
					{.record = {.id			= id("second"),
								.owner_id	= id("coat"),
								.sort_order = 1}}},
		 .media	 = {.readable_photo_media_files = {"media/photos/first.jxl"}}});
	screen.item.mode					= ui::FormMode::Edit;
	screen.item.draft.existing_id		= id("coat");
	screen.actions.request_delete_photo = [&](auto key) {
		screen.display.pending_delete_photo_id = key;
	};
	screen.actions.cancel_delete_photo = [&] {
		screen.display.pending_delete_photo_id.reset();
	};
	std::optional<core::StableIdentifier> deleted;
	screen.actions.confirm_delete_photo = [&](auto key) { deleted = key; };
	draw_item(screen);
	screen.press(Message::Next);
	draw_item(screen);
	CHECK_FALSE(screen.find(Message::SetMain));
	screen.press(Message::PhotoDeleteCurrent);
	draw_item(screen);
	CHECK_FALSE(deleted);
	CHECK(screen.display.pending_delete_photo_id == id("second"));
	CHECK_FALSE(screen.find(Message::Previous));
	screen.press(Message::ViewerKeep);
	draw_item(screen);
	CHECK_FALSE(deleted);
	CHECK_FALSE(screen.display.pending_delete_photo_id);
	screen.press(Message::PhotoDeleteCurrent);
	draw_item(screen);
	screen.press(Message::ConfirmDelete);
	CHECK(deleted == id("second"));
}
}	 // namespace
