#include "UI/Guide/GuideOverlay.hpp"

#include "Localization/Facade.hpp"
#include "UI/AppShell/ContentComponent.hpp"
#include "UI/Guide/GuideExample.hpp"
#include "UI/View/Primitives/Palette.hpp"
#include "UI/View/Primitives/TouchGuards.hpp"

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

namespace shuba::ui {
namespace {
using Message					  = localization::MessageId;
using Rect						  = juce::Rectangle<int>;
constexpr int header_height		  = 48;
constexpr int footer_height		  = 70;
constexpr int body_inset		  = 16;
constexpr int gap				  = 14;
constexpr int minimum_copy_height = 54;
constexpr int preferred_width	  = 416;

enum class Edge : std::uint8_t { Above, Below, Left, Right };
struct Placement final {
	Rect room;
	Edge edge;
};

[[nodiscard]] int side_panel_width(Rect safe) {
	return safe.getWidth() >= 510 && safe.getHeight() < 404
			   ? std::min(360, safe.getWidth() * 49 / 100)
			   : 0;
}

[[nodiscard]] Placement choose_room(Rect safe, Rect focus) {
	if (const auto width = side_panel_width(safe); width > 0) {
		if (focus.getCentreX() <= safe.getCentreX())
			return {safe.removeFromRight(width), Edge::Right};
		return {safe.removeFromLeft(width), Edge::Left};
	}
	const auto width   = std::min(preferred_width, safe.getWidth());
	const auto x	   = std::clamp(focus.getCentreX() - width / 2, safe.getX(),
									safe.getRight() - width);
	safe			   = safe.withX(x).withWidth(width);
	const auto minimum = std::min(
		header_height + footer_height + minimum_copy_height, safe.getHeight());
	if (focus.getCentreY() <= safe.getCentreY()) {
		const auto top =
			std::min(focus.getBottom() + gap, safe.getBottom() - minimum);
		return {safe.withTop(top), Edge::Below};
	}
	return {
		safe.withBottom(std::max(focus.getY() - gap, safe.getY() + minimum)),
		Edge::Above};
}

[[nodiscard]] Rect position_card(Placement placement, int height) {
	auto region = placement.room;
	switch (placement.edge) {
		case Edge::Above:
			return region.removeFromBottom(height);
		case Edge::Below:
			return region.removeFromTop(height);
		case Edge::Left:
		case Edge::Right:
			return region.withSizeKeepingCentre(region.getWidth(), height);
	}
	return region;
}

[[nodiscard]] Rect visible_focus(Rect focus, Rect card, Edge edge) {
	switch (edge) {
		case Edge::Above:
			return focus.withTop(
				std::max(focus.getY(), card.getBottom() + gap));
		case Edge::Below:
			return focus.withBottom(
				std::min(focus.getBottom(), card.getY() - gap));
		case Edge::Right:
			return focus.withRight(
				std::min(focus.getRight(), card.getX() - gap));
		case Edge::Left:
			return focus.withLeft(
				std::max(focus.getX(), card.getRight() + gap));
	}
	return focus;
}

class IconControl : public juce::TextButton {
public:
	explicit IconControl(Icon value) : icon(value) {}
	void paintButton(juce::Graphics& g, bool hovered, bool pressed) override {
		const auto area = getLocalBounds().toFloat();
		g.setColour(pressed || hovered ? elevated_surface_colour()
									   : surface_colour());
		g.fillRoundedRectangle(area.reduced(2), 12);
		draw_icon(
			g, icon, area.withSizeKeepingCentre(20, 20),
			text_colour().withMultipliedAlpha(isEnabled() ? 1.0f : 0.38f));
	}

private:
	Icon icon;
};

class GuideCopy final : public juce::Component {
public:
	int measure(juce::String title, juce::String text, int width) {
		setTitle(title);
		setDescription(text);
		const auto prepare =
			[width](juce::TextLayout& layout, const juce::String& value,
					juce::FontOptions options, juce::Colour colour) {
			juce::AttributedString attributed;
			attributed.append(value, juce::Font(options), colour);
			attributed.setJustification(juce::Justification::topLeft);
			attributed.setWordWrap(juce::AttributedString::byWord);
			attributed.setLineSpacing(2.0f);
			layout.createLayout(attributed,
								static_cast<float>(std::max(1, width)));
			return static_cast<int>(std::ceil(layout.getHeight()));
		};
		body_y =
			prepare(heading, title, juce::FontOptions(20.0f, juce::Font::bold),
					text_colour())
			+ 6;
		return body_y
			   + prepare(body, text, juce::FontOptions(16.0f),
						 juce::Colour{0xffd3dfed})
			   + 3;
	}
	void paint(juce::Graphics& g) override {
		auto bounds = getLocalBounds().toFloat();
		heading.draw(g, bounds.removeFromTop(static_cast<float>(body_y)));
		body.draw(g, bounds);
	}

private:
	juce::TextLayout heading;
	juce::TextLayout body;
	int body_y{};
};

void label(juce::Button& button, const juce::String& text) {
	button.setTitle(text);
	button.setName(text);
	button.setButtonText(text);
}

void draw_pointer(juce::Graphics& g, Rect card, Rect focus, Edge edge) {
	const auto x = static_cast<float>(
		std::clamp(focus.getCentreX(), card.getX() + 24, card.getRight() - 24));
	const auto y	= static_cast<float>(std::clamp(
		   focus.getCentreY(), card.getY() + 20, card.getBottom() - 20));
	const auto area = card.toFloat();
	juce::Path pointer;
	switch (edge) {
		case Edge::Below:
			pointer.addTriangle(x - 9, area.getY() + 1, x, area.getY() - 8,
								x + 9, area.getY() + 1);
			break;
		case Edge::Above:
			pointer.addTriangle(x - 9, area.getBottom() - 1, x,
								area.getBottom() + 8, x + 9,
								area.getBottom() - 1);
			break;
		case Edge::Left:
			pointer.addTriangle(area.getRight() - 1, y - 9, area.getRight() + 8,
								y, area.getRight() - 1, y + 9);
			break;
		case Edge::Right:
			pointer.addTriangle(area.getX() + 1, y - 9, area.getX() - 8, y,
								area.getX() + 1, y + 9);
			break;
	}
	g.setColour(accent_colour());
	g.fillPath(pointer);
}
}	 // namespace

class GuideOverlay::Presentation final {
public:
	Presentation(GuideOverlay& parent, localization::Localization& loc,
				 Callbacks actions)
		: overlay(parent), localization(loc), callbacks(std::move(actions)) {
		overlay.setInterceptsMouseClicks(true, true);
		overlay.setWantsKeyboardFocus(true);
		overlay.setFocusContainerType(
			FocusContainerType::keyboardFocusContainer);
		overlay.addAndMakeVisible(close_button);
		overlay.addAndMakeVisible(previous);
		overlay.addAndMakeVisible(next);
		overlay.addAndMakeVisible(contents);
		overlay.addAndMakeVisible(viewport);
		viewport.setScrollBarsShown(true, false);
		viewport.setScrollBarThickness(4);
		viewport.setScrollOnDragMode(
			juce::Viewport::ScrollOnDragMode::nonHover);
		label(close_button, text(Message::GuideClose));
		label(previous, text(Message::GuideBack));
		label(contents, text(Message::GuideIndex));
		style_text_button(next);
		style_text_button(contents);
		next.setColour(juce::TextButton::buttonColourId, accent_colour());
		next.setColour(juce::TextButton::textColourOffId, background_colour());
		close_button.onClick = [this] { overlay.close(); };
		contents.onClick	 = [this] { index(true); };
		previous.onClick	 = [this] { move(-1); };
		next.onClick		 = [this] { move(1); };
	}
	~Presentation() { viewport.setViewedComponent(nullptr, false); }

	[[nodiscard]] juce::String text(Message message) const {
		return juce_text(localization.text(message));
	}

	void move(int direction) {
		if (directory)
			return;
		const auto count = guide_chapter(current.topic).steps.size();
		if (direction < 0 && current.step > 0)
			overlay.show_step({current.topic, current.step - 1});
		else if (direction > 0 && current.step + 1 < count)
			overlay.show_step({current.topic, current.step + 1});
		else if (direction > 0)
			overlay.close();
	}

	void index(bool resume) {
		directory  = true;
		can_resume = resume;
		background = {};
		geometry   = {};
		directory_content.begin_rebuild();
		directory_content.clear_rows();
		directory_content.add_label(text(Message::GuideDescription), 54);
		if (live_page != GuidePage::Other) {
			auto& here = directory_content.add_button(text(Message::GuideHere),
													  52, Icon::Help);
			here.onClick = [this] {
				overlay.show_step(guide_entry(live_page));
			};
		}
		for (const auto& group : guide_chapters()) {
			auto& row =
				directory_content.add_button(text(group.title), 52, group.icon);
			row.onClick = [this, topic = group.topic] {
				overlay.show_step({topic, 0});
			};
		}
		directory_content.end_rebuild();
		viewport.setViewedComponent(&directory_content, false);
		viewport.setViewPosition(0, 0);
		update(false);
		announce(text(Message::GuideBrowse), text(Message::GuideDescription));
	}

	void announce(const juce::String& title, const juce::String& body) {
		overlay.setTitle(title);
		overlay.setDescription(body);
		if (!overlay.isShowing())
			return;
		overlay.grabKeyboardFocus();
		juce::AccessibilityHandler::postAnnouncement(
			title + ". " + body,
			juce::AccessibilityHandler::AnnouncementPriority::medium);
	}

	void select(GuidePosition position) {
		const auto& group = guide_chapter(position.topic);
		current			  = {group.topic,
							 std::min(position.step, group.steps.size() - 1)};
		directory		  = false;
		viewport.setViewedComponent(&copy, false);
		viewport.setViewPosition(0, 0);
		update(true);
		const auto& step = group.steps[current.step];
		announce(text(step.title), text(step.body));
	}

	void update(bool new_frame) {
		if (safe.isEmpty() || overlay.getLocalBounds().isEmpty())
			return;
		const auto show_steps = !directory;
		for (auto* button : {static_cast<juce::Button*>(&previous),
							 static_cast<juce::Button*>(&contents),
							 static_cast<juce::Button*>(&next)})
			button->setVisible(show_steps);
		if (directory) {
			auto region =
				safe.withSizeKeepingCentre(std::min(safe.getWidth(), 464),
										   std::min(safe.getHeight(), 708));
			geometry = {.card = region};
			close_button.setBounds(
				region.removeFromTop(52).removeFromRight(52).reduced(3));
			viewport.setBounds(region.reduced(6, 5));
			directory_content.setSize(viewport.getWidth(),
									  directory_content.getHeight());
			overlay.repaint();
			return;
		}

		const auto& group = guide_chapter(current.topic);
		const auto& step  = group.steps[current.step];
		if (new_frame)
			frame_for_step(step);
		Rect focus = full_target.expanded(3).getIntersection(safe);
		if (full_target.isEmpty())
			focus = {};
		const auto placement  = choose_room(safe, focus);
		edge				  = placement.edge;
		const auto width	  = placement.room.getWidth();
		const auto copy_width = std::max(1, width - 2 * body_inset - 4);
		const auto height =
			copy.measure(text(step.title), text(step.body), copy_width);
		const auto wanted_height = height + header_height + footer_height;
		auto area				 = position_card(
			   placement, std::min(wanted_height, placement.room.getHeight()));
		if (full_target.isEmpty())
			area = area.withCentre(safe.getCentre());
		geometry.card	   = area;
		geometry.highlight = visible_focus(focus, area, edge);
		auto header		   = area.removeFromTop(header_height);
		close_button.setBounds(header.removeFromRight(48).reduced(2));
		auto footer = area.removeFromBottom(footer_height);
		progress	= footer.removeFromTop(17).reduced(body_inset, 7);
		footer		= footer.reduced(12, 3);
		previous.setBounds(footer.removeFromLeft(46).withHeight(46));
		previous.setEnabled(current.step > 0);
		footer.removeFromLeft(6);
		next.setBounds(footer.removeFromRight(footer.getWidth() * 45 / 100)
						   .withHeight(46));
		footer.removeFromRight(6);
		contents.setBounds(footer.withHeight(46));
		label(next, text(current.step + 1 == group.steps.size()
							 ? Message::GuideDone
							 : Message::GuideNext));
		header_area = header.reduced(body_inset, 0);
		viewport.setBounds(area.reduced(body_inset, 0));
		copy.setSize(copy_width, height);
		overlay.repaint();
	}

	void frame_for_step(const GuideStep& step) {
		full_target = {};
		background	= {};
		if (callbacks.locate && same_guide_screen(step.page, live_page))
			full_target = callbacks.locate(step.target);
		// A wide chip grid or field cannot share a landscape row with the
		// instructions. Reflow it in the read-only example column instead of
		// hiding part of the live control underneath the card.
		auto scene = safe;
		if (const auto width = side_panel_width(safe); width > 0) {
			scene.removeFromRight(width + gap);
			const auto card = choose_room(safe, full_target).room;
			if (full_target.intersects(card.expanded(gap)))
				full_target = {};
		}
		geometry.example = full_target.isEmpty();
		if (geometry.example) {
			auto frame = make_guide_example(
				step, localization, overlay.getLocalBounds(), scene,
				juce::Component::getApproximateScaleFactorForComponent(
					&overlay));
			full_target = frame.highlight;
			background	= std::move(frame.image);
		}
	}

	void paint(juce::Graphics& g) const {
		if (background.isValid())
			g.drawImage(background, overlay.getLocalBounds().toFloat());
		const auto hole = geometry.highlight.toFloat();
		juce::Path shade;
		shade.setUsingNonZeroWinding(false);
		shade.addRectangle(overlay.getLocalBounds().toFloat());
		if (!hole.isEmpty())
			shade.addRoundedRectangle(hole, 12);
		g.setColour(juce::Colour{0xc3040a13});
		g.fillPath(shade);
		if (!hole.isEmpty()) {
			g.setColour(accent_colour().withAlpha(0.18f));
			g.drawRoundedRectangle(hole.expanded(1), 13, 7.0f);
			g.setColour(accent_colour());
			g.drawRoundedRectangle(hole, 12, 2.1f);
		}
		const auto card = geometry.card;
		if (card.isEmpty())
			return;
		g.setColour(panel_colour());
		g.fillRoundedRectangle(card.toFloat(), 17);
		g.setColour(accent_colour().withAlpha(0.58f));
		g.drawRoundedRectangle(card.toFloat().reduced(0.7f), 17, 1.3f);
		if (directory) {
			g.setFont(juce::FontOptions(21, juce::Font::bold));
			g.setColour(text_colour());
			g.drawFittedText(
				text(Message::GuideBrowse),
				card.withHeight(52).withTrimmedLeft(16).withTrimmedRight(54),
				juce::Justification::centredLeft, 2);
			return;
		}
		if (!hole.isEmpty())
			draw_pointer(g, card, geometry.highlight, edge);
		const auto count =
			static_cast<int>(guide_chapter(current.topic).steps.size());
		const auto step = static_cast<int>(current.step) + 1;
		auto header		= header_area;
		g.setFont(juce::FontOptions(14.5f, juce::Font::bold));
		g.setColour(muted_text_colour());
		g.drawText(juce::String(step) + " / " + juce::String(count),
				   header.removeFromRight(55),
				   juce::Justification::centredRight);
		const auto tint = geometry.example ? warning_colour() : accent_colour();
		draw_icon(
			g,
			geometry.example ? guide_chapter(current.topic).icon : Icon::Help,
			header.removeFromLeft(20).toFloat().withSizeKeepingCentre(17, 17),
			tint);
		header.removeFromLeft(6);
		g.setColour(tint);
		g.drawFittedText(
			text(geometry.example ? Message::GuideSample : Message::GuideHere),
			header, juce::Justification::centredLeft, 2);
		g.setColour(surface_colour());
		g.fillRoundedRectangle(progress.toFloat(), 1.5f);
		g.setColour(accent_colour());
		g.fillRoundedRectangle(
			progress.withWidth(progress.getWidth() * step / count).toFloat(),
			1.5f);
	}

	GuideOverlay& overlay;
	localization::Localization& localization;
	Callbacks callbacks;
	GuidePage live_page{GuidePage::Other};
	GuidePosition current;
	bool directory{};
	bool can_resume{};
	GuideLayout geometry;
	Rect safe;
	Rect full_target;
	Rect header_area;
	Rect progress;
	Edge edge{};
	juce::Image background;
	GuideCopy copy;
	ContentComponent directory_content;
	juce::Viewport viewport;
	TouchSafeButton<IconControl> close_button{Icon::Close};
	TouchSafeButton<IconControl> previous{Icon::Back};
	TouchSafeTextButton contents;
	TouchSafeTextButton next;
};

GuideOverlay::GuideOverlay(localization::Localization& loc, Callbacks callbacks)
	: presentation(
		  std::make_unique<Presentation>(*this, loc, std::move(callbacks))) {}
GuideOverlay::~GuideOverlay() = default;

void GuideOverlay::layout(Rect bounds, Rect safe) {
	const bool changed = getBounds() != bounds || presentation->safe != safe;
	setBounds(bounds);
	presentation->safe = safe.getIntersection(getLocalBounds());
	if (changed && isVisible())
		presentation->update(true);
}

void GuideOverlay::open(GuidePage page, bool directory) {
	presentation->live_page = page;
	setVisible(true);
	toFront(false);
	if (directory)
		presentation->index(false);
	else
		show_step(guide_entry(page));
}

void GuideOverlay::show_step(GuidePosition position) {
	presentation->select(position);
}

void GuideOverlay::refresh_target() {
	if (isVisible() && !presentation->directory
		&& !presentation->geometry.example)
		presentation->update(true);
}

void GuideOverlay::close() {
	if (!isVisible())
		return;
	setVisible(false);
	presentation->background = {};
	if (presentation->callbacks.dismissed)
		presentation->callbacks.dismissed();
}

bool GuideOverlay::handle_back() {
	if (!isVisible())
		return false;
	if (presentation->directory && presentation->can_resume)
		show_step(presentation->current);
	else
		close();
	return true;
}

bool GuideOverlay::keyPressed(const juce::KeyPress& key) {
	if (key == juce::KeyPress::escapeKey)
		return handle_back();
	if (key == juce::KeyPress::leftKey) {
		presentation->move(-1);
		return true;
	}
	if (key == juce::KeyPress::rightKey) {
		presentation->move(1);
		return true;
	}
	return false;
}

GuidePosition GuideOverlay::position() const {
	return presentation->current;
}
GuideLayout GuideOverlay::current_layout() const {
	return presentation->geometry;
}
bool GuideOverlay::showing_index() const {
	return presentation->directory;
}
void GuideOverlay::paint(juce::Graphics& graphics) {
	presentation->paint(graphics);
}
}	 // namespace shuba::ui
