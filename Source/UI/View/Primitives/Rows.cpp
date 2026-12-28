#include "UI/View/Primitives/Rows.hpp"

#include "UI/View/Primitives/Palette.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace shuba::ui {
namespace {
constexpr int chip_height = 44;
constexpr int chip_gap	  = 6;

class FilterButton : public juce::TextButton {
public:
	explicit FilterButton(ActiveFilter filter)
		: juce::TextButton(filter.label), icon(filter.icon) {
		setTitle(filter.label);
		setDescription(filter.remove_description);
		setTooltip(filter.label);
		onClick = std::move(filter.remove);
	}

	[[nodiscard]] int ideal_width() const {
		return 2 * inset + leading + trailing
			   + juce::roundToInt(
				   std::ceil(shaped_text_width(getButtonText(), font)))
			   + 2;
	}

	void paintButton(juce::Graphics& g, bool hover, bool pressed) override {
		const auto plate = getLocalBounds().toFloat().reduced(1, 3);
		const auto fill	 = pressed ? selected_colour().brighter(0.1f)
						   : hover ? selected_colour()
								   : surface_colour();
		g.setColour(fill);
		g.fillRoundedRectangle(plate, 17);
		if (hasKeyboardFocus(false)) {
			g.setColour(accent_colour());
			g.drawRoundedRectangle(plate, 17, 1.5f);
		}
		auto area		= getLocalBounds().reduced(inset, 1);
		const auto tint = isEnabled() ? accent_colour() : muted_text_colour();
		draw_icon(g, icon,
				  area.removeFromLeft(leading).removeFromLeft(17).toFloat(),
				  tint);
		draw_icon(g, Icon::Close,
				  area.removeFromRight(trailing).removeFromRight(16).toFloat(),
				  tint);
		g.setFont(font);
		g.setColour(isEnabled() ? text_colour() : muted_text_colour());
		g.drawText(getButtonText(), area, juce::Justification::centredLeft,
				   true);
	}

private:
	static constexpr int inset	  = 12;
	static constexpr int leading  = 23;
	static constexpr int trailing = 22;
	const juce::FontOptions font{15.0f, juce::Font::bold};
	Icon icon;
};
}	 // namespace

ActiveFiltersComponent::ActiveFiltersComponent(
	std::vector<ActiveFilter> filters, const juce::String& summary) {
	setTitle(summary);
	for (auto& filter : filters) {
		auto button =
			std::make_unique<TouchSafeButton<FilterButton>>(std::move(filter));
		const auto width = button->ideal_width();
		addAndMakeVisible(*button);
		chips.push_back({std::move(button), width});
	}
}

int ActiveFiltersComponent::layout(int width, bool place) {
	int x = 0;
	int y = 0;
	for (auto& chip : chips) {
		const int w = std::min(width, chip.width);
		if (x > 0 && x + w > width) {
			x = 0;
			y += chip_height;
		}
		if (place)
			chip.button->setBounds(x, y, w, chip_height);
		x += w + chip_gap;
	}
	return chips.empty() ? 0 : y + chip_height;
}

int ActiveFiltersComponent::preferred_height(int width) {
	return layout(width, false);
}

void ActiveFiltersComponent::resized() {
	layout(getWidth(), true);
}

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

namespace {
WrappedText row_text(const juce::String& text, bool strong) {
	return {text,
			juce::FontOptions(strong ? 16.5f : 15.5f,
							  strong ? juce::Font::bold : juce::Font::plain),
			text_colour()};
}
}	 // namespace

TextRowComponent::TextRowComponent(juce::String text_value,
								   juce::Colour background_value,
								   bool strong_value)
	: text(row_text(text_value, strong_value)), background(background_value) {
	setTitle(text_value);
	setOpaque(true);
}

void TextRowComponent::set_content(juce::String text_value,
								   juce::Colour background_value,
								   bool strong_value) {
	text = row_text(text_value, strong_value);
	setTitle(text_value);
	background = background_value;
	if (height_changed)
		height_changed();
	repaint();
}

int TextRowComponent::preferred_height(int width) {
	return text.height(width - 28) + 16;
}

void TextRowComponent::paint(juce::Graphics& graphics) {
	graphics.fillAll(background_colour());
	draw_card_background(graphics, getLocalBounds(), background, false);
	const auto height = text.height(getWidth() - 28);
	text.draw(graphics, 14, (getHeight() - height) / 2);
}

RowButtonComponent::RowButtonComponent(const juce::String& text_value,
									   juce::Colour background_value,
									   Icon icon_value, bool link_value,
									   const juce::String& hint)
	: juce::Button(text_value)
	, background(background_value)
	, icon(icon_value)
	, link(link_value)
	, label(text_value,
			juce::FontOptions(hint.isEmpty() ? 16.0f : 17.5f, juce::Font::bold),
			icon == Icon::Delete	? error_colour()
			: icon == Icon::Warning ? warning_colour()
									: text_colour()) {
	setOpaque(true);
	if (hint.isNotEmpty()) {
		supporting.emplace(hint, juce::FontOptions(14.5f), muted_text_colour());
		setDescription(hint);
	}
	setTitle(text_value);
}

namespace {
constexpr int row_inset		   = 12;
constexpr int action_icon_size = 40;
constexpr int action_icon_gap  = 12;
constexpr int trailing_arrow   = 18;
constexpr int action_text_gap  = 4;
}	 // namespace

int RowButtonComponent::preferred_height(int width) {
	if (supporting) {
		const auto text_width = width - 2 * row_inset - action_icon_size
								- action_icon_gap - trailing_arrow;
		const auto text_height = label.height(text_width) + action_text_gap
								 + supporting->height(text_width);
		return std::max(action_icon_size, text_height) + 2 * row_inset;
	}
	const bool leading_icon =
		icon != Icon::None && icon != Icon::Down && icon != Icon::Up;
	return label.height(width - 24 - 18 - (leading_icon ? 32 : 0)) + 12;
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

	const auto highlight = icon == Icon::Delete	   ? error_colour()
						   : icon == Icon::Warning ? warning_colour()
												   : accent_colour();
	const auto colour =
		isEnabled() ? highlight : muted_text_colour().withAlpha(0.58f);
	auto text_bounds		= getLocalBounds().reduced(link ? 4 : 12, 4);
	const bool disclosure	= !link && (icon == Icon::Down || icon == Icon::Up);
	if (supporting) {
		const auto plate =
			text_bounds.removeFromLeft(action_icon_size)
				.toFloat()
				.withSizeKeepingCentre(action_icon_size, action_icon_size);
		graphics.setColour(colour.withAlpha(0.13f));
		graphics.fillRoundedRectangle(plate, 13.0f);
		draw_icon(graphics, icon, plate.reduced(8), colour);
		text_bounds.removeFromLeft(action_icon_gap);
	} else if (icon != Icon::None && !disclosure) {
		draw_icon(graphics, icon,
				  text_bounds.removeFromLeft(link ? 18 : 22).toFloat(), colour);
		text_bounds.removeFromLeft(link ? 5 : 10);
	}
	if (link) {
		graphics.setColour(colour);
		graphics.setFont(juce::FontOptions(14.5f, juce::Font::bold));
		graphics.drawFittedText(getButtonText(), text_bounds,
								juce::Justification::centredRight, 2, 0.92f);
		return;
	}
	const auto arrow = text_bounds.removeFromRight(18);
	if (isEnabled() && icon != Icon::Back && icon != Icon::Forward
		&& icon != Icon::Close)
		draw_icon(graphics, disclosure ? icon : Icon::Forward, arrow.toFloat(),
				  disclosure ? highlight : muted_text_colour());

	const auto height = label.height(text_bounds.getWidth());
	if (supporting) {
		const auto total = height + action_text_gap
						   + supporting->height(text_bounds.getWidth());
		const auto y = (getHeight() - total) / 2;
		label.draw(graphics, text_bounds.getX(), y);
		supporting->draw(graphics, text_bounds.getX(),
						 y + height + action_text_gap);
	} else
		label.draw(graphics, text_bounds.getX(), (getHeight() - height) / 2);
	if (!isEnabled()) {
		graphics.setColour(background.withAlpha(0.52f));
		graphics.fillRect(text_bounds);
	}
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

}	 // namespace shuba::ui
