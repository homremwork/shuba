#include "ScreenHarness.hpp"

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace {
using namespace shuba;
using Message = localization::MessageId;
using test_support::ScreenHarness;

[[nodiscard]] core::StableIdentifier record_id(int index) {
	return core::StableIdentifier::try_create_file_safe("test-"
														+ std::to_string(index))
		.value();
}

[[nodiscard]] catalog::CatalogRepositoryInput many_records(int count) {
	catalog::CatalogRepositoryInput input;
	for (int i = 0; i < count; ++i) {
		input.items.push_back(
			{.record = {.id			  = record_id(i),
						.display_name = "Coat " + std::to_string(i),
						.category	  = "clothing",
						.timestamps	  = {
							  .created_at = core::EpochMilliseconds{0},
							  .updated_at = core::EpochMilliseconds{i + 1}}}});
		input.storages.push_back(
			{.record = {.id			  = record_id(i + count),
						.display_name = "Box " + std::to_string(i)}});
	}
	return input;
}

TEST_CASE(
	"Only visible catalog rows retain thumbnail images and receive completion "
	"updates",
	"[ui][catalog][preview]") {
	ScreenHarness screen;
	constexpr int records = 650;
	screen.load(many_records(records));
	for (auto& d : screen.session.search_index.items) {
		d.projection.representative_photo_id		= d.projection.id;
		d.projection.representative_usable_photo_id = d.projection.id;
	}
	screen.filters.catalog_list.visible = records;
	juce::Viewport viewport;
	viewport.setBounds(0, 0, 320, 480);
	viewport.setViewedComponent(&screen.content, false);
	screen.content.set_viewport_height_hint(viewport.getHeight());
	std::vector<core::StableIdentifier> requested;
	screen.actions.request_internal_preview = [&](auto photo, auto size, auto) {
		CHECK(size == ui::list_preview_target_size);
		requested.push_back(photo);
	};
	screen.draw(&ui::ScreenRenderer::build_catalog_content);
	auto cards = screen.children<ui::PreviewCardButtonComponent>();
	REQUIRE(cards.size() == records);
	REQUIRE_FALSE(requested.empty());
	CHECK(requested.size() < 10);
	auto complete = [&] {
		for (auto& photo : requested) {
			const auto key = ui::make_internal_photo_preview_identity(
				photo, ui::list_preview_target_size);
			REQUIRE(screen.cache.put(
				key, platform::ImagePixels{
						 .width = 1, .height = 1, .bytes = {30, 90, 90, 255}}));
		}
		requested.clear();
		screen.content.refresh_thumbnails();
		CHECK(requested.empty());
		const auto loaded = std::ranges::count_if(
			cards, [](const auto* card) { return card->has_thumbnail(); });
		CHECK(loaded > 0);
		CHECK(loaded < 12);
	};
	complete();
	CHECK(cards.front()->has_thumbnail());
	CHECK_FALSE(cards.back()->has_thumbnail());
	viewport.setSize(viewport.getWidth(), 850);
	screen.content.set_viewport_height_hint(viewport.getHeight());
	CHECK_FALSE(requested.empty());
	complete();
	viewport.setSize(viewport.getWidth(), 480);
	screen.content.set_viewport_height_hint(viewport.getHeight());
	viewport.setViewPosition(0, screen.content.getHeight());
	REQUIRE_FALSE(requested.empty());
	CHECK(requested.size() < 12);
	CHECK_FALSE(cards.front()->has_thumbnail());
	complete();
	CHECK(cards.back()->has_thumbnail());
	viewport.setViewPosition(0, 0);
	CHECK(requested.empty());
	CHECK(cards.front()->has_thumbnail());
	CHECK_FALSE(cards.back()->has_thumbnail());
	CHECK(screen.children<ui::PreviewCardButtonComponent>().front()
		  == cards.front());
	screen.content.release_thumbnails();
	CHECK_FALSE(cards.front()->has_thumbnail());
	screen.content.refresh_thumbnails();
	CHECK(cards.front()->has_thumbnail());
	// Changing the page discards the old card registrations.
	screen.filters.panel_visible = true;
	screen.draw(&ui::ScreenRenderer::build_catalog_content);
	screen.content.refresh_thumbnails();
	CHECK(requested.empty());
	CHECK(screen.children<ui::PreviewCardButtonComponent>().empty());
}

TEST_CASE(
	"Horizontal storage scrolling requests only nearby photos and preserves "
	"the buttons",
	"[ui][catalog][preview]") {
	ScreenHarness screen;
	screen.load(many_records(15));
	for (auto& d : screen.session.search_index.storages) {
		d.projection.representative_photo_id		= d.projection.id;
		d.projection.representative_usable_photo_id = d.projection.id;
	}
	int requests							= 0;
	screen.actions.request_internal_preview = [&](auto, auto size, auto) {
		CHECK(size == ui::compact_storage_preview_target_size);
		++requests;
	};
	screen.draw(&ui::ScreenRenderer::build_catalog_content);
	const auto cards = screen.children<ui::CompactStorageCardButtonComponent>();
	REQUIRE(cards.size() == 12);
	REQUIRE(requests > 0);
	CHECK(requests <= 4);
	const auto views = screen.children<juce::Viewport>();
	REQUIRE(views.size() == 1);
	auto& strip		   = *views.front();
	const auto initial = requests;
	strip.setViewPosition(9999, 0);
	CHECK(requests > initial);
	CHECK(requests <= initial + 4);
	const auto position = strip.getViewPositionX();
	REQUIRE(position > 0);
	screen.content.refresh_thumbnails();
	CHECK(strip.getViewPositionX() == position);
	CHECK(screen.children<ui::CompactStorageCardButtonComponent>().back()
		  == cards.back());
}

TEST_CASE(
	"Catalog rendering limits preview work and exposes every result on request",
	"[ui][catalog]") {
	ScreenHarness screen;
	screen.load(many_records(53));
	auto requests = 0;
	for (auto& d : screen.session.search_index.items) {
		d.projection.representative_photo_id		= d.projection.id;
		d.projection.representative_usable_photo_id = d.projection.id;
	}
	screen.actions.request_internal_preview = [&](auto, auto, auto) {
		++requests;
	};
	bool all							 = false;
	screen.actions.show_catalog_storages = [&] { all = true; };
	const auto draw						 = [&] {
		 screen.draw(&ui::ScreenRenderer::build_catalog_content);
	};
	draw();
	const auto page = ui::ResultListState::page_size;
	CHECK(screen.children<ui::CompactStorageCardButtonComponent>().size()
		  == 12);
	CHECK(screen.children<ui::PreviewCardButtonComponent>().size() == page);
	CHECK(requests > 0);
	CHECK(requests < static_cast<int>(page) / 2);
	screen.press(Message::CatalogViewAll);
	REQUIRE(all);
	screen.press(Message::CatalogShowMore);
	draw();
	CHECK(screen.children<ui::PreviewCardButtonComponent>().size() == 2 * page);
	screen.press(Message::CatalogShowMore);
	draw();
	CHECK(screen.children<ui::PreviewCardButtonComponent>().size() == 53);
	CHECK(screen.find(Message::CatalogShowMore) == nullptr);
	screen.filters.panel_visible = true;
	const auto previous			 = requests;
	draw();
	CHECK(requests == previous);
	CHECK(screen.children<ui::PreviewCardButtonComponent>().empty());
	CHECK(screen.children<ui::CompactStorageCardButtonComponent>().empty());
	CHECK(screen.children<ui::ChipGridComponent>().size() >= 4);
}

TEST_CASE("Catalog sort actions reset pagination and route cards by identity",
		  "[ui][catalog]") {
	ScreenHarness screen(localization::Language::Russian, 276);
	screen.load(many_records(26));
	screen.filters.catalog_list.visible = 48;
	std::optional<core::StableIdentifier> selected;
	screen.actions.open_item_detail = [&](auto id) {
		selected = std::move(id);
	};
	const auto draw = [&] {
		screen.draw(&ui::ScreenRenderer::build_catalog_content);
	};
	draw();
	auto cards = screen.children<ui::PreviewCardButtonComponent>();
	REQUIRE(cards.size() == 26);
	CHECK(cards.front()->getName() == "Coat 25");
	screen.press(Message::CatalogSortTitle);
	draw();
	screen.press(Message::CatalogSortName);
	draw();
	CHECK(screen.filters.order == catalog::SearchOrder::Name);
	CHECK_FALSE(screen.filters.catalog_list.sort_expanded);
	cards = screen.children<ui::PreviewCardButtonComponent>();
	REQUIRE(cards.size() == ui::ResultListState::page_size);
	REQUIRE(cards.front()->getName() == "Coat 0");
	cards.front()->onClick();
	CHECK(selected == record_id(0));
}

TEST_CASE("Empty catalog and unmatched searches offer different next actions",
		  "[ui][catalog]") {
	ScreenHarness screen;
	bool add						  = false;
	bool reset						  = false;
	screen.actions.open_new_item_form = [&](const auto& id) { add = !id; };
	screen.actions.reset_search		  = [&] { reset = true; };
	screen.draw(&ui::ScreenRenderer::build_catalog_content);
	screen.press(Message::TitleAddItem);
	CHECK(add);
	REQUIRE(screen.find(Message::TitleAddStorage) != nullptr);
	CHECK(screen.find(Message::CatalogResetSearch) == nullptr);
	screen.load(many_records(3));
	screen.query = "unknown";
	screen.draw(&ui::ScreenRenderer::build_catalog_content);
	CHECK(screen.find(Message::TitleAddItem) == nullptr);
	screen.press(Message::CatalogResetSearch);
	CHECK(reset);
}

TEST_CASE("Storage list refines nested and archived results independently",
		  "[ui][storage]") {
	ScreenHarness screen;
	auto input								   = many_records(3);
	input.storages[1].record.parent_storage_id = input.storages[0].record.id;
	input.storages[2].record.lifecycle_status =
		domain::StorageLifecycleStatus::Archived;
	screen.load(std::move(input));
	const auto count = [&] {
		screen.draw(&ui::ScreenRenderer::build_storages_content);
		return screen.children<ui::PreviewCardButtonComponent>().size();
	};
	REQUIRE(count() == 2);
	screen.press(Message::CatalogRootOnly);
	CHECK(count() == 1);
	screen.press(Message::CatalogIncludeArchived);
	CHECK(count() == 2);
	screen.press(Message::CatalogRootOnly);
	CHECK(count() == 3);
}
}	 // namespace

TEST_CASE("An archived-only catalog can be reopened without typing a query",
		  "[ui][catalog]") {
	ScreenHarness screen;
	auto input					 = many_records(1);
	input.items[0].record.status = domain::ItemStatus::Archived;
	input.storages[0].record.lifecycle_status =
		domain::StorageLifecycleStatus::Archived;
	screen.load(std::move(input));
	screen.draw(&ui::ScreenRenderer::build_catalog_content);
	CHECK(screen.find(Message::CatalogResetSearch) == nullptr);
	screen.press(Message::CatalogIncludeArchived);
	screen.draw(&ui::ScreenRenderer::build_catalog_content);
	CHECK(screen.children<ui::PreviewCardButtonComponent>().size() == 1);
	CHECK(screen.children<ui::CompactStorageCardButtonComponent>().size() == 1);
	CHECK(screen.filters.applied == screen.filters.draft);
}
