#include "UI/View/Primitives/Field.hpp"

#include "UI/View/Primitives/Palette.hpp"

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
			   field.label + juce_text(" · ") + field.currency_label,
			   field.currency_label, false);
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

void FieldComponent::resized() {
	auto area = getLocalBounds();
	area.removeFromTop(label_height);
	area = area.removeFromTop(field.multiline ? multiline_height
											  : single_line_height);
	if (field.currency != nullptr) {
		field.currency->setBounds(
			area.removeFromRight(juce::jmin(114, area.getWidth() / 3)));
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
		const auto unit = label.removeFromRight(field.currency->getWidth());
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
