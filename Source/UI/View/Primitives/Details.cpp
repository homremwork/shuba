#include "UI/View/Primitives/Details.hpp"

#include "UI/View/Primitives/Palette.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace shuba::ui {
namespace {
constexpr int badge_height	= 25;
constexpr int heading_inset = 4;
constexpr int padding		= 14;

juce::FontOptions badge_font() {
	return juce::FontOptions(14.0f, juce::Font::bold);
}
}	 // namespace

WrappedText::WrappedText(juce::String text, juce::FontOptions font,
						 juce::Colour colour) {
	value.append(text, juce::Font(font), colour);
	value.setJustification(juce::Justification::topLeft);
	value.setWordWrap(juce::AttributedString::byChar);
	value.setLineSpacing(2.0f);
}

int WrappedText::height(int width) {
	width = std::max(width, 1);
	if (measured_width != width) {
		measured_width = width;
		lines.createLayout(value, static_cast<float>(width));
	}
	return static_cast<int>(std::ceil(lines.getHeight()));
}

void WrappedText::draw(juce::Graphics& graphics, int x, int y) const {
	lines.draw(graphics,
			   {static_cast<float>(x), static_cast<float>(y),
				static_cast<float>(measured_width), lines.getHeight()});
}

DetailHeadingComponent::DetailHeadingComponent(DetailHeading model)
	: name(model.name, juce::FontOptions(23.0f, juce::Font::bold),
		   text_colour())
	, classification(model.classification, juce::FontOptions(16.0f),
					 muted_text_colour())
	, status(std::move(model.status))
	, status_colour(model.status_colour)
	, badge_width(juce::roundToInt(shaped_text_width(status, badge_font()))
				  + 20) {
	setTitle(model.name);
	setDescription(status + " " + model.classification);
}

int DetailHeadingComponent::preferred_height(int width) {
	const int inner_width = std::max(1, width - 2 * heading_inset);
	subtitle_y			  = 5 + name.height(inner_width) + 10;
	label_offset		  = std::min(badge_width, inner_width / 2) + 10;
	return subtitle_y
		   + std::max(badge_height,
					  classification.height(inner_width - label_offset))
		   + 4;
}

void DetailHeadingComponent::paint(juce::Graphics& graphics) {
	name.draw(graphics, heading_inset, 5);
	const juce::Rectangle<int> badge{heading_inset, subtitle_y,
									 label_offset - 10, badge_height};
	graphics.setColour(status_colour.withAlpha(0.14f));
	graphics.fillRoundedRectangle(badge.toFloat(), 8.0f);
	graphics.setColour(status_colour);
	graphics.setFont(badge_font());
	graphics.drawFittedText(status, badge.reduced(5, 0),
							juce::Justification::centred, 1);
	classification.draw(graphics, heading_inset + label_offset, subtitle_y + 4);
}

PropertyGroupComponent::PropertyGroupComponent(
	std::vector<Property> properties) {
	setOpaque(true);
	rows.reserve(properties.size());
	juce::StringArray descriptions;
	for (const auto& property : properties) {
		descriptions.add(property.label + " " + property.value);
		rows.push_back(
			{.label = {property.label, juce::FontOptions(14.5f),
					   muted_text_colour()},
			 .value = {property.value,
					   juce::FontOptions(16.0f, juce::Font::bold),
					   property.highlight ? accent_colour() : text_colour()}});
	}
	setTitle(descriptions.joinIntoString("\n"));
}

int PropertyGroupComponent::preferred_height(int width) {
	if (width == layout_width)
		return layout_height;
	const auto inner = std::max(width - padding * 2, 1);
	const auto split = std::min(190, inner * 46 / 100);
	int y			 = 2;
	for (auto& row : rows) {
		row.top = y;
		y += 12;
		const auto label_height = row.label.height(split - 10);
		const auto value_height = row.value.height(inner - split);
		if (label_height > 20 || value_height > 20) {
			row.label_position = {padding, y};
			y += row.label.height(inner) + 5;
			row.value_position = {padding, y};
			y += row.value.height(inner);
		} else {
			const auto height  = std::max(label_height, value_height);
			row.label_position = {padding, y + (height - label_height) / 2};
			row.value_position = {padding + split,
								  y + (height - value_height) / 2};
			y += height;
		}
		y += 12;
	}
	layout_width  = width;
	layout_height = y;
	return layout_height;
}

void PropertyGroupComponent::paint(juce::Graphics& graphics) {
	graphics.fillAll(background_colour());
	draw_card_background(graphics, getLocalBounds(), panel_colour(), false);
	for (const auto& row : rows) {
		if (&row != &rows.front()) {
			graphics.setColour(outline_colour().withAlpha(0.5f));
			graphics.drawHorizontalLine(
				row.top, static_cast<float>(padding),
				static_cast<float>(getWidth() - padding));
		}
		row.label.draw(graphics, row.label_position.x, row.label_position.y);
		row.value.draw(graphics, row.value_position.x, row.value_position.y);
	}
}
}	 // namespace shuba::ui
