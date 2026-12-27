#include "ScreenHarness.hpp"
#include "UI/View/ScreenText.hpp"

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

[[nodiscard]] platform::ImagePixels test_pixels() {
	return {
		.width = 2, .height = 1, .bytes = {90, 10, 20, 255, 90, 60, 10, 255}};
}

void viewer(ScreenHarness& screen, int count = 1) {
	catalog::CatalogRepositoryInput input{
		.items = {{.record = {.id = id("coat"), .display_name = "Coat"}}}};
	for (int i = 0; i < count; ++i) {
		const auto key = "photo-" + std::to_string(i);
		input.photos.push_back({.record = {.id				 = id(key),
										   .owner_id		 = id("coat"),
										   .sort_order		 = i,
										   .is_main			 = i == 0,
										   .width			 = 2,
										   .height			 = 1,
										   .encoded_bytes	 = 1500,
										   .source_mime_type = "image/jpeg"}});
		input.media.readable_photo_media_files.push_back("media/photos/" + key
														 + ".jxl");
	}
	screen.load(std::move(input));
	screen.route.destination		  = ui::RootDestination::PhotoViewer;
	screen.route.selected_photo_owner = domain::PhotoOwner{.id = id("coat")};
	screen.route.selected_photo_id	  = id("photo-0");
	screen.content.set_viewport_height_hint(600);
}

void decoded(ScreenHarness& screen, int index = 0) {
	screen.display.displayed_photo_id = id("photo-" + std::to_string(index));
	screen.display.result = {.status   = catalog::PhotoDisplayStatus::Decoded,
							 .category = core::OperationResultCategory::Success,
							 .pixels   = test_pixels()};
}

void draw(ScreenHarness& screen) {
	screen.draw(&ui::ScreenRenderer::build_photo_viewer_content);
}

TEST_CASE("A usable photo can resolve two competing main flags in either album",
		  "[ui][viewer][photo-deck][recovery]") {
	for (const bool editing : {false, true}) {
		CAPTURE(editing);
		ScreenHarness screen;
		screen.load(
			{.items	 = {{.record = {.id = id("coat"), .display_name = "Coat"}}},
			 .photos = {{.record = {.id		  = id("photo-0"),
									.owner_id = id("coat"),
									.is_main  = true}},
						{.record = {.id			= id("photo-1"),
									.owner_id	= id("coat"),
									.sort_order = 1,
									.is_main	= true}}},
			 .media	 = {
				  .readable_photo_media_files = {"media/photos/photo-0.jxl"}}});
		REQUIRE(screen.session.repository.item_photo_projections.at("coat")
					.has_multiple_main_photos);
		screen.route.selected_photo_owner =
			domain::PhotoOwner{.id = id("coat")};
		screen.route.selected_photo_id = id("photo-0");
		screen.route.destination	   = editing ? ui::RootDestination::ItemForm
												 : ui::RootDestination::PhotoViewer;
		screen.item.mode			   = ui::FormMode::Edit;
		screen.item.draft.existing_id  = id("coat");
		std::optional<core::StableIdentifier> selected;
		screen.actions.request_set_main_photo = [&](const auto& value) {
			selected = value;
		};
		const auto redraw = [&] {
			screen.draw(editing
							? &ui::ScreenRenderer::build_item_form_content
							: &ui::ScreenRenderer::build_photo_viewer_content);
		};
		decoded(screen);
		redraw();
		CHECK(screen.find(Message::SetMain));
		if (screen.find(Message::SetMain))
			screen.press(Message::SetMain);
		CHECK(selected == id("photo-0"));
		screen.press(Message::Next);
		redraw();
		CHECK_FALSE(screen.find(Message::SetMain));
	}
}

TEST_CASE(
	"Viewer controls have separate touch targets in narrow and wide layouts",
	"[ui][viewer]") {
	for (const int width : {226, 276, 360, 608}) {
		CAPTURE(width);
		ScreenHarness screen(localization::Language::Russian, width);
		viewer(screen, 2);
		decoded(screen);
		draw(screen);
		const auto controls = screen.children<ui::PhotoButton>();
		REQUIRE(controls.size() == 7);
		std::vector<juce::Rectangle<int>> placed;
		for (auto* control : controls) {
			REQUIRE(control->getTitle().isNotEmpty());
			const auto bounds =
				screen.content.getLocalArea(control, control->getLocalBounds());
			CAPTURE(bounds.toString().toStdString());
			CHECK(bounds.getWidth() >= 44);
			CHECK(bounds.getHeight() >= 44);
			CHECK(screen.content.getLocalBounds().contains(bounds));
			for (const auto previous : placed)
				CHECK_FALSE(previous.intersects(bounds));
			placed.push_back(bounds);
		}
	}
}

TEST_CASE(
	"Zoom and rotation survive a viewer redraw but reset on the next photo",
	"[ui][viewer]") {
	ScreenHarness screen;
	viewer(screen, 2);
	decoded(screen);
	draw(screen);
	CHECK_FALSE(screen.find(Message::SetMain));
	REQUIRE(screen.find(Message::ViewerFit));
	CHECK_FALSE(screen.find(Message::ViewerFit)->isEnabled());
	screen.press(Message::PreviewViewerRotateLeft);
	CHECK(screen.display.viewer_rotation_quarter_turns == 3);
	screen.press(Message::ViewerZoomIn);
	CHECK(screen.display.viewer_zoom == 2.0f);
	draw(screen);
	screen.press(Message::ViewerZoomIn);
	CHECK(screen.display.viewer_zoom == 4.0f);
	CHECK_FALSE(screen.find(Message::ViewerZoomIn)->isEnabled());
	CHECK(screen.display.viewer_rotation_quarter_turns == 3);
	screen.press(Message::ViewerZoomOut);
	CHECK(screen.display.viewer_zoom == 2.0f);
	screen.press(Message::ViewerFit);
	CHECK(screen.display.viewer_zoom == 1.0f);
	screen.press(Message::ViewerZoomIn);
	screen.feedback.photo_message = "Exported";
	screen.press(Message::Next);
	CHECK(screen.route.selected_photo_id == id("photo-1"));
	CHECK(screen.feedback.photo_message.empty());
	CHECK_FALSE(screen.display.displayed_photo_id);
	CHECK(screen.display.viewer_zoom == 1.0f);
	CHECK(screen.display.viewer_rotation_quarter_turns == 0);
	draw(screen);
	CHECK_FALSE(screen.find(Message::DetailsExportPhoto));
	CHECK_FALSE(screen.find(Message::SetMain));
	CHECK_FALSE(screen.find(Message::ViewerZoomIn));
	decoded(screen, 1);
	draw(screen);
	CHECK(screen.find(Message::SetMain));
	std::optional<core::StableIdentifier> selected;
	screen.actions.request_set_main_photo = [&](auto value) {
		selected = value;
	};
	std::optional<core::StableIdentifier> exported;
	screen.actions.request_export_photo = [&](const auto& value) {
		exported = value;
	};
	draw(screen);
	screen.press(Message::SetMain);
	CHECK(selected == id("photo-1"));
	CHECK_FALSE(screen.session.repository.photos.back().record.is_main);
	screen.press(Message::DetailsExportPhoto);
	CHECK(exported == id("photo-1"));
	screen.press(Message::Previous);
	CHECK(screen.route.selected_photo_id == id("photo-0"));
}

TEST_CASE(
	"A cached detail preview carries the viewer through a single display "
	"request",
	"[ui][viewer]") {
	ScreenHarness screen;
	viewer(screen);
	int display_requests				 = 0;
	int preview_requests				 = 0;
	screen.actions.request_photo_display = [&](auto photo) {
		++display_requests;
		screen.display.requested_display_photo_id = photo;
	};
	screen.actions.request_internal_preview = [&](auto, auto, auto) {
		++preview_requests;
	};
	const auto identity = ui::make_internal_photo_preview_identity(
		id("photo-0"), ui::detail_preview_size);
	REQUIRE(screen.cache.put(identity, test_pixels()));
	draw(screen);
	CHECK_FALSE(screen.find(Message::Previous));
	CHECK_FALSE(screen.find(Message::Next));
	CHECK_FALSE(screen.find(Message::DetailsExportPhoto));
	screen.press(Message::ViewerZoomIn);
	draw(screen);
	CHECK(display_requests == 1);
	CHECK(preview_requests == 0);
	decoded(screen);
	draw(screen);
	CHECK(screen.display.viewer_zoom == 2.0f);
	CHECK(screen.find(Message::DetailsExportPhoto));
	CHECK(display_requests == 1);
	CHECK(preview_requests == 0);
}

TEST_CASE(
	"An unreadable photo offers retry without exporting cached or stale pixels",
	"[ui][viewer]") {
	ScreenHarness screen;
	viewer(screen, 2);
	decoded(screen, 1);
	draw(screen);
	CHECK_FALSE(screen.find(Message::ViewerZoomIn));
	CHECK_FALSE(screen.find(Message::DetailsExportPhoto));
	screen.display.result			  = {};
	screen.display.displayed_photo_id = id("photo-0");
	REQUIRE(screen.cache.put(ui::make_internal_photo_preview_identity(
								 id("photo-0"), ui::detail_preview_size),
							 test_pixels()));
	draw(screen);
	CHECK_FALSE(screen.find(Message::ViewerZoomIn));
	CHECK_FALSE(screen.find(Message::DetailsExportPhoto));
	CHECK(screen.find(Message::Next));
	CHECK(screen.find(Message::PhotoDeleteCurrent));
	const auto generation = screen.display.display_request_generation;
	screen.press(Message::ViewerRetry);
	CHECK_FALSE(screen.display.displayed_photo_id);
	CHECK(screen.display.display_request_generation > generation);
}

TEST_CASE(
	"Photo delete confirmation isolates the selected photo and can be "
	"cancelled",
	"[ui][viewer]") {
	ScreenHarness screen;
	viewer(screen, 2);
	decoded(screen);
	screen.actions.request_delete_photo = [&](auto value) {
		screen.display.pending_delete_photo_id = value;
	};
	screen.actions.cancel_delete_photo = [&] {
		screen.display.pending_delete_photo_id.reset();
	};
	draw(screen);
	CHECK_FALSE(screen.find(Message::ConfirmDelete));
	screen.press(Message::PhotoDeleteCurrent);
	REQUIRE(screen.display.pending_delete_photo_id == id("photo-0"));
	draw(screen);
	CHECK(screen.find(Message::ConfirmDelete));
	CHECK_FALSE(screen.find(Message::Next));
	CHECK_FALSE(screen.find(Message::Previous));
	CHECK_FALSE(screen.find(Message::ViewerZoomIn));
	CHECK_FALSE(screen.find(Message::PhotoAddMore));
	CHECK_FALSE(screen.find(Message::DetailsExportPhoto));
	screen.press(Message::ViewerKeep);
	draw(screen);
	CHECK_FALSE(screen.find(Message::ConfirmDelete));
	CHECK(screen.find(Message::Next));
}

TEST_CASE("An empty photo owner has an add action and no irrelevant tools",
		  "[ui][viewer]") {
	ScreenHarness screen;
	viewer(screen, 0);
	draw(screen);
	CHECK(screen.find(Message::PhotoAdd));
	CHECK_FALSE(screen.find(Message::PhotoDeleteCurrent));
	CHECK_FALSE(screen.find(Message::DetailsExportPhoto));
	CHECK_FALSE(screen.find(Message::ViewerMetadata));
}

TEST_CASE(
	"Photo metadata is expandable and stored sizes use localized binary units",
	"[ui][viewer]") {
	ScreenHarness screen(localization::Language::Russian);
	viewer(screen);
	decoded(screen);
	draw(screen);
	screen.press(Message::ViewerMetadata);
	REQUIRE(screen.display.metadata_expanded);
	draw(screen);
	const auto expanded = screen.content.getHeight();
	screen.press(Message::ViewerMetadata);
	draw(screen);
	CHECK(screen.content.getHeight() < expanded);
	CHECK(ui::localized_file_size(120, screen.loc) == ui::juce_text("120 Б"));
	CHECK(ui::localized_file_size(1536, screen.loc) == ui::juce_text("2 КиБ"));
	CHECK(ui::localized_file_size(1572864, screen.loc)
		  == ui::juce_text("1,5 МиБ"));
}

}	 // namespace
