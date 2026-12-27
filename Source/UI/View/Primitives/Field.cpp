#include "UI/View/Primitives/Field.hpp"

#include "UI/View/GuideTarget.hpp"
#include "UI/View/Primitives/Palette.hpp"
#include "UI/View/Primitives/TouchGuards.hpp"

#include <utility>

namespace shuba::ui {
namespace {
constexpr int label_height		 = 24;
constexpr int error_height		 = 38;
constexpr int single_line_height = 46;
constexpr int multiline_height	 = 86;
}	 // namespace

FieldComponent::FieldComponent(FieldModel model) : field(std::move(model)) {
	setOpaque(true);
	attach(field.editor, field.label, field.placeholder, field.multiline);
	if (field.currency != nullptr) {
		field.editor.setKeyboardType(juce::TextInputTarget::decimalKeyboard);
		attach(*field.currency,
			   field.label + juce_text(" · ") + field.currency_label, {},
			   false);
		if (field.suggested_currency.isNotEmpty()) {
			shortcut = std::make_unique<TouchSafeTextButton>(
				"+ " + field.suggested_currency);
			style_text_button(*shortcut);
			shortcut->setTitle(field.shortcut_label);
			shortcut->setTooltip(field.shortcut_label);
			shortcut->setColour(juce::TextButton::textColourOffId,
								accent_colour());
			mark_guide_target(*shortcut, GuideTarget::CurrencyShortcut);
			shortcut->onClick = [this] {
				// Recheck both editors even if a text change is still queued.
				if (offer_currency()) {
					field.currency->setText(field.suggested_currency);
					update_shortcut();
				}
			};
			addChildComponent(*shortcut);
			update_shortcut();
		}
	}
}

FieldComponent::~FieldComponent() {
	detach(field.editor);
	if (field.currency != nullptr)
		detach(*field.currency);
}

void FieldComponent::attach(juce::TextEditor& editor, const juce::String& name,
							const juce::String& placeholder, bool multiline) {
	editor.setTitle(name);
	editor.setDescription(field.error);
	editor.setTextToShowWhenEmpty(placeholder, muted_text_colour());
	editor.setMultiLine(multiline);
	editor.setReturnKeyStartsNewLine(multiline);
	editor.setScrollbarsShown(multiline);
	editor.setEnabled(field.enabled);
	style_text_editor(editor);
	editor.addListener(this);
	addAndMakeVisible(editor);
}

void FieldComponent::detach(juce::TextEditor& editor) {
	editor.removeListener(this);
	removeChildComponent(&editor);
}

int FieldComponent::preferred_height() const noexcept {
	return label_height
		   + (field.multiline ? multiline_height : single_line_height)
		   + (field.error.isEmpty() ? 0 : error_height);
}

bool FieldComponent::offer_currency() const {
	return field.enabled && field.currency
		   && !field.editor.getText().trim().isEmpty()
		   && field.currency->getText().trim().isEmpty();
}

void FieldComponent::update_shortcut() {
	if (!shortcut)
		return;
	const bool suggested = offer_currency();
	if (shortcut->isVisible() == suggested)
		return;
	shortcut->setVisible(suggested);
	resized();
	repaint();
}

void FieldComponent::resized() {
	auto area = getLocalBounds();
	area.removeFromTop(label_height);
	area = area.removeFromTop(field.multiline ? multiline_height
											  : single_line_height);
	if (field.currency != nullptr) {
		if (shortcut && shortcut->isVisible()) {
			shortcut->setBounds(area.removeFromRight(
				juce::jlimit(56, 90, area.getWidth() / 4)));
			area.removeFromRight(6);
		}
		field.currency->setBounds(
			area.removeFromRight(juce::jlimit(72, 114, area.getWidth() / 3)));
		area.removeFromRight(8);
	}
	field.editor.setBounds(area);
}

void FieldComponent::paint(juce::Graphics& graphics) {
	graphics.fillAll(background_colour());
	auto label = getLocalBounds().removeFromTop(label_height).reduced(3, 0);
	graphics.setColour(field.error.isEmpty() ? muted_text_colour()
											 : error_colour());
	graphics.setFont(juce::FontOptions(14.5f, juce::Font::bold));
	if (field.currency != nullptr) {
		const auto unit =
			label.removeFromRight(label.getRight() - field.currency->getX());
		graphics.drawFittedText(field.currency_label, unit,
								juce::Justification::centredLeft, 1, 0.9f);
		label.removeFromRight(6);
	}
	graphics.drawFittedText(field.label, label,
							juce::Justification::centredLeft, 1, 0.88f);
	if (field.error.isNotEmpty()) {
		graphics.setFont(juce::FontOptions(14.5f));
		graphics.drawFittedText(
			field.error,
			getLocalBounds().removeFromBottom(error_height).reduced(3, 0),
			juce::Justification::centredLeft, 2, 0.92f);
	}
}

void FieldComponent::textEditorTextChanged(juce::TextEditor&) {
	update_shortcut();
	if (field.error.isEmpty())
		return;
	field.error.clear();
	field.editor.setDescription({});
	if (field.currency != nullptr)
		field.currency->setDescription({});
	repaint();
	if (field.dismiss_error)
		field.dismiss_error();
}
}	 // namespace shuba::ui
