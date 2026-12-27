#pragma once

#include "UI/AppShell/ContentComponent.hpp"
#include "UI/Guide/GuideBook.hpp"
#include "UI/View/Primitives/TouchGuards.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cstddef>
#include <functional>
#include <optional>
#include <vector>

namespace shuba::ui {
// Guide controls keep the localized action name even when only the symbol
// is painted. The same close affordance clears a search and dismisses a card.
class GuideIconButton : public juce::TextButton {
public:
	explicit GuideIconButton(Icon value) : icon(value) {}
	void paintButton(juce::Graphics& graphics, bool hovered,
					 bool pressed) override;

private:
	Icon icon;
};

// Directory and chapter outline share a read-only list of guide positions.
// There is deliberately no catalog, route or editor dependency here.
class GuideDirectory final : public juce::Component {
public:
	GuideDirectory(localization::Localization& localization,
				   std::function<void(GuidePosition)> select_step,
				   std::function<void()> back);
	~GuideDirectory() override;
	void show_topics(std::optional<GuidePosition> context,
					 std::optional<GuidePosition> resume);
	void show_chapter(GuidePosition position);
	[[nodiscard]] bool clear_search();
	void resized() override;
	void paint(juce::Graphics& graphics) override;

private:
	void rebuild();
	void add_topics();
	void add_outline(GuidePosition current);
	void add_results();
	void show_more();
	void reset_query();
	void layout_search();
	[[nodiscard]] juce::String text(localization::MessageId id) const;

	localization::Localization& localization;
	std::function<void(GuidePosition)> select;
	std::optional<GuidePosition> on_screen;
	std::optional<GuidePosition> resume_at;
	std::optional<GuidePosition> chapter;
	std::vector<GuidePosition> matches;
	std::size_t visible_results{};
	juce::TextEditor search;
	TouchSafeButton<GuideIconButton> clear{Icon::Close};
	ContentComponent content;
	juce::Viewport viewport;
	juce::Rectangle<int> search_bounds;
	juce::Component::SafePointer<juce::Button> current_row;
};
}	 // namespace shuba::ui
