#include "UI/View/Primitives/Palette.hpp"
#include "UI/View/Primitives/Icons.hpp"

#include <algorithm>

namespace shuba::ui {
juce::String juce_text(std::string_view text) {
	return juce::String::fromUTF8(text.data(), static_cast<int>(text.size()));
}

float shaped_text_width(const juce::String& text,
						const juce::FontOptions& font_options) {
	return juce::TextLayout::getStringWidth(juce::Font{font_options}, text);
}

juce::Colour background_colour() {
	return juce::Colour{0xff0f1723};
}

juce::Colour panel_colour() {
	return juce::Colour{0xff182435};
}

juce::Colour accent_colour() {
	return juce::Colour{0xffa4cfff};
}

juce::Colour text_colour() {
	return juce::Colour{0xfff5f7fc};
}

juce::Colour muted_text_colour() {
	return juce::Colour{0xffadbed2};
}

juce::Colour surface_colour() {
	return juce::Colour{0xff203047};
}

juce::Colour elevated_surface_colour() {
	return juce::Colour{0xff293c55};
}

juce::Colour outline_colour() {
	return juce::Colour{0xff40536b};
}

juce::Colour warning_panel_colour() {
	return juce::Colour{0xff3d3021};
}

juce::Colour warning_colour() {
	return juce::Colour{0xffffce89};
}

juce::Colour success_colour() {
	return juce::Colour{0xff83dfbb};
}

juce::Colour error_colour() {
	return juce::Colour{0xffffb29f};
}

juce::Colour selected_colour() {
	return juce::Colour{0xff294766};
}

void style_text_button(juce::TextButton& button) {
	button.setColour(juce::TextButton::buttonColourId, surface_colour());
	button.setColour(juce::TextButton::buttonOnColourId, selected_colour());
	button.setColour(juce::TextButton::textColourOffId, text_colour());
	button.setColour(juce::TextButton::textColourOnId, accent_colour());
}

void style_text_editor(juce::TextEditor& editor) {
	editor.setOpaque(false);
	editor.setJustification(editor.isMultiLine()
								? juce::Justification::topLeft
								: juce::Justification::centredLeft);
	editor.setBorder({2, 6, 2, 6});
	editor.setIndents(7, editor.isMultiLine() ? 8 : 0);
	editor.setFont(juce::FontOptions(17.0f));
	editor.setColour(juce::TextEditor::backgroundColourId, panel_colour());
	editor.setColour(juce::TextEditor::textColourId, text_colour());
	editor.setColour(juce::TextEditor::highlightColourId,
					 accent_colour().withAlpha(0.46f));
	editor.setColour(juce::TextEditor::highlightedTextColourId, text_colour());
	editor.setColour(juce::TextEditor::outlineColourId, outline_colour());
	editor.setColour(juce::TextEditor::focusedOutlineColourId, accent_colour());
}

int fitted_line_count(int height, int vertical_padding,
					  float font_height) noexcept {
	const int usable_height = std::max(1, height - vertical_padding);
	return std::max(1, static_cast<int>(usable_height / font_height));
}

void draw_card_background(juce::Graphics& graphics, juce::Rectangle<int> bounds,
						  juce::Colour colour, bool highlighted) {
	const auto area				= bounds.toFloat().reduced(0.5f);
	juce::Colour fill			= highlighted ? colour.brighter(0.08f) : colour;
	graphics.setColour(fill);
	graphics.fillRoundedRectangle(area, 15.0f);
	if (highlighted) {
		graphics.setColour(accent_colour().withAlpha(0.58f));
		graphics.drawRoundedRectangle(area, 15.0f, 1.0f);
	}
}

void draw_forward_chevron(juce::Graphics& graphics, juce::Rectangle<int> bounds,
						  juce::Colour colour) {
	draw_icon(graphics, Icon::Forward,
			  bounds.toFloat().withSizeKeepingCentre(19, 19), colour);
}
}	 // namespace shuba::ui
