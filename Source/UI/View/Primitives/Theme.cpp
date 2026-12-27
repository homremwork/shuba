#include "UI/View/Primitives/Theme.hpp"

#include "UI/View/Primitives/Palette.hpp"

namespace shuba::ui {
namespace {
[[nodiscard]] juce::Colour interactive_fill(juce::Colour fill, bool enabled,
											bool highlighted, bool down) {
	if (!enabled)
		return fill.withMultipliedAlpha(0.45f);
	if (down)
		return fill.interpolatedWith(text_colour(), 0.16f);
	if (highlighted)
		return fill.interpolatedWith(text_colour(), 0.06f);
	return fill;
}

void focus_ring(juce::Graphics& graphics, const juce::Component& component,
				juce::Rectangle<float> area, float radius) {
	if (component.hasKeyboardFocus(false) && component.isEnabled()) {
		graphics.setColour(accent_colour());
		graphics.drawRoundedRectangle(area, radius, 1.6f);
	}
}
}	 // namespace

Theme::Theme() {
	setColour(juce::ScrollBar::thumbColourId, muted_text_colour());
	setColour(juce::CaretComponent::caretColourId, accent_colour());
	setColour(juce::TextEditor::shadowColourId,
			  juce::Colours::transparentBlack);
}

void Theme::drawButtonBackground(juce::Graphics& graphics, juce::Button& button,
								 const juce::Colour& colour, bool highlighted,
								 bool down) {
	const auto area = button.getLocalBounds().toFloat().reduced(1);
	graphics.setColour(
		interactive_fill(colour, button.isEnabled(), highlighted, down));
	graphics.fillRoundedRectangle(area, 11);
	focus_ring(graphics, button, area, 11);
}

void Theme::drawButtonText(juce::Graphics& graphics, juce::TextButton& button,
						   bool, bool) {
	const auto colour = button.findColour(
		button.getToggleState() ? juce::TextButton::textColourOnId
								: juce::TextButton::textColourOffId);
	graphics.setColour(
		button.isEnabled() ? colour : muted_text_colour().withAlpha(0.62f));
	const auto area	 = button.getLocalBounds().reduced(7, 2);
	const float size = button.getHeight() >= 42 ? 16.0f : 14.5f;
	graphics.setFont(juce::FontOptions(size, juce::Font::bold));
	graphics.drawFittedText(button.getButtonText(), area,
							juce::Justification::centred,
							area.getHeight() >= 32 ? 2 : 1, 0.91f);
}

void Theme::drawToggleButton(juce::Graphics& graphics,
							 juce::ToggleButton& button, bool highlighted,
							 bool down) {
	const bool active = button.getToggleState();
	const auto colour = active ? accent_colour() : outline_colour();
	const auto track  = juce::Rectangle<float>(40, 23).withCentre(
		 {static_cast<float>(button.getWidth()) - 25,
		  button.getHeight() * 0.5f});
	graphics.setColour(
		interactive_fill(colour, button.isEnabled(), highlighted, down));
	graphics.fillRoundedRectangle(track, 11.5f);
	graphics.setColour(active ? background_colour() : text_colour());
	graphics.fillEllipse(track.getX() + (active ? 20 : 3), track.getY() + 3, 17,
						 17);
	const auto area =
		button.getLocalBounds().reduced(5, 0).withTrimmedRight(48);
	graphics.setFont(juce::FontOptions(16.0f));
	graphics.setColour(button.isEnabled() ? text_colour()
										  : muted_text_colour());
	graphics.drawFittedText(button.getButtonText(), area,
							juce::Justification::centredLeft, 2, 0.93f);
	focus_ring(graphics, button, button.getLocalBounds().toFloat().reduced(1),
			   8);
}

void Theme::fillTextEditorBackground(juce::Graphics& graphics, int, int,
									 juce::TextEditor& editor) {
	const auto colour = editor.findColour(juce::TextEditor::backgroundColourId);
	if (colour.isTransparent())
		return;
	graphics.setColour(colour);
	graphics.fillRoundedRectangle(editor.getLocalBounds().toFloat().reduced(1),
								  11);
}

void Theme::drawTextEditorOutline(juce::Graphics& graphics, int, int,
								  juce::TextEditor& editor) {
	const bool focused = editor.hasKeyboardFocus(true) && editor.isEnabled();
	const auto colour =
		editor.findColour(focused ? juce::TextEditor::focusedOutlineColourId
								  : juce::TextEditor::outlineColourId);
	if (colour.isTransparent())
		return;
	graphics.setColour(editor.isEnabled() ? colour
										  : colour.withMultipliedAlpha(0.4f));
	graphics.drawRoundedRectangle(editor.getLocalBounds().toFloat().reduced(1),
								  11, focused ? 1.7f : 1.0f);
}

int Theme::getDefaultScrollbarWidth() {
	return 4;
}

void Theme::drawScrollbar(juce::Graphics& graphics, juce::ScrollBar& bar, int x,
						  int y, int width, int height, bool vertical,
						  int thumb_start, int thumb_size, bool highlighted,
						  bool down) {
	if (thumb_size <= 0)
		return;
	const juce::Rectangle<int> thumb =
		vertical ? juce::Rectangle<int>{x, y + thumb_start, width, thumb_size}
				 : juce::Rectangle<int>{x + thumb_start, y, thumb_size, height};
	const float thickness = highlighted || down ? 4.0f : 2.5f;
	const auto area		  = thumb.toFloat();
	graphics.setColour(bar.findColour(juce::ScrollBar::thumbColourId)
						   .withAlpha(highlighted || down ? 0.75f : 0.34f));
	graphics.fillRoundedRectangle(
		vertical ? area.withSizeKeepingCentre(thickness, area.getHeight())
				 : area.withSizeKeepingCentre(area.getWidth(), thickness),
		thickness * 0.5f);
}
}	 // namespace shuba::ui
