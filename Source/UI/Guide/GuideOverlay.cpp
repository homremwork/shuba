#include "UI/Guide/GuideOverlay.hpp"

#include "Localization/Facade.hpp"
#include "UI/Guide/GuideDirectory.hpp"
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
constexpr int compact_footer_height = 60;
constexpr int body_inset		  = 16;
constexpr int gap				  = 14;
constexpr int minimum_copy_height = 54;
constexpr int preferred_width	  = 416;

enum class Edge : std::uint8_t { Above, Below, Left, Right };
struct Placement final {
	Rect room;
	Edge edge{};
};

[[nodiscard]] int side_panel_width(Rect safe) {
	return safe.getWidth() >= 436 && safe.getHeight() < 412
			   ? std::min(360, safe.getWidth() / 2)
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
	const auto minimum =
		std::min(header_height + compact_footer_height + minimum_copy_height,
				 safe.getHeight());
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

// The control owns its normal input. A transparent child follows any scrolling
// and is detached automatically if that row disappears during a rebuild.
class GuideHighlight final
	: public juce::Component
	, private juce::Timer {
public:
	GuideHighlight() {
		setAccessible(false);
		setInterceptsMouseClicks(false, false);
	}

	void show_on(juce::Component& target) {
		clear();
		setBounds(target.getLocalBounds());
		target.addAndMakeVisible(*this);
		startTimer(2500);
	}

	void clear() {
		stopTimer();
		if (auto* parent = getParentComponent())
			parent->removeChildComponent(this);
	}

	void paint(juce::Graphics& g) override {
		const auto frame = getLocalBounds().toFloat().reduced(2);
		g.setColour(accent_colour().withAlpha(.12f));
		g.fillRoundedRectangle(frame, 11);
		g.setColour(background_colour().withAlpha(.75f));
		g.drawRoundedRectangle(frame, 11, 5);
		g.setColour(accent_colour());
		g.drawRoundedRectangle(frame, 11, 2.5f);
	}

private:
	void timerCallback() override { clear(); }
};

class LocateButton : public juce::TextButton {
public:
	void paintButton(juce::Graphics& g, bool hover, bool down) override {
		auto box = getLocalBounds().reduced(2, 5);
		g.setColour(down || hover || hasKeyboardFocus(false)
						? selected_colour()
						: surface_colour());
		g.fillRoundedRectangle(box.toFloat(), 11);
		g.setColour(accent_colour());
		if (hasKeyboardFocus(false))
			g.drawRoundedRectangle(box.toFloat(), 11, 1.3f);
		box.reduce(5, 0);
		if (box.getWidth() > 95) {
			draw_icon(
				g, Icon::Focus,
				box.removeFromLeft(23).toFloat().withSizeKeepingCentre(17, 17),
				accent_colour());
		}
		g.setFont(juce::FontOptions(14.5f, juce::Font::bold));
		g.drawFittedText(getButtonText(), box, juce::Justification::centred, 1,
						 .91f);
	}
};

class StepControl : public juce::TextButton {
public:
	void display(GuidePosition position) {
		const auto& group = guide_chapter(position.topic);
		counter = juce::String(static_cast<int>(position.step + 1)) + " / "
				  + juce::String(static_cast<int>(group.steps.size()));
		setDescription(counter);
		repaint();
	}
	void paintButton(juce::Graphics& g, bool hovered, bool pressed) override {
		auto box = getLocalBounds().reduced(3, 5);
		g.setColour(pressed || hovered || hasKeyboardFocus(false)
						? selected_colour()
						: surface_colour());
		g.fillRoundedRectangle(box.toFloat(), 11);
		box.removeFromRight(6);
		draw_icon(g, Icon::Down, box.removeFromRight(16).toFloat(),
				  accent_colour());
		g.setColour(text_colour());
		g.setFont(juce::FontOptions(14.5f, juce::Font::bold));
		g.drawText(counter, box, juce::Justification::centred);
	}

private:
	juce::String counter;
};

class GuideCopy final : public juce::Component {
public:
	int measure(juce::String title, juce::String text, int width,
				bool compact = false) {
		setTitle(title);
		setDescription(text);
		const auto prepare = [width, compact](juce::TextLayout& layout,
											  const juce::String& value,
											  juce::FontOptions options,
											  juce::Colour colour) {
			juce::AttributedString attributed;
			attributed.append(value, juce::Font(options), colour);
			attributed.setJustification(juce::Justification::topLeft);
			attributed.setWordWrap(juce::AttributedString::byWord);
			attributed.setLineSpacing(compact ? 1.0f : 2.0f);
			layout.createLayout(attributed,
								static_cast<float>(std::max(1, width)));
			return static_cast<int>(std::ceil(layout.getHeight()));
		};
		body_y = prepare(heading, title,
						 juce::FontOptions(compact ? 18.0f : 20.0f,
										   juce::Font::bold),
						 text_colour())
				 + (compact ? 4 : 6);
		return body_y
			   + prepare(body, text, juce::FontOptions(compact ? 15.0f : 16.0f),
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
		: overlay(parent)
		, localization(loc)
		, callbacks(std::move(actions))
		, directory_content(loc, [this](GuidePosition position) {
			overlay.show_step(position);
		}, [this] { (void)overlay.handle_back(); }) {
		overlay.setInterceptsMouseClicks(true, true);
		overlay.setWantsKeyboardFocus(true);
		overlay.setFocusContainerType(
			FocusContainerType::keyboardFocusContainer);
		overlay.addChildComponent(directory_content);
		overlay.addChildComponent(locate);
		overlay.addAndMakeVisible(counter);
		overlay.addAndMakeVisible(close_button);
		overlay.addAndMakeVisible(previous);
		overlay.addAndMakeVisible(next);
		overlay.addAndMakeVisible(contents);
		overlay.addAndMakeVisible(viewport);
		viewport.setScrollBarsShown(true, false);
		viewport.setScrollBarThickness(4);
		viewport.setScrollOnDragMode(
			juce::Viewport::ScrollOnDragMode::nonHover);
		label(locate, text(Message::GuideLocate));
		locate.setDescription(text(Message::GuideLocateHint));
		locate.setTooltip(text(Message::GuideLocateHint));
		locate.onClick = [this] { show_control(); };
		label(counter, text(Message::GuideSteps));
		label(close_button, text(Message::GuideClose));
		label(previous, text(Message::GuideBack));
		label(contents, text(Message::GuideIndex));
		style_text_button(next);
		style_text_button(contents);
		next.setColour(juce::TextButton::buttonColourId, accent_colour());
		next.setColour(juce::TextButton::textColourOffId, background_colour());
		close_button.onClick = [this] { overlay.close(); };
		contents.onClick	 = [this] { index(true); };
		counter.onClick		 = [this] { index(true, true); };
		previous.onClick	 = [this] {
			if (directory)
				(void)overlay.handle_back();
			else
				move(-1);
		};
		next.onClick		 = [this] { move(1); };
	}
	~Presentation() { viewport.setViewedComponent(nullptr, false); }

	[[nodiscard]] juce::String text(Message message) const {
		return juce_text(localization.text(message));
	}

	void show_control() {
		if (!overlay.isVisible() || directory || geometry.example
			|| !callbacks.control)
			return;
		const auto target =
			guide_chapter(current.topic).steps[current.step].target;
		// Resolve again after asynchronous content updates. Never store a row
		// pointer or simulate a click, especially during a confirmation.
		auto* control = callbacks.control(target);
		if (!control) {
			update(true);
			return;
		}
		highlight.show_on(*control);
		overlay.dismiss(GuideExit::KeepHighlight);
	}

	void move(int direction) {
		if (directory)
			return;
		const auto count = guide_chapter(current.topic).steps.size();
		if (direction < 0 && current.step > 0)
			overlay.show_step({current.topic, current.step - 1});
		else if (direction > 0 && current.step + 1 < count)
			overlay.show_step({current.topic, current.step + 1});
		else if (direction > 0) {
			last_seen.reset();
			overlay.close();
		}
	}

	void index(bool resume, bool chapter = false) {
		directory  = true;
		outline	   = chapter;
		can_resume = resume;
		background = {};
		geometry   = {};
		if (chapter)
			directory_content.show_chapter(current);
		else
			directory_content.show_topics(context, last_seen);
		update(false);
		if (chapter)
			announce(text(guide_chapter(current.topic).title),
					 text(Message::GuideSteps));
		else
			announce(text(Message::GuideBrowse),
					 text(Message::GuideDescription));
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
		last_seen		  = current;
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
		directory_content.setVisible(directory);
		viewport.setVisible(!directory);
		previous.setVisible(!directory || can_resume);
		label(previous,
			  text(directory ? Message::GuideReturn : Message::GuideBack));
		contents.setVisible(!directory);
		next.setVisible(!directory);
		counter.setVisible(!directory);
		if (directory) {
			locate.setVisible(false);
			auto region =
				safe.withSizeKeepingCentre(std::min(safe.getWidth(), 464),
										   std::min(safe.getHeight(), 708));
			geometry = {.card = region};
			auto header = region.removeFromTop(52);
			close_button.setBounds(header.removeFromRight(52).reduced(3));
			previous.setEnabled(true);
			if (can_resume)
				previous.setBounds(header.removeFromLeft(52).reduced(3));
			else
				header.removeFromLeft(16);
			header_area = header;
			directory_content.setBounds(region.reduced(6, 5));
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
		const auto title	  = text(step.title);
		const auto body		  = text(step.body);
		const auto max_height = placement.room.getHeight();
		int margin			  = body_inset;
		int copy_width		  = std::max(1, width - 2 * margin - 4);
		auto height			  = copy.measure(title, body, copy_width);
		const bool compact =
			height + header_height + footer_height > max_height;
		const auto actions_height =
			compact ? compact_footer_height : footer_height;
		if (compact) {
			margin	   = 12;
			copy_width = std::max(1, width - 2 * margin - 4);
			height	   = copy.measure(title, body, copy_width, true);
		}
		const auto wanted_height = height + header_height + actions_height;
		auto area				 = position_card(
			   placement, std::min(wanted_height, placement.room.getHeight()));
		if (full_target.isEmpty())
			area = area.withCentre(safe.getCentre());
		geometry.card	   = area;
		geometry.highlight = visible_focus(focus, area, edge);
		auto header		   = area.removeFromTop(header_height);
		close_button.setBounds(header.removeFromRight(48).reduced(2));
		counter.setBounds(header.removeFromRight(88).reduced(0, 2));
		counter.display(current);
		auto footer = area.removeFromBottom(actions_height);
		progress	= footer.removeFromTop(compact ? 11 : 17)
					   .reduced(margin, compact ? 4 : 7);
		footer = footer.reduced(12, compact ? 1 : 3);
		previous.setBounds(footer.removeFromLeft(46).withHeight(46));
		previous.setEnabled(current.step > 0);
		footer.removeFromLeft(6);
		next.setBounds(footer.removeFromRight(footer.getWidth() * 45 / 100)
						   .withHeight(46));
		footer.removeFromRight(6);
		contents.setBounds(footer.withHeight(46));
		contents.setButtonText(text(contents.getWidth() < 102
										? Message::GuideCompactIndex
										: Message::GuideIndex));
		label(next, text(current.step + 1 == group.steps.size()
							 ? Message::GuideDone
							 : Message::GuideNext));
		header_area = header.withTrimmedLeft(margin).withTrimmedRight(4);
		locate.setVisible(!geometry.example && callbacks.control
						  && header.getWidth() >= 78);
		if (locate.isVisible()) {
			auto space = header.withTrimmedLeft(6).withTrimmedRight(3);
			locate.setBounds(
				space.removeFromLeft(std::min(space.getWidth(), 128))
					.reduced(0, 2));
		}
		viewport.setBounds(area.reduced(margin, 0));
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
			// A narrow landscape column can clip the caption or the selected
			// option in a group. Lay out only these read-only examples at a
			// usable width, then map their highlight back to shell coordinates.
			const float factor =
				side_panel_width(safe) > 0
					? std::clamp(272.0f
									 / static_cast<float>(
										 std::max(1, scene.getWidth())),
								 1.0f, 1.32f)
					: 1.0f;
			const float scale =
				juce::Component::getApproximateScaleFactorForComponent(
					&overlay);
			auto frame = make_guide_example(
				step, localization,
				(overlay.getLocalBounds().toFloat() * factor).toNearestInt(),
				(scene.toFloat() * factor).toNearestInt(), scale / factor);
			full_target = (frame.highlight.toFloat() / factor)
							  .toNearestInt()
							  .getIntersection(scene);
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
			g.drawFittedText(text(outline ? guide_chapter(current.topic).title
										  : Message::GuideBrowse),
							 header_area, juce::Justification::centredLeft, 2);
			return;
		}
		if (!hole.isEmpty())
			draw_pointer(g, card, geometry.highlight, edge);
		const auto count =
			static_cast<int>(guide_chapter(current.topic).steps.size());
		const auto step = static_cast<int>(current.step) + 1;
		if (!locate.isVisible()) {
			auto header = header_area;
			g.setFont(juce::FontOptions(14.5f, juce::Font::bold));
			const auto tint =
				geometry.example ? warning_colour() : accent_colour();
			draw_icon(g,
					  geometry.example ? guide_chapter(current.topic).icon
									   : Icon::Help,
					  header.removeFromLeft(20).toFloat().withSizeKeepingCentre(
						  17, 17),
					  tint);
			header.removeFromLeft(6);
			g.setColour(tint);
			g.drawFittedText(text(geometry.example ? Message::GuideSample
												   : Message::GuideHere),
							 header, juce::Justification::centredLeft, 2);
		}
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
	std::optional<GuidePosition> context;
	GuidePosition current;
	bool directory{};
	bool can_resume{};
	bool outline{};
	std::optional<GuidePosition> last_seen;
	GuideLayout geometry;
	Rect safe;
	Rect full_target;
	Rect header_area;
	Rect progress;
	Edge edge{};
	juce::Image background;
	GuideCopy copy;
	GuideHighlight highlight;
	TouchSafeButton<LocateButton> locate;
	GuideDirectory directory_content;
	TouchSafeButton<StepControl> counter;
	juce::Viewport viewport;
	TouchSafeButton<GuideIconButton> close_button{Icon::Close};
	TouchSafeButton<GuideIconButton> previous{Icon::Back};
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
	if (changed) {
		presentation->highlight.clear();
		if (isVisible())
			presentation->update(true);
	}
}

void GuideOverlay::open(GuidePage page, bool directory) {
	presentation->highlight.clear();
	presentation->live_page = page;
	presentation->context.reset();
	if (page != GuidePage::Other)
		presentation->context = guide_entry(page, [this](GuideTarget target) {
			const auto& control = presentation->callbacks.control;
			return control && control(target) != nullptr;
		});
	setVisible(true);
	toFront(false);
	if (directory)
		presentation->index(false);
	else
		show_step(presentation->context.value_or(GuidePosition{}));
}

void GuideOverlay::show_step(GuidePosition position) {
	presentation->select(position);
}

void GuideOverlay::refresh_target() {
	presentation->highlight.clear();
	if (isVisible() && !presentation->directory
		&& !presentation->geometry.example)
		presentation->update(true);
}

void GuideOverlay::close() {
	dismiss(GuideExit::RestorePosition);
}

void GuideOverlay::dismiss(GuideExit exit) {
	if (!isVisible())
		return;
	setVisible(false);
	presentation->background = {};
	if (presentation->callbacks.dismissed)
		presentation->callbacks.dismissed(exit);
}

bool GuideOverlay::handle_back() {
	if (!isVisible())
		return false;
	if (presentation->directory
		&& presentation->directory_content.clear_search())
		return true;
	if (presentation->directory && presentation->can_resume)
		show_step(presentation->current);
	else
		close();
	return true;
}

bool GuideOverlay::keyPressed(const juce::KeyPress& key) {
	if (key == juce::KeyPress::escapeKey)
		return handle_back();
	if (presentation->directory)
		return false;
	if (key == juce::KeyPress::upKey || key == juce::KeyPress::downKey
		|| key == juce::KeyPress::pageUpKey
		|| key == juce::KeyPress::pageDownKey) {
		auto& viewport = presentation->viewport;
		const auto increment =
			key == juce::KeyPress::upKey || key == juce::KeyPress::downKey
				? 32
				: std::max(32, viewport.getViewHeight() - 18);
		const bool up =
			key == juce::KeyPress::upKey || key == juce::KeyPress::pageUpKey;
		viewport.setViewPosition(
			0, viewport.getViewPositionY() + (up ? -increment : increment));
		return true;
	}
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
