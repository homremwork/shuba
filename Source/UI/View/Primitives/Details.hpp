#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <vector>

namespace shuba::ui {
// Measure the same shaped text we draw. This also handles long URLs and
// identifiers that have no spaces to use as line breaks.
class WrappedText final {
public:
	WrappedText(juce::String text, juce::FontOptions font, juce::Colour colour);
	[[nodiscard]] int height(int width);
	void draw(juce::Graphics& graphics, int x, int y) const;

private:
	juce::AttributedString value;
	juce::TextLayout lines;
	int measured_width{};
};

struct DetailHeading final {
	juce::String name;
	juce::String classification;
	juce::String status;
	juce::Colour status_colour;
};

class DetailHeadingComponent final : public juce::Component {
public:
	explicit DetailHeadingComponent(DetailHeading model);
	[[nodiscard]] int preferred_height(int width);
	void paint(juce::Graphics& graphics) override;

private:
	WrappedText name;
	WrappedText classification;
	juce::String status;
	juce::Colour status_colour;
	int badge_width{};
	int label_offset{};
	int subtitle_y{};
};

struct Property final {
	juce::String label;
	juce::String value;
	bool highlight{};
};

class PropertyGroupComponent final : public juce::Component {
public:
	explicit PropertyGroupComponent(std::vector<Property> properties);
	[[nodiscard]] int preferred_height(int width);
	void paint(juce::Graphics& graphics) override;

private:
	struct Row final {
		WrappedText label;
		WrappedText value;
		juce::Point<int> label_position;
		juce::Point<int> value_position;
		int top{};
	};

	std::vector<Row> rows;
	int layout_width{-1};
	int layout_height{};
};
}	 // namespace shuba::ui
