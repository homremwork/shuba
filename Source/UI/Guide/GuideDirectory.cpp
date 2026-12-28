#include "UI/Guide/GuideDirectory.hpp"

#include "Catalog/Search.hpp"
#include "Localization/Facade.hpp"
#include "UI/View/Primitives/Palette.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>

namespace shuba::ui {
namespace {
using Message					= localization::MessageId;
constexpr std::size_t page_size = 12;

juce::String fraction(GuidePosition position) {
	return juce::String(static_cast<int>(position.step + 1)) + " / "
		   + juce::String(
			   static_cast<int>(guide_chapter(position.topic).steps.size()));
}
}	 // namespace

void GuideIconButton::paintButton(juce::Graphics& g, bool hovered,
								  bool pressed) {
	const auto area = getLocalBounds().toFloat();
	g.setColour(pressed || hovered || hasKeyboardFocus(false)
					? selected_colour()
					: surface_colour());
	g.fillRoundedRectangle(area.reduced(2), 12);
	draw_icon(g, icon, area.withSizeKeepingCentre(20, 20),
			  text_colour().withMultipliedAlpha(isEnabled() ? 1.0f : 0.38f));
}

GuideDirectory::GuideDirectory(localization::Localization& loc,
							   std::function<void(GuidePosition)> select_step,
							   std::function<void()> back)
	: localization(loc), select(std::move(select_step)) {
	addAndMakeVisible(viewport);
	viewport.setViewedComponent(&content, false);
	viewport.setScrollBarsShown(true, false);
	viewport.setScrollBarThickness(4);
	viewport.setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::nonHover);
	style_text_editor(search);
	const auto placeholder = text(Message::GuideSearch);
	search.setTitle(placeholder);
	search.setName(placeholder);
	search.setTextToShowWhenEmpty(placeholder, muted_text_colour());
	search.setScrollbarsShown(false);
	search.setIndents(0, 0);
	search.setBorder({0, 0, 0, 0});
	search.setInputRestrictions(128);
	for (auto colour : {juce::TextEditor::backgroundColourId,
						juce::TextEditor::outlineColourId,
						juce::TextEditor::focusedOutlineColourId})
		search.setColour(colour, juce::Colours::transparentBlack);
	search.onTextChange = [this] {
		if (chapter)
			return;
		visible_results = page_size;
		matches =
			find_guide_steps(localization, search.getText().toStdString());
		rebuild();
	};
	search.onEscapeKey = std::move(back);
	search.onReturnKey = [this] {
		if (!matches.empty())
			select(matches.front());
		else
			search.giveAwayKeyboardFocus();
	};
	addChildComponent(search);
	clear.setTitle(text(Message::GuideSearchClear));
	clear.setName(clear.getTitle());
	clear.setButtonText(clear.getTitle());
	clear.onClick = [this] {
		if (clear_search() && isShowing())
			search.grabKeyboardFocus();
	};
	addChildComponent(clear);
}

GuideDirectory::~GuideDirectory() {
	viewport.setViewedComponent(nullptr, false);
}

juce::String GuideDirectory::text(Message id) const {
	return juce_text(localization.text(id));
}

void GuideDirectory::reset_query() {
	search.setText({}, juce::dontSendNotification);
	matches.clear();
	visible_results = page_size;
}

bool GuideDirectory::clear_search() {
	if (chapter || search.isEmpty())
		return false;
	reset_query();
	rebuild();
	return true;
}

void GuideDirectory::show_topics(std::optional<GuidePosition> context,
								 std::optional<GuidePosition> resume) {
	chapter.reset();
	on_screen = context;
	resume_at = resume;
	reset_query();
	rebuild();
}

void GuideDirectory::show_chapter(GuidePosition position) {
	chapter = position;
	reset_query();
	rebuild();
}

void GuideDirectory::add_topics() {
	content.add_label(text(Message::GuideDescription), 54);
	if (resume_at) {
		const auto& group = guide_chapter(resume_at->topic);
		auto& resume =
			content.add_button(text(Message::GuideResume), 60, Icon::History,
							   text(group.steps[resume_at->step].title)
								   + juce_text("  ·  ") + fraction(*resume_at));
		resume.onClick = [this, position = *resume_at] { select(position); };
	}
	if (on_screen && resume_at != on_screen) {
		auto& here =
			content.add_button(text(Message::GuideHere), 52, Icon::Help);
		here.onClick = [this, position = *on_screen] { select(position); };
	}
	for (const auto& group : guide_chapters()) {
		auto& row	= content.add_button(text(group.title), 52, group.icon);
		row.onClick = [this, topic = group.topic] { select({topic, 0}); };
	}
}

void GuideDirectory::add_outline(GuidePosition current) {
	const auto& group = guide_chapter(current.topic);
	for (std::size_t n = 0; n < group.steps.size(); ++n) {
		const auto label = juce::String(static_cast<int>(n + 1)) + ".  "
						   + text(group.steps[n].title);
		const bool active = n == current.step;
		auto& row		  = content.add_button(
			label, 52, active ? Icon::Location : Icon::None,
			active ? text(Message::GuideCurrentStep) : juce::String{});
		row.onClick = [this, position = GuidePosition{current.topic, n}] {
			select(position);
		};
		if (active)
			current_row = &row;
	}
}

void GuideDirectory::add_results() {
	if (matches.empty()) {
		content.add_empty_state(Icon::Search, text(Message::GuideSearchEmpty),
								text(Message::GuideSearchHint));
		return;
	}
	content.add_heading(
		{.title = juce_text(localization.result_count(matches.size()))});
	for (std::size_t n = 0; n < std::min(matches.size(), visible_results);
		 ++n) {
		const auto position = matches[n];
		const auto& group	= guide_chapter(position.topic);
		auto& row			= content.add_button(
			  text(group.steps[position.step].title), 58, group.icon,
			  text(group.title) + juce_text("  ·  ") + fraction(position));
		row.onClick = [this, position] { select(position); };
	}
	if (matches.size() <= visible_results)
		return;
	auto& more =
		content.add_button(text(Message::CatalogShowMore), 52, Icon::Down);
	more.onClick = [this] { show_more(); };
}

void GuideDirectory::show_more() {
	const auto y = viewport.getViewPositionY();
	visible_results += page_size;
	rebuild();
	viewport.setViewPosition(0, y);
}

void GuideDirectory::rebuild() {
	current_row = nullptr;
	content.begin_rebuild();
	content.clear_rows();
	if (chapter)
		add_outline(*chapter);
	else if (catalog::normalize_search_text(search.getText().toStdString())
				 .empty())
		add_topics();
	else
		add_results();
	content.end_rebuild();
	viewport.setViewPosition(0, 0);
	resized();
}

void GuideDirectory::layout_search() {
	search.setVisible(!chapter);
	clear.setVisible(!chapter && !search.isEmpty());
	auto edit = search_bounds.withTrimmedLeft(38);
	if (clear.isVisible())
		clear.setBounds(edit.removeFromRight(46).reduced(1));
	search.setBounds(edit.withTrimmedRight(6));
}

void GuideDirectory::resized() {
	auto area	  = getLocalBounds();
	search_bounds = {};
	if (!chapter) {
		search_bounds = area.removeFromTop(50).reduced(6, 2);
		area.removeFromTop(4);
	}
	layout_search();
	viewport.setBounds(area);
	content.setSize(
		std::max(1, area.getWidth() - viewport.getScrollBarThickness()),
		content.getHeight());
	if (current_row != nullptr)
		viewport.setViewPosition(
			0, std::max(0, current_row->getBounds().getCentreY()
							   - viewport.getViewHeight() / 2));
	repaint();
}

void GuideDirectory::paint(juce::Graphics& graphics) {
	if (search_bounds.isEmpty())
		return;
	draw_card_background(graphics, search_bounds, background_colour(),
						 search.hasKeyboardFocus(false));
	draw_icon(
		graphics, Icon::Search,
		search_bounds.withWidth(38).toFloat().withSizeKeepingCentre(20, 20),
		muted_text_colour());
}
}	 // namespace shuba::ui
