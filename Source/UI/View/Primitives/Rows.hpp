#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "UI/View/Primitives/Icons.hpp"
#include "UI/View/Primitives/TouchGuards.hpp"

#include <functional>

namespace shuba::ui {
class EmptyStateComponent final : public juce::Component {
public:
	EmptyStateComponent(Icon icon_value, juce::String title_value,
						juce::String hint_value);
	void paint(juce::Graphics& graphics) override;

private:
	Icon icon;
	juce::String title;
	juce::String hint;
};

class TextRowComponent final : public juce::Component {
public:
	TextRowComponent(juce::String text_value, juce::Colour background_value,
					 bool strong_value);

	void set_content(juce::String text_value, juce::Colour background_value,
					 bool strong_value);
	void paint(juce::Graphics& graphics) override;

private:
	juce::String text;
	juce::Colour background;
	bool strong{};
};

class RowButtonComponent final : public juce::Button {
public:
	RowButtonComponent(const juce::String& text_value,
					   juce::Colour background_value,
					   Icon icon_value = Icon::None, bool link_value = false);

	void paintButton(juce::Graphics& graphics, bool highlighted,
					 bool down) override;

private:
	void mouseDown(const juce::MouseEvent& event) override;
	void mouseDrag(const juce::MouseEvent& event) override;
	void mouseUp(const juce::MouseEvent& event) override;

	juce::Colour background;
	Icon icon;
	bool link;
	TouchScrollActivationGuard touch_activation_guard;
};

struct SectionHeading final {
	juce::String title;
	juce::String count;
	juce::String action;
	Icon icon{Icon::None};
	std::function<void()> handler;
};

class SectionHeadingComponent final : public juce::Component {
public:
	explicit SectionHeadingComponent(SectionHeading heading);
	void resized() override;
	void paint(juce::Graphics& graphics) override;

private:
	juce::String title;
	juce::String count;
	RowButtonComponent action;
	int action_width{};
};

class TouchSafeToggleButton final : public juce::ToggleButton {
public:
	explicit TouchSafeToggleButton(const juce::String& text_value);

private:
	void mouseDown(const juce::MouseEvent& event) override;
	void mouseDrag(const juce::MouseEvent& event) override;
	void mouseUp(const juce::MouseEvent& event) override;

	TouchScrollActivationGuard touch_activation_guard;
};
}	 // namespace shuba::ui
