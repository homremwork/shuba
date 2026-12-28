#include "ScreenHarness.hpp"
#include "UI/View/ScreenText.hpp"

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

TEST_CASE(
	"Storage filters combine types, direct parent, archive and photos "
	"independently",
	"[ui][storage][filters]") {
	using D		= ui::RootDestination;
	using Photo = catalog::SearchPhotoPresenceFilter;
	for (auto language :
		 {localization::Language::English, localization::Language::Russian}) {
		ScreenHarness screen(language);
		auto input						   = many_records(5);
		auto& stores					   = input.storages;
		stores[0].record.storage_type	   = "Room";
		stores[0].record.display_name	   = "Bedroom";
		stores[1].record.storage_type	   = "Drawer";
		stores[1].record.display_name	   = "Desk";
		stores[1].record.parent_storage_id = stores[0].record.id;
		stores[2].record.storage_type	   = "BOX";
		stores[2].record.parent_storage_id = stores[0].record.id;
		stores[3].record.storage_type	   = "box";
		stores[3].record.parent_storage_id = stores[1].record.id;
		stores[4].record.storage_type	   = "box";
		stores[4].record.parent_storage_id = stores[0].record.id;
		stores[4].record.lifecycle_status =
			domain::StorageLifecycleStatus::Archived;
		const auto room = stores[0].record.id;
		const auto desk = stores[1].record.id;
		screen.load(std::move(input));
		screen.route.destination	= D::Storages;
		auto& state					= screen.filters;
		state.applied.categories	= {"clothing"};
		state.storage_filters.order = catalog::SearchOrder::Name;
		state.storage_list.visible	= 48;
		auto& draft					= state.storage_draft;
		state.open_panel(D::Storages);
		const auto draw = [&] {
			screen.draw(&ui::ScreenRenderer::build_storages_content);
		};
		const auto press = [&](juce::String label) {
			CAPTURE(label.toStdString());
			for (auto* button : screen.children<juce::Button>()) {
				if (button->getButtonText() == label) {
					const auto on_click = button->onClick;
					REQUIRE(on_click);
					on_click();
					draw();
					return;
				}
			}
			FAIL("Missing filter choice");
		};
		const auto results = [&] {
			return catalog::count_storage_matches(screen.session.search_index,
												  screen.query, draft);
		};
		draw();
		CHECK(screen.children<ui::PreviewCardButtonComponent>().empty());
		CHECK(results() == 4);
		CHECK_FALSE(ui::has_storage_filters(state.storage_filters));
		const auto buttons = screen.children<juce::Button>();
		CHECK(std::ranges::count_if(buttons, [](const auto* b) {
			return b->getButtonText().equalsIgnoreCase("box");
		}) == 1);
		press("BOX");
		CHECK(results() == 2);
		press("Drawer");
		CHECK(results() == 3);
		press("Bedroom");
		CHECK_FALSE(draft.root_only);
		CHECK(draft.parent_storage_id == room);
		CHECK(results() == 2);
		press(ui::storage_path(screen.session.repository, desk, screen.loc));
		CHECK(results() == 1);
		CHECK(draft.parent_storage_id == desk);
		press("Bedroom");
		screen.press(Message::CatalogIncludeArchived);
		draw();
		CHECK(results() == 3);
		press(ui::juce_text(screen.loc.photo_filter_label(Photo::HasPhotos)));
		CHECK(results() == 0);
		press(ui::juce_text(screen.loc.photo_filter_label(Photo::NoPhotos)));
		CHECK(results() == 3);
		screen.query = "Box";
		CHECK(results() == 2);
		CHECK_FALSE(ui::has_storage_filters(state.storage_filters));
		CHECK(state.storage_list.visible == 48);
		state.apply_draft(D::Storages);
		REQUIRE(ui::has_storage_filters(state.storage_filters));
		CHECK(state.storage_list.visible == ui::ResultListState::page_size);
		CHECK_FALSE(state.panel_visible);
		draw();
		CHECK(screen.children<ui::PreviewCardButtonComponent>().size() == 2);
		state.open_panel(D::Storages);
		screen.filters.storage_choices.query = "old";
		state.clear_draft(D::Storages);
		CHECK(state.storage_choices.query.empty());
		CHECK(draft.order == catalog::SearchOrder::Name);
		CHECK_FALSE(ui::has_storage_filters(draft));
		state.close_panel();
		CHECK(state.storage_filters.parent_storage_id == room);
		CHECK(state.storage_filters.storage_types.size() == 2);
		CHECK(state.storage_filters.photo_presence == Photo::NoPhotos);
		CHECK(state.storage_filters.include_archived);
		screen.query.clear();
		draw();
		screen.press(Message::CatalogRootOnly);
		CHECK_FALSE(state.storage_filters.parent_storage_id);
		CHECK(state.storage_filters.root_only);
		state.open_panel(D::Storages);
		draw();
		press("Bedroom");
		CHECK_FALSE(draft.root_only);
		CHECK(draft.parent_storage_id == room);
		screen.press(Message::CatalogStorageAny);
		CHECK_FALSE(draft.root_only);
		CHECK_FALSE(draft.parent_storage_id);
		state.clear_draft(D::Storages);
		state.apply_draft(D::Storages);
		CHECK_FALSE(ui::has_storage_filters(state.storage_filters));
		CHECK(state.storage_filters.order == catalog::SearchOrder::Name);
		CHECK(state.applied.categories == std::vector<std::string>{"clothing"});
	}
}

TEST_CASE("Storages with only archived records have an immediate way back",
		  "[ui][storage][filters]") {
	ScreenHarness screen;
	auto input = many_records(2);
	for (auto& storage : input.storages)
		storage.record.lifecycle_status =
			domain::StorageLifecycleStatus::Archived;
	screen.load(std::move(input));
	screen.route.destination = ui::RootDestination::Storages;
	screen.draw(&ui::ScreenRenderer::build_storages_content);
	CHECK_FALSE(screen.find(Message::CatalogResetSearch));
	CHECK(screen.children<ui::PreviewCardButtonComponent>().empty());
	screen.press(Message::CatalogIncludeArchived);
	screen.draw(&ui::ScreenRenderer::build_storages_content);
	CHECK(screen.children<ui::PreviewCardButtonComponent>().size() == 2);
}

namespace {
void check_filter_buttons(ScreenHarness& screen, int count) {
	const auto groups = screen.children<ui::ActiveFiltersComponent>();
	if (count == 0) {
		CHECK(groups.empty());
		return;
	}
	REQUIRE(groups.size() == 1);
	auto& group = *groups.front();
	CHECK(group.getTitle().isNotEmpty());
	REQUIRE(group.getNumChildComponents() == count);
	const auto measured = group.preferred_height(group.getWidth());
	CHECK(group.getChildComponent(count - 1)->getBottom() == measured);
	CHECK(group.getHeight() >= measured);
	CHECK(group.getHeight() < measured + 44);
	for (auto* child : group.getChildren()) {
		auto* button = dynamic_cast<juce::TextButton*>(child);
		REQUIRE(button);
		REQUIRE(button->onClick);
		CHECK(button->getTitle().isNotEmpty());
		CHECK(button->getDescription().isNotEmpty());
		CHECK(button->getWidth() >= 44);
		CHECK(button->getHeight() >= 44);
		CHECK(group.getLocalBounds().contains(button->getBounds()));
		for (auto* other : group.getChildren())
			if (other != button)
				CHECK_FALSE(other->getBounds().intersects(button->getBounds()));
	}
}

void clear_filter(ScreenHarness& screen, Message description) {
	const auto groups = screen.children<ui::ActiveFiltersComponent>();
	REQUIRE(groups.size() == 1);
	const auto label = ui::juce_text(screen.loc.text(description));
	for (auto* child : groups.front()->getChildren()) {
		if (child->getDescription() == label) {
			auto* button = dynamic_cast<juce::TextButton*>(child);
			REQUIRE(button);
			const auto press = button->onClick;
			REQUIRE(press);
			press();
			return;
		}
	}
	FAIL("Missing filter button " << label.toStdString());
}
}	 // namespace

TEST_CASE(
	"Catalog filters wrap and can be removed without disturbing search or "
	"sorting",
	"[ui][catalog][filters]") {
	using Photo	 = catalog::SearchPhotoPresenceFilter;
	using Status = domain::ItemStatus;
	for (auto language :
		 {localization::Language::English, localization::Language::Russian}) {
		ScreenHarness screen(language, 286);
		screen.load(many_records(4));
		screen.query					= "Coat";
		auto& state						= screen.filters;
		state.order						= catalog::SearchOrder::Name;
		state.catalog_list.visible		= 96;
		state.storage_filters.root_only = true;
		auto& items						= state.applied;
		items = {.categories = {"clothing", std::string(220, 'W'), "boots"},
				 .statuses	 = {Status::Draft, Status::Planned},
				 .storage_id = record_id(4),
				 .include_nested_storage = false,
				 .photo_presence		 = Photo::NoPhotos};
		int changes				   = 0;
		screen.actions.refresh_all = [&] { ++changes; };
		const auto show			   = [&](int expected) {
			   screen.draw(&ui::ScreenRenderer::build_catalog_content);
			   check_filter_buttons(screen, expected);
			   CHECK(screen.query == "Coat");
			   CHECK(state.order == catalog::SearchOrder::Name);
			   CHECK(state.storage_filters.root_only);
			   CHECK_FALSE(state.panel_visible);
		};
		show(6);
		auto* group = screen.children<ui::ActiveFiltersComponent>().front();
		CHECK(group->preferred_height(group->getWidth())
			  > group->preferred_height(760));
		clear_filter(screen, Message::FilterClearStatus);
		CHECK(items.statuses == std::vector<Status>{Status::Planned});
		CHECK(state.draft == items);
		CHECK(items.categories.size() == 3);
		CHECK(state.catalog_list.visible == ui::ResultListState::page_size);
		show(5);
		clear_filter(screen, Message::CatalogStorageIncludeNested);
		CHECK(items.include_nested_storage);
		CHECK(items.storage_id == record_id(4));
		show(4);
		clear_filter(screen, Message::FilterClearCategory);
		CHECK(items.categories.empty());
		CHECK(items.photo_presence == Photo::NoPhotos);
		show(3);
		clear_filter(screen, Message::FilterClearPhoto);
		CHECK(items.photo_presence == Photo::Any);
		show(2);
		clear_filter(screen, Message::FilterClearLocation);
		CHECK_FALSE(items.storage_id);
		show(1);
		clear_filter(screen, Message::FilterClearStatus);
		show(0);
		CHECK(changes == 6);
		CHECK(screen.children<ui::PreviewCardButtonComponent>().size() == 4);
		items = {.include_archived = true, .storage_unassigned_only = true};
		show(2);
		clear_filter(screen, Message::FilterExcludeArchive);
		CHECK_FALSE(items.include_archived);
		show(1);
		clear_filter(screen, Message::FilterClearLocation);
		CHECK_FALSE(ui::has_catalog_filters(items));
		items = {.storage_id = record_id(4), .include_nested_storage = false};
		show(2);
		clear_filter(screen, Message::FilterClearLocation);
		CHECK(items.include_nested_storage);
		show(0);
	}
}

TEST_CASE(
	"Storage filter buttons leave the two immediate toggles and catalog intact",
	"[ui][storage][filters]") {
	for (auto language :
		 {localization::Language::English, localization::Language::Russian}) {
		ScreenHarness screen(language, 286);
		screen.load(many_records(4));
		screen.route.destination			  = ui::RootDestination::Storages;
		screen.query						  = "Box";
		auto& state							  = screen.filters;
		state.applied.storage_unassigned_only = true;
		state.storage_list.visible			  = 72;
		auto& places						  = state.storage_filters;
		places								  = {
										   .storage_types	  = {"shelf", "box", "cabinet"},
										   .parent_storage_id = record_id(4),
										   .include_archived  = true,
										   .photo_presence = catalog::SearchPhotoPresenceFilter::BrokenPhotos,
										   .order		   = catalog::SearchOrder::OldestUpdated};
		const auto show = [&](int expected) {
			screen.draw(&ui::ScreenRenderer::build_storages_content);
			check_filter_buttons(screen, expected);
			CHECK(screen.query == "Box");
			CHECK(places.order == catalog::SearchOrder::OldestUpdated);
			CHECK(places.include_archived);
			CHECK(state.applied.storage_unassigned_only);
			CHECK(screen.find(Message::CatalogRootOnly));
			CHECK(screen.find(Message::CatalogIncludeArchived));
		};
		show(3);
		clear_filter(screen, Message::StorageFilterClearParent);
		CHECK(state.storage_list.visible == ui::ResultListState::page_size);
		CHECK_FALSE(places.parent_storage_id);
		CHECK(places.storage_types.size() == 3);
		CHECK(state.storage_draft == places);
		show(2);
		clear_filter(screen, Message::StorageFilterClearTypes);
		CHECK(places.storage_types.empty());
		show(1);
		clear_filter(screen, Message::FilterClearPhoto);
		CHECK(places.photo_presence == catalog::SearchPhotoPresenceFilter::Any);
		show(0);
		CHECK(screen.children<ui::PreviewCardButtonComponent>().size() == 4);
	}
}
