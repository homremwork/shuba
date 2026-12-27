#include "UI/View/Primitives/Forms.hpp"

#include "Localization/Facade.hpp"
#include "UI/View/Primitives/Palette.hpp"

#include <algorithm>
#include <utility>

namespace shuba::ui {
InlineButtonRowComponent::InlineButtonRowComponent(
	juce::String title_value, std::vector<Action> actions_value)
	: title(std::move(title_value)) {
	setOpaque(true);
	setBufferedToImage(true);
	for (Action& action : actions_value) {
		std::unique_ptr<juce::TextButton> button =
			std::make_unique<TouchSafeTextButton>(action.label);
		style_text_button(*button);
		button->setEnabled(action.enabled);
		button->onClick = std::move(action.handler);
		addAndMakeVisible(*button);
		buttons.push_back(std::move(button));
	}
}

void InlineButtonRowComponent::resized() {
	juce::Rectangle<int> area = getLocalBounds().reduced(12, 8);
	if (area.isEmpty())
		return;

	if (!title.isEmpty())
		area.removeFromLeft(std::min(112, area.getWidth() / 3));

	const int gap	= 6;
	const int count = static_cast<int>(buttons.size());
	if (count <= 0)
		return;

	const int button_width =
		std::max(1, (area.getWidth() - gap * (count - 1)) / count);
	for (std::unique_ptr<juce::TextButton>& button : buttons) {
		button->setBounds(area.removeFromLeft(button_width));
		area.removeFromLeft(gap);
	}
}

void InlineButtonRowComponent::paint(juce::Graphics& graphics) {
	graphics.fillAll(background_colour());
	draw_card_background(graphics, getLocalBounds(), panel_colour(), false);
	if (title.isEmpty())
		return;

	juce::Rectangle<int> title_area = getLocalBounds().reduced(12, 8);
	title_area.setWidth(std::min(112, title_area.getWidth() / 3));
	graphics.setColour(text_colour());
	graphics.setFont(juce::FontOptions(14.0f, juce::Font::bold));
	graphics.drawFittedText(title, title_area, juce::Justification::centredLeft,
							1, 0.88f);
}

ButtonGridComponent::ButtonGridComponent(juce::String title_value,
										 std::vector<Action> actions_value,
										 int column_count_value)
	: title(std::move(title_value))
	, column_count(std::max(1, column_count_value)) {
	setOpaque(true);
	setBufferedToImage(true);
	for (Action& action : actions_value) {
		std::unique_ptr<juce::TextButton> button =
			std::make_unique<TouchSafeTextButton>(action.label);
		style_text_button(*button);
		button->setEnabled(action.enabled);
		button->setTooltip(action.label);
		button->setTitle(action.label);
		button->onClick = std::move(action.handler);
		addAndMakeVisible(*button);
		buttons.push_back(std::move(button));
	}
}

int ButtonGridComponent::preferred_height(int action_count,
										  int column_count_value) noexcept {
	const int safe_columns = std::max(1, column_count_value);
	const int row_count =
		std::max(1, (action_count + safe_columns - 1) / safe_columns);
	return 32 + row_count * 38 + 8;
}

void ButtonGridComponent::resized() {
	juce::Rectangle<int> area = getLocalBounds().reduced(10, 8);
	if (!title.isEmpty())
		area.removeFromTop(24);
	const int gap			= 6;
	const int button_height = 32;
	const int button_width	= std::max(
		1, (area.getWidth() - gap * (column_count - 1)) / column_count);
	for (std::size_t index = 0; index < buttons.size(); ++index) {
		const int row	 = static_cast<int>(index) / column_count;
		const int column = static_cast<int>(index) % column_count;
		buttons[index]->setBounds(area.getX() + column * (button_width + gap),
								  area.getY() + row * (button_height + gap),
								  button_width, button_height);
	}
}

void ButtonGridComponent::paint(juce::Graphics& graphics) {
	graphics.fillAll(background_colour());
	draw_card_background(graphics, getLocalBounds(), panel_colour(), false);
	if (title.isEmpty())
		return;

	juce::Rectangle<int> title_area = getLocalBounds().reduced(12, 8);
	title_area.setHeight(22);
	graphics.setColour(text_colour());
	graphics.setFont(juce::FontOptions(14.0f, juce::Font::bold));
	graphics.drawFittedText(title, title_area, juce::Justification::centredLeft,
							1, 0.90f);
}

ChipGridComponent::ChipGridComponent(juce::String title_value,
									 std::vector<Action> actions_value,
									 int column_count_value)
	: title(std::move(title_value))
	, column_count(std::max(1, column_count_value)) {
	setOpaque(true);
	setBufferedToImage(true);
	for (Action& action : actions_value) {
		std::unique_ptr<juce::TextButton> button =
			std::make_unique<TouchSafeTextButton>(action.label);
		style_text_button(*button);
		button->setClickingTogglesState(false);
		button->setToggleState(action.selected, juce::dontSendNotification);
		button->setEnabled(action.enabled);
		button->setTooltip(action.label);
		button->setTitle(action.label);
		button->setColour(juce::TextButton::buttonOnColourId, accent_colour());
		button->setColour(juce::TextButton::textColourOnId,
						  background_colour());
		button->onClick = std::move(action.handler);
		addAndMakeVisible(*button);
		buttons.push_back(std::move(button));
	}
}

int ChipGridComponent::preferred_height(int action_count,
										int column_count_value,
										bool has_title) noexcept {
	const int safe_columns = std::max(1, column_count_value);
	const int row_count =
		std::max(1, (action_count + safe_columns - 1) / safe_columns);
	return (has_title ? 44 : 0) + row_count * 50;
}

void ChipGridComponent::resized() {
	juce::Rectangle<int> area =
		title.isEmpty() ? getLocalBounds() : getLocalBounds().reduced(10, 8);
	if (!title.isEmpty())
		area.removeFromTop(28);
	const int gap			= 6;
	const int button_height = 44;
	const int button_width	= std::max(
		1, (area.getWidth() - gap * (column_count - 1)) / column_count);
	for (std::size_t index = 0; index < buttons.size(); ++index) {
		const int row	 = static_cast<int>(index) / column_count;
		const int column = static_cast<int>(index) % column_count;
		const bool single_in_row = column == 0 && index + 1 == buttons.size();
		buttons[index]->setBounds(
			area.getX() + column * (button_width + gap),
			area.getY() + row * (button_height + gap),
			single_in_row ? area.getWidth() : button_width, button_height);
	}
}

void ChipGridComponent::paint(juce::Graphics& graphics) {
	graphics.fillAll(background_colour());
	if (title.isEmpty())
		return;
	draw_card_background(graphics, getLocalBounds(), panel_colour(), false);

	juce::Rectangle<int> title_area = getLocalBounds().reduced(12, 8);
	title_area.setHeight(20);
	graphics.setColour(text_colour());
	graphics.setFont(juce::FontOptions(15.5f, juce::Font::bold));
	graphics.drawFittedText(title, title_area, juce::Justification::centredLeft,
							1, 0.90f);
}

TagRowEditorComponent::TagRowEditorComponent(
	std::size_t row_index_value, const domain::TagRow& tag_value,
	localization::Localization& localization_value,
	std::function<void(std::size_t, domain::TagRow)> change_handler,
	std::function<void(std::size_t)> remove_handler, bool enabled_value)
	: row_index(row_index_value)
	, on_change(std::move(change_handler))
	, on_remove(std::move(remove_handler))
	, localization(localization_value) {
	setOpaque(true);
	setBufferedToImage(true);
	key_editor.setText(juce_text(tag_value.key), juce::dontSendNotification);
	value_editor.setText(juce_text(tag_value.value),
						 juce::dontSendNotification);
	key_editor.setTextToShowWhenEmpty(
		juce_text(
			localization.text(localization::MessageId::TagKeyPlaceholder)),
		muted_text_colour());
	value_editor.setTextToShowWhenEmpty(
		juce_text(
			localization.text(localization::MessageId::TagValuePlaceholder)),
		muted_text_colour());
	key_editor.setTitle(juce_text(
		localization.text(localization::MessageId::TagKeyPlaceholder)));
	value_editor.setTitle(juce_text(
		localization.text(localization::MessageId::TagValuePlaceholder)));
	const auto remove =
		juce_text(localization.text(localization::MessageId::TagRemove));
	remove_button.setButtonText(juce::String::charToString(0x00d7));
	remove_button.setTitle(remove);
	remove_button.setTooltip(remove);
	style_text_editor(key_editor);
	style_text_editor(value_editor);
	style_text_button(remove_button);
	key_editor.onTextChange	  = [this] { publish_change(); };
	value_editor.onTextChange = [this] { publish_change(); };
	remove_button.onClick	  = [this] {
		if (auto remove = on_remove)
			remove(row_index);
	};
	key_editor.setEnabled(enabled_value);
	value_editor.setEnabled(enabled_value);
	remove_button.setEnabled(enabled_value);
	addAndMakeVisible(key_editor);
	addAndMakeVisible(value_editor);
	addAndMakeVisible(remove_button);
}

void TagRowEditorComponent::show_key_error() {
	key_error = juce_text(
		localization.text(localization::MessageId::FormsTagKeyRequired));
	key_editor.setDescription(key_error);
	repaint();
}

void TagRowEditorComponent::resized() {
	auto area = getLocalBounds().removeFromTop(height - 4).reduced(8, 8);
	remove_button.setBounds(area.removeFromRight(46));
	area.removeFromRight(6);
	key_editor.setBounds(area.removeFromLeft((area.getWidth() - 6) * 44 / 100));
	area.removeFromLeft(6);
	value_editor.setBounds(area);
}

void TagRowEditorComponent::paint(juce::Graphics& graphics) {
	graphics.fillAll(background_colour());
	draw_card_background(graphics, getLocalBounds(), panel_colour(), false);
	if (key_error.isEmpty())
		return;
	graphics.setColour(error_colour());
	graphics.setFont(juce::FontOptions(14.5f));
	graphics.drawFittedText(
		key_error,
		getLocalBounds().removeFromBottom(error_height).reduced(9, 2),
		juce::Justification::centredLeft, 2, 0.94f);
}

void TagRowEditorComponent::publish_change() {
	auto key = key_editor.getText().toStdString();
	if (key_error.isNotEmpty() && !domain::is_blank_tag_key(key)) {
		key_error.clear();
		key_editor.setDescription({});
		repaint();
	}
	if (on_change)
		on_change(
			row_index,
			domain::TagRow{.key	  = std::move(key),
						   .value = value_editor.getText().toStdString()});
}

}	 // namespace shuba::ui
