#include "UI/View/Primitives/Rows.hpp"

#include "UI/View/Primitives/Palette.hpp"

#include <algorithm>
#include <utility>

namespace shuba::ui {
EmptyStateComponent::EmptyStateComponent(Icon icon_value,
										 juce::String title_value,
										 juce::String hint_value)
	: icon(icon_value)
	, title(std::move(title_value))
	, hint(std::move(hint_value)) {
	setTitle(title);
	setDescription(hint);
}

void EmptyStateComponent::paint(juce::Graphics& graphics) {
	auto area = getLocalBounds().reduced(8, 8);
	const auto plate =
		area.removeFromTop(68).withSizeKeepingCentre(64, 64).toFloat();
	graphics.setColour(surface_colour());
	graphics.fillEllipse(plate);
	draw_icon(graphics, icon, plate.reduced(13), accent_colour());
	area.removeFromTop(6);
	graphics.setColour(text_colour());
	graphics.setFont(juce::FontOptions(21.0f, juce::Font::bold));
	graphics.drawFittedText(title, area.removeFromTop(46),
							juce::Justification::centred, 2, 0.94f);
	graphics.setColour(muted_text_colour());
	graphics.setFont(juce::FontOptions(16.0f));
	graphics.drawFittedText(hint, area, juce::Justification::centredTop, 4,
							0.94f);
}

TextRowComponent::TextRowComponent(juce::String text_value,
								   juce::Colour background_value,
								   bool strong_value)
	: text(std::move(text_value))
	, background(background_value)
	, strong(strong_value) {
	setTitle(text);
	setOpaque(true);
	setBufferedToImage(true);
}

void TextRowComponent::set_content(juce::String text_value,
								   juce::Colour background_value,
								   bool strong_value) {
	text = std::move(text_value);
	setTitle(text);
	background = background_value;
	strong	   = strong_value;
	repaint();
}

void TextRowComponent::paint(juce::Graphics& graphics) {
	graphics.fillAll(background_colour());
	draw_card_background(graphics, getLocalBounds(), background, false);

	const float font_height			 = strong ? 16.5f : 14.8f;
	juce::Rectangle<int> text_bounds = getLocalBounds().reduced(14, 7);
	graphics.setColour(text_colour());
	graphics.setFont(juce::FontOptions(
		font_height, strong ? juce::Font::bold : juce::Font::plain));
	graphics.drawFittedText(
		text, text_bounds, juce::Justification::centredLeft,
		fitted_line_count(getHeight(), 14, font_height + 2.0f), 0.92f);
}

RowButtonComponent::RowButtonComponent(const juce::String& text_value,
									   juce::Colour background_value,
									   Icon icon_value, bool link_value)
	: juce::Button(text_value)
	, background(background_value)
	, icon(icon_value)
	, link(link_value) {
	setOpaque(true);
	setBufferedToImage(true);
}

void RowButtonComponent::paintButton(juce::Graphics& graphics, bool highlighted,
									 bool down) {
	graphics.fillAll(background_colour());
	juce::Colour fill = background;
	if (down)
		fill = fill.brighter(0.14f);
	if (!link || highlighted || down || hasKeyboardFocus(false))
		draw_card_background(graphics, getLocalBounds(), fill,
							 highlighted || hasKeyboardFocus(false));

	const auto highlight =
		icon == Icon::Warning ? warning_colour() : accent_colour();
	const auto colour =
		isEnabled() ? highlight : muted_text_colour().withAlpha(0.58f);
	const float font_height = link ? 14.5f : 16.0f;
	auto text_bounds		= getLocalBounds().reduced(link ? 4 : 12, 4);
	if (icon != Icon::None) {
		draw_icon(graphics, icon,
				  text_bounds.removeFromLeft(link ? 18 : 22).toFloat(), colour);
		text_bounds.removeFromLeft(link ? 5 : 10);
	}
	if (!link && isEnabled())
		draw_icon(graphics, Icon::Forward,
				  text_bounds.removeFromRight(17).toFloat(),
				  muted_text_colour());

	graphics.setColour(
		link || !isEnabled() || icon == Icon::Warning ? colour : text_colour());
	graphics.setFont(juce::FontOptions(font_height, juce::Font::bold));
	graphics.drawFittedText(
		getButtonText(), text_bounds,
		link ? juce::Justification::centredRight
			 : juce::Justification::centredLeft,
		fitted_line_count(getHeight(), 8, font_height + 1.0f), 0.92f);
}

SectionHeadingComponent::SectionHeadingComponent(SectionHeading heading)
	: title(std::move(heading.title))
	, count(std::move(heading.count))
	, action(heading.action, panel_colour(), heading.icon, true) {
	setTitle((title + " " + count).trim());
	if (heading.handler) {
		action.onClick = std::move(heading.handler);
		action_width   = std::max(
			  44, juce::roundToInt(shaped_text_width(
					  heading.action, juce::FontOptions(14.5f, juce::Font::bold)))
					  + (heading.icon == Icon::None ? 10 : 33));
		addAndMakeVisible(action);
	}
}

void SectionHeadingComponent::resized() {
	action.setBounds(getLocalBounds().removeFromRight(
		std::min(action_width, getWidth() / 2)));
}

void SectionHeadingComponent::paint(juce::Graphics& graphics) {
	auto area = getLocalBounds().withTrimmedLeft(3).withTrimmedRight(
		action.getWidth() + 4);
	const juce::FontOptions title_font(19.0f, juce::Font::bold);
	const juce::FontOptions count_font(14.0f, juce::Font::bold);
	const auto count_width =
		count.isEmpty()
			? 0
			: std::max(
				  26,
				  juce::roundToInt(shaped_text_width(count, count_font)) + 15);
	const int title_width =
		std::min(juce::roundToInt(shaped_text_width(title, title_font)) + 2,
				 std::max(1, area.getWidth() - count_width - 6));
	graphics.setColour(text_colour());
	graphics.setFont(title_font);
	graphics.drawFittedText(title, area.removeFromLeft(title_width),
							juce::Justification::centredLeft, 1, 0.9f);
	if (count.isNotEmpty()) {
		area.removeFromLeft(6);
		const auto badge = area.removeFromLeft(count_width)
							   .withSizeKeepingCentre(count_width, 23);
		graphics.setColour(surface_colour());
		graphics.fillRoundedRectangle(badge.toFloat(), 11.5f);
		graphics.setColour(accent_colour());
		graphics.setFont(count_font);
		graphics.drawText(count, badge, juce::Justification::centred);
	}
}

void RowButtonComponent::mouseDown(const juce::MouseEvent& event) {
	touch_activation_guard.begin(event);
	juce::Button::mouseDown(event);
}

void RowButtonComponent::mouseDrag(const juce::MouseEvent& event) {
	touch_activation_guard.update(event);
	juce::Button::mouseDrag(event);
}

void RowButtonComponent::mouseUp(const juce::MouseEvent& event) {
	if (touch_activation_guard.consume_suppressed_release(event)) {
		setState(juce::Button::buttonNormal);
		return;
	}

	juce::Button::mouseUp(event);
}

TouchSafeToggleButton::TouchSafeToggleButton(const juce::String& text_value)
	: juce::ToggleButton(text_value) {
	setBufferedToImage(true);
}

void TouchSafeToggleButton::mouseDown(const juce::MouseEvent& event) {
	touch_activation_guard.begin(event);
	juce::Button::mouseDown(event);
}

void TouchSafeToggleButton::mouseDrag(const juce::MouseEvent& event) {
	touch_activation_guard.update(event);
	juce::Button::mouseDrag(event);
}

void TouchSafeToggleButton::mouseUp(const juce::MouseEvent& event) {
	if (touch_activation_guard.consume_suppressed_release(event)) {
		setState(juce::Button::buttonNormal);
		return;
	}

	juce::Button::mouseUp(event);
}
}	 // namespace shuba::ui
