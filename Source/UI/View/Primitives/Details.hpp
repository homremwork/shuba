#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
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

// The same labels and counts appear on More, Recovery and the restore
// comparison. An unavailable current catalog is represented by dashes.
struct CatalogCounts final {
	std::array<juce::String, 3> labels;
	std::array<juce::String, 3> current;
	juce::String current_title;
	std::array<juce::String, 3> incoming;
	juce::String incoming_title;
};

class CatalogCountsComponent final : public juce::Component {
public:
	explicit CatalogCountsComponent(CatalogCounts counts);
	[[nodiscard]] int preferred_height(int width) const noexcept;
	void paint(juce::Graphics& graphics) override;

private:
	void paint_totals(juce::Graphics& graphics) const;
	void paint_comparison(juce::Graphics& graphics) const;
	CatalogCounts model;
};

struct Property final {
	juce::String label;
	juce::String value;
	bool highlight{};
};

class PropertyGroupComponent final : public juce::Component {
public:
	explicit PropertyGroupComponent(const std::vector<Property>& properties);
	[[nodiscard]] int preferred_height(int width);
	void paint(juce::Graphics& graphics) override;

private:
	struct Row final {
		WrappedText label;
		WrappedText value;
		int single_line_value_width{};
		juce::Point<int> label_position;
		juce::Point<int> value_position;
		int top{};
	};

	std::vector<Row> rows;
	int layout_width{-1};
	int layout_height{};
};
}	 // namespace shuba::ui
