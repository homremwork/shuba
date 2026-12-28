#include "UI/View/Primitives/ChoiceList.hpp"

#include "Catalog/Search.hpp"
#include "Localization/Facade.hpp"
#include "UI/View/Primitives/Palette.hpp"

#include <algorithm>
#include <utility>

namespace shuba::ui {
namespace {
constexpr int padding		 = 10;
constexpr int heading_height = 30;
constexpr int control_height = 46;
constexpr int gap			 = 6;
constexpr int row_height	 = control_height + gap;
using Message				 = localization::MessageId;
}	 // namespace

ChoiceListComponent::ChoiceListComponent(
	ChoiceState& position, localization::Localization& localization,
	juce::String title, std::vector<ChipGridComponent::Action> options,
	int columns)
	: state(position)
	, heading(std::move(title))
	, choices(std::move(options))
	, column_count(std::max(1, columns)) {
	setOpaque(true);
	setTitle(heading);
	labels.reserve(choices.size());
	for (const auto& choice : choices)
		labels.push_back(
			catalog::normalize_search_text(choice.label.toStdString()));

	const auto text = [&](Message id) {
		return juce_text(localization.text(id));
	};
	empty_text = text(Message::CatalogNoMatches);
	style_text_editor(search);
	search.setTextToShowWhenEmpty(text(Message::ChoiceSearch),
								  muted_text_colour());
	search.setTitle(heading.isEmpty() ? text(Message::ChoiceSearch) : heading);
	search.setText(juce_text(state.query), juce::dontSendNotification);
	search.onTextChange = [this] {
		state.query = search.getText().toStdString();
		state.page	= 0;
		filter();
	};
	search.onReturnKey =
		search.onEscapeKey = [this] { search.giveAwayKeyboardFocus(); };
	addAndMakeVisible(search);
	const auto prepare = [&](TouchSafeTextButton& button, Message label) {
		style_text_button(button);
		button.setButtonText(text(label));
		button.setTitle(text(label));
		button.setTooltip(text(label));
		addChildComponent(button);
	};
	prepare(clear, Message::Clear);
	prepare(previous, Message::Previous);
	prepare(next, Message::Next);
	clear.setButtonText(juce::String::charToString(0x00d7));
	clear.onClick = [this] {
		search.setText({}, juce::dontSendNotification);
		state = {};
		filter();
	};
	previous.onClick = [this] {
		if (state.page > 0)
			--state.page;
		show_page();
	};
	next.onClick = [this] {
		++state.page;
		show_page();
	};
	setEnabled(
		std::ranges::any_of(choices, &ChipGridComponent::Action::enabled));
	filter();
}

void ChoiceListComponent::filter() {
	const auto tokens = catalog::tokenize_normalized_search_text(
		catalog::normalize_search_text(state.query));
	matches.clear();
	for (std::size_t i = 0; i < labels.size(); ++i)
		if (std::ranges::all_of(tokens, [&](const auto& token) {
			return labels[i].find(token) != std::string::npos;
		}))
			matches.push_back(i);
	clear.setVisible(!state.query.empty());
	show_page();
}

void ChoiceListComponent::show_page() {
	const auto last_page =
		matches.empty() ? std::size_t{} : (matches.size() - 1) / page_size;
	state.page		 = std::min(state.page, last_page);
	const auto first = state.page * page_size;
	const auto end	 = std::min(first + page_size, matches.size());
	std::vector<ChipGridComponent::Action> page;
	page.reserve(end - first);
	for (auto i = first; i < end; ++i)
		page.push_back(choices[matches[i]]);
	previous.setVisible(last_page > 0);
	previous.setEnabled(state.page > 0);
	next.setVisible(last_page > 0);
	next.setEnabled(state.page < last_page);
	grid_height = ChipGridComponent::preferred_height(
		static_cast<int>(page.size()), column_count, false);
	grid.reset();
	if (!page.empty()) {
		grid = std::make_unique<ChipGridComponent>(
			juce::String{}, std::move(page), column_count);
		addAndMakeVisible(*grid);
	}
	resized();
	repaint();
	if (height_changed)
		height_changed();
}

int ChoiceListComponent::preferred_height(int) const noexcept {
	return 2 * padding + (heading.isEmpty() ? 0 : heading_height) + row_height
		   + (previous.isVisible() ? row_height : 0) + grid_height;
}

void ChoiceListComponent::resized() {
	auto area = getLocalBounds().reduced(padding);
	if (heading.isNotEmpty())
		heading_bounds = area.removeFromTop(heading_height);
	auto editor = area.removeFromTop(row_height).withTrimmedBottom(gap);
	if (clear.isVisible()) {
		clear.setBounds(editor.removeFromRight(control_height));
		editor.removeFromRight(gap);
	}
	search.setBounds(editor);
	if (previous.isVisible()) {
		auto controls = area.removeFromTop(row_height).withTrimmedBottom(gap);
		const auto button_width = std::min(124, controls.getWidth() * 35 / 100);
		previous.setBounds(controls.removeFromLeft(button_width));
		next.setBounds(controls.removeFromRight(button_width));
		page_bounds = controls;
	}
	if (grid)
		grid->setBounds(area.removeFromTop(grid_height));
}

void ChoiceListComponent::paint(juce::Graphics& graphics) {
	graphics.fillAll(background_colour());
	draw_card_background(graphics, getLocalBounds(), panel_colour(), false);
	graphics.setColour(text_colour());
	graphics.setFont(juce::FontOptions(15.5f, juce::Font::bold));
	if (heading.isNotEmpty())
		graphics.drawFittedText(heading, heading_bounds,
								juce::Justification::centredLeft, 1, 0.9f);
	graphics.setFont(juce::FontOptions(14.5f));
	graphics.setColour(muted_text_colour());
	if (previous.isVisible()) {
		const auto page =
			juce::String(static_cast<juce::int64>(state.page + 1));
		const auto count = juce::String(
			static_cast<juce::int64>((matches.size() - 1) / page_size + 1));
		graphics.drawFittedText(page + " / " + count, page_bounds,
								juce::Justification::centred, 1, 0.85f);
	}
	if (!grid)
		graphics.drawFittedText(
			empty_text,
			getLocalBounds().reduced(padding).removeFromBottom(grid_height),
			juce::Justification::centred, 2, 0.9f);
}
}	 // namespace shuba::ui
