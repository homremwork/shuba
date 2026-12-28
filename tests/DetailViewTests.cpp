#include "ScreenHarness.hpp"
#include "UI/View/ScreenText.hpp"

#include <algorithm>
#include <cstdint>
#include <limits>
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

void show_item(ScreenHarness& screen) {
	screen.route.destination	  = ui::RootDestination::ItemDetail;
	screen.route.selected_item_id = id("item");
	screen.draw(&ui::ScreenRenderer::build_item_detail_content);
}

TEST_CASE(
	"Detail rows wrap long URLs, multi-line notes and Russian labels at the "
	"available width",
	"[ui][details]") {
	ScreenHarness screen(localization::Language::Russian, 276);
	const auto url	 = "https://example.test/" + std::string(320, 'w');
	const auto notes = "Первая строка\nВторая строка\n" + std::string(400, 'x');
	const auto name	 = "Платье из льна с вышивкой " + std::string(100, 'Q');
	screen.load(
		{.items = {
			 {.record = {
				  .id			= id("item"),
				  .display_name = name,
				  .category		= "Одежда",
				  .tags			= {{"цвет", "зелёный"}},
				  .notes		= notes,
				  .listing		= {.marketplace = "Шкаф",
								   .url			= url,
								   .listed_on	= domain::BusinessDate{"2024-02-29"},
								   .price		= domain::MoneyAmount{150, 0, "BYN"},
								   .note		= "Резерв"},
				  .acquisition	= {.source = "Магазин",
								   .acquired_on =
									   domain::BusinessDate{"2024-01-21"},
								   .cost = domain::MoneyAmount{20, 0, "BYN"}},
				  .finance		= {
						   .original_price	= domain::MoneyAmount{180, 0, "BYN"},
						   .real_sale_price = domain::MoneyAmount{115, 0, "BYN"},
						   .expenses_total	= domain::MoneyAmount{3, 0, "BYN"}}}}}});
	show_item(screen);
	auto headings = screen.children<ui::DetailHeadingComponent>();
	REQUIRE(headings.size() == 1);
	CHECK(headings.front()->getTitle() == ui::juce_text(name));
	CHECK(headings.front()->getHeight() > 75);
	auto groups = screen.children<ui::PropertyGroupComponent>();
	REQUIRE(groups.size() == 3);
	const auto listing = groups[0]->getTitle();
	const auto finance = groups[1]->getTitle();
	for (const auto& value : std::vector<std::string>{"Шкаф", url, "2024-02-29",
													  "150 BYN", "Резерв"})
		CHECK(listing.contains(ui::juce_text(value)));
	for (const auto& value : {"Магазин", "2024-01-21", "20 BYN", "180 BYN",
							  "115 BYN", "3 BYN", "92 BYN"})
		CHECK(finance.contains(ui::juce_text(value)));
	CHECK(groups[2]->getTitle().contains(ui::juce_text("зелёный")));
	REQUIRE(groups[0]->getHeight() > 320);
	const auto labels = screen.children<ui::TextRowComponent>();
	const auto note	  = std::ranges::find_if(labels, [&](auto* row) {
		  return row->getTitle() == ui::juce_text(notes);
	  });
	REQUIRE(note != labels.end());
	const auto narrow_height = (*note)->getHeight();
	CHECK(narrow_height > 240);
	const auto initial = screen.content.getHeight();
	screen.content.setSize(610, initial);
	CHECK((*note)->getHeight() < narrow_height);
	CHECK(screen.content.getHeight() < initial);
	screen.content.setSize(276, 1);
	CHECK(screen.content.getHeight() == initial);
	int bottom{};
	for (auto* child : screen.content.getChildren()) {
		CHECK(child->getY() >= bottom);
		bottom = child->getBottom();
		CHECK(bottom <= screen.content.getHeight());
	}
}

TEST_CASE(
	"Item details link to the assigned path and explain missing storage "
	"without an invalid action",
	"[ui][details]") {
	ScreenHarness screen;
	catalog::CatalogRepositoryInput input{
		.items	  = {{.record = {.id		   = id("item"),
								 .display_name = "Coat",
								 .storage_id   = id("shelf")}}},
		.storages = {{.record = {.id				= id("shelf"),
								 .display_name		= "Shelf",
								 .parent_storage_id = id("home")}},
					 {.record = {.id = id("home"), .display_name = "Home"}}}};
	screen.load(input);
	std::optional<core::StableIdentifier> selected;
	screen.actions.open_storage_detail = [&](auto value) { selected = value; };
	screen.actions.open_existing_item_form = [&](auto value) {
		selected = value;
	};
	show_item(screen);
	screen.press(Message::EntityActionEditItem);
	CHECK(selected == id("item"));
	auto links		 = screen.children<ui::RowButtonComponent>();
	const auto shelf = std::ranges::find_if(links, [](auto* row) {
		return row->getButtonText() == "Home / Shelf";
	});
	REQUIRE(shelf != links.end());
	(*shelf)->onClick();
	CHECK(selected == id("shelf"));
	CHECK(screen.children<ui::PhotoCarouselComponent>().empty());
	CHECK(screen.children<ui::PropertyGroupComponent>().empty());
	CHECK(screen.find(Message::DetailsExportPhoto) == nullptr);
	CHECK(screen.find(Message::PhotoAdd) != nullptr);
	input.storages.clear();
	screen.load(std::move(input));
	show_item(screen);
	CHECK(screen.children<ui::RowButtonComponent>().size() == 2);
	const auto warnings = screen.children<ui::TextRowComponent>();
	REQUIRE(warnings.size() == 1);
	CHECK(warnings.front()->getTitle()
		  == ui::juce_text(screen.loc.text(Message::DetailsMissingStorage)));
}

TEST_CASE(
	"A broken selection cannot export a different photo, and the next slide "
	"wraps",
	"[ui][details][photos]") {
	ScreenHarness screen;
	screen.load(
		{.items	 = {{.record = {.id = id("item"), .display_name = "Coat"}}},
		 .photos = {{.record = {.id		  = id("main"),
								.owner_id = id("item"),
								.is_main  = true}},
					{.record = {.id			= id("missing"),
								.owner_id	= id("item"),
								.sort_order = 1}}},
		 .media	 = {.readable_photo_media_files = {"media/photos/main.jxl"}}});
	std::optional<core::StableIdentifier> exported;
	std::optional<core::StableIdentifier> viewed;
	screen.actions.request_export_photo = [&](const auto& value) {
		exported = value;
	};
	screen.actions.open_photo_viewer = [&](const auto&, const auto& value) {
		viewed = value;
	};
	show_item(screen);
	auto slides = screen.children<ui::PhotoCarouselComponent>();
	REQUIRE(slides.size() == 1);
	CHECK(slides.front()->slide_count() == 2);
	CHECK(slides.front()->selected_index() == 0);
	screen.press(Message::DetailsExportPhoto);
	CHECK(exported == id("main"));
	screen.press(Message::Next);
	show_item(screen);
	REQUIRE(screen.route.selected_photo_id == id("missing"));
	CHECK(screen.find(Message::DetailsExportPhoto) == nullptr);
	screen.press(Message::PhotoActionOpenViewer);
	CHECK(viewed == id("missing"));
	screen.press(Message::Next);
	show_item(screen);
	CHECK(screen.route.selected_photo_id == id("main"));
	CHECK(screen.find(Message::DetailsExportPhoto) != nullptr);
	screen.press(Message::Previous);
	CHECK(screen.route.selected_photo_id == id("missing"));
}

TEST_CASE("Carousel asks for at most three previews, regardless of album size",
		  "[ui][details][photos]") {
	ScreenHarness screen;
	catalog::CatalogRepositoryInput input{
		.items = {{.record = {.id = id("item"), .display_name = "Coat"}}}};
	for (int i = 0; i < 120; ++i) {
		const auto key = "picture-" + std::to_string(i);
		input.photos.push_back({.record = {.id		   = id(key),
										   .owner_id   = id("item"),
										   .sort_order = i,
										   .is_main	   = i == 0}});
		input.media.readable_photo_media_files.push_back("media/photos/" + key
														 + ".jxl");
	}
	screen.load(std::move(input));
	std::vector<std::string> requests;
	screen.actions.request_internal_preview = [&](auto photo, auto, auto) {
		requests.push_back(photo.value());
	};
	show_item(screen);
	CHECK(requests
		  == std::vector<std::string>{"picture-0", "picture-1", "picture-119"});
	requests.clear();
	screen.press(Message::Next);
	show_item(screen);
	CHECK(requests
		  == std::vector<std::string>{"picture-1", "picture-2", "picture-0"});
}

TEST_CASE(
	"Storage contents page and sort independently from the catalog, including "
	"nested and archived records",
	"[ui][details]") {
	ScreenHarness screen;
	catalog::CatalogRepositoryInput input{
		.storages = {{.record = {.id		   = id("parent"),
								 .display_name = "Home",
								 .storage_type = "House",
								 .location	   = "Hall",
								 .tags		   = {{"Shelf", "Blue"}},
								 .notes		   = "Label on front"}}}};
	for (int i = 0; i < 28; ++i)
		input.storages.push_back(
			{.record = {.id				   = id("box-" + std::to_string(i)),
						.display_name	   = "Box " + std::to_string(i),
						.parent_storage_id = id("parent"),
						.lifecycle_status =
							i == 27 ? domain::StorageLifecycleStatus::Archived
									: domain::StorageLifecycleStatus::Active}});
	for (int i = 0; i < 52; ++i)
		input.items.push_back(
			{.record = {.id			  = id("record-" + std::to_string(i)),
						.display_name = "Item " + std::to_string(i),
						.category	  = "Jackets",
						.storage_id	  = i < 2 ? id("parent") : id("box-1"),
						.status		  = i == 1 ? domain::ItemStatus::Archived
											   : domain::ItemStatus::Draft}});
	screen.load(std::move(input));
	screen.route.destination		 = ui::RootDestination::StorageDetail;
	screen.route.selected_storage_id = id("parent");
	const auto draw					 = [&] {
		 screen.draw(&ui::ScreenRenderer::build_storage_detail_content);
	};
	const auto items = [&] {
		return screen.children<ui::PreviewCardButtonComponent>().size();
	};
	draw();
	REQUIRE(screen.children<ui::PropertyGroupComponent>().size() == 2);
	CHECK(screen.children<ui::CompactStorageCardButtonComponent>().size()
		  == 12);
	CHECK(items() == 24);
	screen.press(Message::CatalogShowMore);
	draw();
	CHECK(items() == 48);
	screen.press(Message::CatalogShowMore);
	draw();
	CHECK(items() == 51);
	screen.press(Message::CatalogSortTitle);
	draw();
	screen.press(Message::CatalogSortName);
	draw();
	CHECK(screen.route.storage_detail.item_order == catalog::SearchOrder::Name);
	CHECK(screen.filters.order == catalog::SearchOrder::BestMatch);
	CHECK(items() == 24);
	screen.press(Message::DetailsNested);
	draw();
	CHECK(items() == 1);
	screen.press(Message::CatalogIncludeArchived);
	draw();
	CHECK(items() == 2);
	screen.press(Message::CatalogViewAll);
	draw();
	CHECK(screen.children<ui::CompactStorageCardButtonComponent>().empty());
	CHECK(items() == 24 + 2);
	screen.press(Message::CatalogShowMore);
	draw();
	CHECK(items() == 28 + 2);
	screen.press(Message::DetailsCollapse);
	draw();
	CHECK(items() == 2);
	std::optional<core::StableIdentifier> target;
	screen.actions.open_new_item_form = [&](auto storage) { target = storage; };
	draw();
	screen.press(Message::CatalogStorageAddItem);
	CHECK(target == id("parent"));
}
}	 // namespace

TEST_CASE("A failed preview suppresses JPEG export even when the file exists",
		  "[ui][details][photos]") {
	ScreenHarness screen;
	screen.load(
		{.items	 = {{.record = {.id = id("item"), .display_name = "Coat"}}},
		 .photos = {{.record = {.id		  = id("main"),
								.owner_id = id("item"),
								.is_main  = true}}},
		 .media	 = {.readable_photo_media_files = {"media/photos/main.jxl"}}});
	screen.actions.preview_failure_message = [](const auto&) {
		return juce::String{"Decode failed"};
	};
	show_item(screen);
	CHECK(screen.find(Message::DetailsExportPhoto) == nullptr);
	CHECK(screen.find(Message::PhotoActionOpenViewer) != nullptr);
	CHECK(screen.find(Message::PhotoAdd) != nullptr);
	CHECK(screen.find(Message::Previous) == nullptr);
	CHECK(screen.find(Message::Next) == nullptr);
}

TEST_CASE(
	"Detail and editor profit labels distinguish missing, mixed and "
	"overflowing amounts",
	"[ui][details][finance]") {
	ScreenHarness screen(localization::Language::Russian, 276);
	domain::AcquisitionData acquisition{.cost =
											domain::MoneyAmount{2, 0, "EUR"}};
	domain::FinanceData finance{.real_sale_price =
									domain::MoneyAmount{50, 0, "EUR"}};
	const auto check_warning = [&](Message reason) {
		const auto result =
			ui::profit_summary(acquisition, finance, screen.loc);
		CHECK_FALSE(result.available);
		CHECK(result.value == screen.loc.text(reason));
	};
	check_warning(Message::FormsProfitHint);
	finance.expenses_total = domain::MoneyAmount{2, 0, "BYN"};
	check_warning(Message::FormsProfitCurrency);
	finance.expenses_total = domain::MoneyAmount{2, 0, "EUR"};
	const auto profit = ui::profit_summary(acquisition, finance, screen.loc);
	CHECK(profit.available);
	CHECK(profit.value == "46 EUR");
	acquisition.cost =
		domain::MoneyAmount{std::numeric_limits<std::int64_t>::max(), 0, "EUR"};
	finance.expenses_total = acquisition.cost;
	check_warning(Message::FormsProfitOverflow);
}
