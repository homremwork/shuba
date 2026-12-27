#include "ScreenHarness.hpp"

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
		CHECK(screen.children<ui::ManagedPhotoDeckComponent>().empty());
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
}	 // namespace
