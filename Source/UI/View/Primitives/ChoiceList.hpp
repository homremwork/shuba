#pragma once

#include "UI/View/ChoiceState.hpp"
#include "UI/View/Primitives/Forms.hpp"

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace shuba::ui {
// Large catalogs may have thousands of distinct labels. Keep a single
// searchable page of buttons alive and reuse the editor between keystrokes.
class ChoiceListComponent final : public juce::Component {
public:
	static constexpr std::size_t page_size = 6;
	ChoiceListComponent(ChoiceState& position,
						localization::Localization& localization,
						juce::String title,
						std::vector<ChipGridComponent::Action> options,
						int columns);

	[[nodiscard]] int preferred_height(int width) const noexcept;
	void resized() override;
	void paint(juce::Graphics& graphics) override;

	std::function<void()> height_changed;

private:
	void filter();
	void show_page();

	ChoiceState& state;
	juce::String heading;
	juce::String empty_text;
	std::vector<ChipGridComponent::Action> choices;
	std::vector<std::string> labels;
	std::vector<std::size_t> matches;
	int column_count{};
	int grid_height{};
	juce::TextEditor search;
	TouchSafeTextButton clear;
	TouchSafeTextButton previous;
	TouchSafeTextButton next;
	std::unique_ptr<ChipGridComponent> grid;
	juce::Rectangle<int> page_bounds;
	juce::Rectangle<int> heading_bounds;
};
}	 // namespace shuba::ui
