#include "ScreenHarness.hpp"
#include "UI/View/ScreenText.hpp"

#include <algorithm>
#include <string>

namespace {
using namespace shuba;
using test_support::ScreenHarness;
using Message = localization::MessageId;

[[nodiscard]] core::StableIdentifier id(std::string name) {
	return core::StableIdentifier::try_create_file_safe(std::move(name))
		.value();
}

[[nodiscard]] catalog::CatalogRepositoryInput sample_catalog() {
	return {
		.items	  = {{.record = {.id		   = id("coat"),
								 .display_name = "Coat",
								 .category	   = "Jackets",
								 .tags = {{"material", "linen"}, {"size", "M"}}}},
					 {.record = {.id		   = id("hat"),
								 .display_name = "Hat",
								 .category	   = "Hats",
								 .timestamps   = {.updated_at =
													  core::EpochMilliseconds{
													  1000}}}}},
		.storages = {{.record = {.id		   = id("home"),
								 .display_name = "Home",
								 .storage_type = "building"}},
					 {.record = {.id				= id("shelf"),
								 .display_name		= "Shelf",
								 .storage_type		= "shelf",
								 .parent_storage_id = id("home")}},
					 {.record = {.id				= id("box"),
								 .display_name		= "Box",
								 .storage_type		= "box",
								 .parent_storage_id = id("shelf")}},
					 {.record = {.id		   = id("spare"),
								 .display_name = "Spare room",
								 .storage_type = "room"}}}};
}

void press_label(ScreenHarness& screen, const juce::String& label) {
	const auto buttons = screen.children<juce::Button>();
	const auto found   = std::ranges::find_if(buttons, [&](auto* button) {
		  return button->getButtonText() == label;
	  });
	CAPTURE(label.toStdString());
	REQUIRE(found != buttons.end());
	REQUIRE((*found)->isEnabled());
	const auto action = (*found)->onClick;
	REQUIRE(action);
	action();
}

TEST_CASE(
	"Creation forms expose persistent labelled inputs and report each missing "
	"value",
	"[ui][forms]") {
	for (auto lang :
		 {localization::Language::English, localization::Language::Russian}) {
		ScreenHarness screen{lang, 284};
		screen.load({});
		screen.item.errors = {.name = true, .classification = true, .tag = 0};
		screen.item.draft.tags = {{"", "linen"}};
		const auto draw		   = [&] {
			   screen.draw(&ui::ScreenRenderer::build_item_form_content);
		};
		draw();
		CHECK(screen.children<ui::PhotoCarouselComponent>().empty());
		REQUIRE(screen.find(Message::PhotoAdd));
		CHECK(screen.find(Message::PhotoAdd)->getHeight() >= 44);
		CHECK_FALSE(screen.find(Message::FormsSuggestedCategories));
		auto& editors = screen.editors;
		CHECK(editors.item_name_editor.getTitle()
			  == ui::juce_text(screen.loc.text(Message::FormsItemDisplayName)));
		CHECK(editors.item_name_editor.getDescription()
			  == ui::juce_text(screen.loc.text(Message::FormsNameRequired)));
		CHECK(
			editors.item_category_editor.getDescription()
			== ui::juce_text(screen.loc.text(Message::FormsCategoryRequired)));
		REQUIRE(editors.invalid_tag_key != nullptr);
		CHECK(editors.invalid_tag_key->getDescription()
			  == ui::juce_text(screen.loc.text(Message::FormsTagKeyRequired)));
		for (auto* editor : screen.children<juce::TextEditor>()) {
			CAPTURE(editor->getTitle().toStdString());
			CHECK(editor->getTitle().isNotEmpty());
			CHECK(editor->getHeight() >= 44);
			CHECK(editor->getWidth() >= 70);
			CHECK(editor->getParentComponent()->getLocalBounds().contains(
				editor->getBounds()));
		}
		editors.item_name_editor.setText("Partially entered",
										 juce::dontSendNotification);
		editors.item_notes_editor.setText("first\nsecond",
										  juce::dontSendNotification);
		screen.item.errors = {};
		draw();
		CHECK(editors.invalid_tag_key == nullptr);
		CHECK(editors.item_name_editor.getDescription().isEmpty());
		CHECK(editors.item_name_editor.getText() == "Partially entered");
		CHECK(editors.item_notes_editor.getText() == "first\nsecond");
		screen.storage.errors = {.name = true, .classification = true};
		screen.draw(&ui::ScreenRenderer::build_storage_form_content);
		CHECK(editors.storage_name_editor.getDescription()
			  == ui::juce_text(screen.loc.text(Message::FormsNameRequired)));
		CHECK(editors.storage_type_editor.getDescription()
			  == ui::juce_text(screen.loc.text(Message::FormsTypeRequired)));
	}
}

TEST_CASE(
	"Storage links show paths and exclude the current subtree from reparenting",
	"[ui][forms]") {
	ScreenHarness screen;
	screen.load(sample_catalog());
	screen.storage.mode						  = ui::FormMode::Edit;
	screen.storage.draft.existing_id		  = id("home");
	screen.storage.parent_candidates_expanded = true;
	screen.route.destination = ui::RootDestination::StorageForm;
	const auto draw			 = [&] {
		 screen.draw(&ui::ScreenRenderer::build_storage_form_content);
	};
	draw();
	const auto choices = screen.children<ui::TouchSafeTextButton>();
	REQUIRE(choices.size() == 2);
	CHECK(choices.front()->getToggleState());
	CHECK(choices.back()->getButtonText() == "Spare room");
	press_label(screen, "Spare room");
	CHECK(screen.storage.draft.parent_storage_id == id("spare"));
	CHECK_FALSE(screen.storage.parent_candidates_expanded);
	draw();
	screen.press(Message::FormsArchiveSwitch);
	CHECK(screen.storage.draft.lifecycle_status
		  == domain::StorageLifecycleStatus::Archived);
	CHECK_FALSE(
		domain::is_archived(screen.session.repository.storages.front().record));
	screen.storage.archive_warning_acknowledged = true;
	draw();
	screen.press(Message::FormsArchiveSwitch);
	CHECK(screen.storage.draft.lifecycle_status
		  == domain::StorageLifecycleStatus::Active);
	CHECK_FALSE(screen.storage.archive_warning_acknowledged);
	screen.route.destination				= ui::RootDestination::ItemForm;
	screen.item.storage_candidates_expanded = true;
	screen.draw(&ui::ScreenRenderer::build_item_form_content);
	press_label(screen, "Home / Shelf / Box");
	CHECK(screen.item.draft.storage_id == id("box"));
	CHECK_FALSE(screen.item.storage_candidates_expanded);
}

TEST_CASE(
	"Form suggestions preserve custom values and bulk tag clearing requires "
	"confirmation",
	"[ui][forms]") {
	ScreenHarness screen;
	screen.load(sample_catalog());
	screen.route.destination = ui::RootDestination::ItemForm;
	const auto draw			 = [&] {
		 screen.draw(&ui::ScreenRenderer::build_item_form_content);
	};
	screen.editors.item_category_editor.setText("Custom",
												juce::dontSendNotification);
	draw();
	screen.press(Message::FormsSuggestedCategories);
	draw();
	CHECK(screen.editors.item_category_editor.getText() == "Custom");
	const auto suggestions = screen.children<ui::TouchSafeTextButton>();
	REQUIRE(suggestions.size() >= 2);
	CHECK(suggestions.front()->getButtonText() == "Hats");
	press_label(screen, "Jackets");
	CHECK(screen.editors.item_category_editor.getText() == "Jackets");
	CHECK_FALSE(screen.item.category_candidates_expanded);
	draw();
	screen.press(Message::FormsTagsAddRow);
	REQUIRE(screen.item.draft.tags.size() == 1);
	screen.item.draft.tags.front().value = "wool";
	draw();
	screen.press(Message::FormsTagSuggestions);
	draw();
	press_label(screen, "material");
	REQUIRE(screen.item.draft.tags.size() == 1);
	CHECK(screen.item.draft.tags.front().key == "material");
	CHECK(screen.item.draft.tags.front().value == "wool");
	draw();
	screen.press(Message::FormsTagsAddRow);
	draw();
	screen.press(Message::FormsTagsClearAll);
	REQUIRE(screen.item.draft.tags.size() == 2);
	draw();
	screen.press(Message::FormsTagKeep);
	CHECK_FALSE(screen.item.confirm_clear_tags);
	CHECK(screen.item.draft.tags.size() == 2);
	draw();
	screen.press(Message::FormsTagsClearAll);
	draw();
	screen.press(Message::FormsTagsClearAll);
	CHECK(screen.item.draft.tags.empty());
	draw();
	CHECK_FALSE(screen.find(Message::FormsTagsClearAll));
}

TEST_CASE(
	"Currency suggestions fit narrow price fields and never replace a saved "
	"label",
	"[ui][forms][settings][currency]") {
	using Target = ui::GuideTarget;
	for (const auto language :
		 {localization::Language::English, localization::Language::Russian}) {
		ScreenHarness screen(language, 258);
		screen.load({});
		screen.session.settings.default_currency = "руб.";
		screen.route.destination	 = ui::RootDestination::ItemForm;
		screen.item.listing_expanded = true;
		screen.item.finance_expanded = true;
		screen.editors.listing_price.load({"75", ""});
		screen.editors.acquisition_cost.load({"12.50", ""});
		screen.editors.sale_price.load({"120", "EUR"});
		screen.editors.original_price.load({"", ""});
		screen.editors.expenses.load({"3", " "});
		const auto shortcut = [&](Target target) -> juce::Button* {
			auto* row = ui::find_guide_target(screen.content, target);
			REQUIRE(row);
			return dynamic_cast<juce::Button*>(
				ui::find_guide_target(*row, Target::CurrencyShortcut));
		};
		screen.draw(&ui::ScreenRenderer::build_item_form_content);
		CHECK_FALSE(shortcut(Target::OriginalPrice));
		CHECK_FALSE(shortcut(Target::SalePrice));
		for (const auto target :
			 {Target::AskingPrice, Target::AcquisitionCost, Target::Expenses}) {
			auto* button = shortcut(target);
			REQUIRE(button);
			CHECK(button->getTitle()
				  == ui::juce_text(screen.loc.currency_shortcut("руб.")));
			CHECK(button->getWidth() >= 44);
			CHECK(button->getHeight() >= 44);
			auto& row = *button->getParentComponent();
			CHECK(row.getLocalBounds().contains(button->getBounds()));
			for (auto* editor : row.getChildren()) {
				if (!dynamic_cast<juce::TextEditor*>(editor))
					continue;
				CHECK(editor->getWidth() >= 68);
				CHECK(row.getLocalBounds().contains(editor->getBounds()));
				CHECK_FALSE(
					editor->getBounds().intersects(button->getBounds()));
			}
			const auto use = button->onClick;
			use();
			CHECK_FALSE(shortcut(target));
		}
		const auto input = screen.editors.finance_fields();
		CHECK(input.listing_price == ui::MoneyInput{"75", "руб."});
		CHECK(input.acquisition_cost == ui::MoneyInput{"12.50", "руб."});
		CHECK(input.sale_price == ui::MoneyInput{"120", "EUR"});
		CHECK(input.expenses == ui::MoneyInput{"3", "руб."});
		screen.editors.expenses.load({"50", ""});
		screen.operation.state = ui::ShellOperationState::Running;
		screen.draw(&ui::ScreenRenderer::build_item_form_content);
		CHECK_FALSE(shortcut(Target::Expenses));
	}
}

TEST_CASE("JPEG presets follow manual edits and cannot change a saving form",
		  "[ui][forms][settings][quality]") {
	for (const auto language :
		 {localization::Language::English, localization::Language::Russian}) {
		ScreenHarness screen(language, 258);
		screen.route.destination = ui::RootDestination::Settings;
		screen.session.settings.jpeg_export.quality = 85;
		screen.editors.load_settings(screen.session.settings);
		screen.draw(&ui::ScreenRenderer::build_screen);
		auto& quality  = screen.editors.settings_quality;
		auto& currency = screen.editors.settings_currency;
		auto matches   = [&](const juce::String& expected) {
			  int count = 0;
			  for (auto* button : screen.children<juce::TextButton>()) {
				  if (!button->getButtonText().endsWith("%"))
					  continue;
				  CHECK(button->getToggleState()
						== (button->getButtonText() == expected));
				  CHECK(button->getHeight() >= 44);
				  CHECK(button->getWidth() >= 44);
				  ++count;
			  }
			  CHECK(count == 4);
		};
		matches("85%");
		for (const auto* value : {"37", "100", "90", "1", "abc"}) {
			quality.setText(value, false);
			quality.onTextChange();
			matches(juce::String(value) + "%");
		}
		currency.setText(ui::juce_text("€"), false);
		screen.press(Message::SettingsReset);
		CHECK(screen.editors.settings_fields()
			  == ui::CatalogSettingsFields{"BYN", "90"});
		CHECK(screen.session.settings.jpeg_export.quality == 85);
		screen.operation.state = ui::ShellOperationState::Running;
		screen.draw(&ui::ScreenRenderer::build_screen);
		CHECK_FALSE(quality.isEnabled());
		CHECK_FALSE(currency.isEnabled());
		for (const auto* button : screen.children<juce::Button>())
			CHECK_FALSE(button->isEnabled());
	}
}

TEST_CASE("A running operation freezes all form mutations", "[ui][forms]") {
	ScreenHarness screen;
	screen.load(sample_catalog());
	screen.operation.state = ui::ShellOperationState::Running;
	screen.operation.job_type =
		ui::ShellOperationJobType::ItemSaveWithPendingPhotos;
	screen.item.draft.tags = {{"size", "M"}, {"colour", "black"}};
	screen.item.category_candidates_expanded = true;
	screen.item.storage_candidates_expanded	 = true;
	screen.item.finance_expanded			 = true;
	screen.draw(&ui::ScreenRenderer::build_item_form_content);
	for (auto* editor : screen.children<juce::TextEditor>())
		CHECK_FALSE(editor->isEnabled());
	for (auto* button : screen.children<juce::Button>()) {
		CAPTURE(button->getButtonText().toStdString());
		CHECK_FALSE(button->isEnabled());
	}
}

TEST_CASE(
	"Large storage choices search both the parent and leaf without creating "
	"the whole catalog of buttons",
	"[ui][forms][choice-search]") {
	using namespace shuba;
	ScreenHarness screen{localization::Language::Russian, 284};
	catalog::CatalogRepositoryInput input;
	input.storages.push_back(
		{.record = {.id = id("house"), .display_name = "Дом"}});
	for (int i = 0; i < 103; ++i) {
		const auto number = std::to_string(i);
		input.storages.push_back(
			{.record = {.id = id("store-" + number),
						.display_name =
							i == 102 ? "Зелёный ящик" : "Storage " + number,
						.parent_storage_id = id("house")}});
	}
	screen.load(std::move(input));
	screen.item.storage_candidates_expanded = true;
	screen.route.destination				= ui::RootDestination::ItemForm;
	const auto draw							= [&] {
		screen.draw(&ui::ScreenRenderer::build_item_form_content);
	};
	draw();
	const auto full_height = screen.content.getHeight();
	const auto editors	   = screen.children<juce::TextEditor>();
	const auto query	   = std::ranges::find_if(editors, [&](auto* editor) {
		  return editor->getTitle()
				 == ui::juce_text(screen.loc.text(Message::ChoiceSearch));
	  });
	REQUIRE(query != editors.end());
	const auto input_text = [&](const juce::String& value) {
		(*query)->setText(value, juce::dontSendNotification);
		REQUIRE((*query)->onTextChange);
		(*query)->onTextChange();
	};
	REQUIRE(screen.children<ui::ChoiceListComponent>().size() == 1);
	CHECK(screen.children<juce::Button>().size() < 25);
	REQUIRE(screen.find(Message::Previous));
	CHECK_FALSE(screen.find(Message::Previous)->isEnabled());
	screen.press(Message::Next);
	CHECK(screen.item.choices.storage.page == 1);
	screen.press(Message::Previous);
	CHECK(screen.item.choices.storage.page == 0);
	input_text("no such storage");
	CHECK(screen.content.getHeight() < full_height);
	CHECK_FALSE(screen.find(Message::Next));
	screen.press(Message::Clear);
	CHECK(screen.content.getHeight() == full_height);
	CHECK((*query)->isEmpty());
	screen.press(Message::Next);
	input_text(ui::juce_text("ЯЩИК зеленый ДОМ"));
	CHECK(screen.item.choices.storage.page == 0);
	CHECK(screen.item.choices.storage.query == "ЯЩИК зеленый ДОМ");
	CHECK(screen.content.getHeight() < full_height);
	draw();
	press_label(screen, ui::juce_text("Дом / Зелёный ящик"));
	CHECK(screen.item.draft.storage_id == id("store-102"));
	CHECK_FALSE(screen.item.storage_candidates_expanded);
	draw();
	CHECK(screen.item.choices.storage.query.empty());
	CHECK(screen.children<ui::ChoiceListComponent>().empty());
}

TEST_CASE(
	"Category search preserves the active filter page and isolates the catalog "
	"search",
	"[ui][forms][choice-search]") {
	ScreenHarness screen;
	catalog::CatalogRepositoryInput input;
	for (int i = 0; i < 15; ++i) {
		const auto number = std::to_string(i);
		input.items.push_back({.record = {.id			= id("item-" + number),
										  .display_name = "Thing",
										  .category = "category-" + number}});
	}
	screen.load(std::move(input));
	screen.query				 = "original";
	screen.filters.panel_visible = true;
	const auto draw				 = [&] {
		 screen.draw(&ui::ScreenRenderer::build_filter_panel);
	};
	draw();
	screen.press(Message::Next);
	screen.press(Message::Next);
	CHECK(screen.filters.category_choices.page == 2);
	REQUIRE(screen.find(Message::Next));
	CHECK_FALSE(screen.find(Message::Next)->isEnabled());
	draw();
	CHECK(screen.filters.category_choices.page == 2);
	auto editors = screen.children<juce::TextEditor>();
	REQUIRE(editors.size() == 1);
	editors.front()->setText("category-1", juce::dontSendNotification);
	editors.front()->onTextChange();
	press_label(screen, "category-14");
	CHECK(screen.filters.draft.categories
		  == std::vector<std::string>{"category-14"});
	CHECK(screen.filters.applied.categories.empty());
	CHECK(screen.query == "original");
	draw();
	CHECK(screen.filters.category_choices.query == "category-1");
	press_label(screen, "category-14");
	CHECK(screen.filters.draft.categories.empty());
}
}	 // namespace

TEST_CASE("Archived storage paths render Unicode separators exactly once",
		  "[ui][forms][choice-search]") {
	ScreenHarness screen;
	screen.load(
		{.storages = {
			 {.record = {.id		   = id("box"),
						 .display_name = "Коробка",
						 .lifecycle_status =
							 domain::StorageLifecycleStatus::Archived}}}});
	CHECK(ui::storage_path(screen.session.repository, id("box"), screen.loc)
		  == ui::juce_text("Коробка · Archived"));
}
