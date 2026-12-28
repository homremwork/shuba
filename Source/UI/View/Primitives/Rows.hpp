#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "UI/View/Primitives/Details.hpp"
#include "UI/View/Primitives/Icons.hpp"
#include "UI/View/Primitives/TouchGuards.hpp"

#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace shuba::ui {
struct ActiveFilter final {
	Icon icon{};
	juce::String label;
	juce::String remove_description;
	std::function<void()> remove;
};

class ActiveFiltersComponent final : public juce::Component {
public:
	ActiveFiltersComponent(std::vector<ActiveFilter> filters,
						   const juce::String& summary);
	[[nodiscard]] int preferred_height(int width);
	void resized() override;

private:
	struct Chip final {
		std::unique_ptr<juce::TextButton> button;
		int width{};
	};
	int layout(int width, bool place);
	std::vector<Chip> chips;
};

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

	[[nodiscard]] int preferred_height(int width);
	std::function<void()> height_changed;

private:
	WrappedText text;
	juce::Colour background;
};

class RowButtonComponent final : public juce::Button {
public:
	RowButtonComponent(const juce::String& text_value,
					   juce::Colour background_value,
					   Icon icon_value = Icon::None, bool link_value = false,
					   const juce::String& hint = {});

	[[nodiscard]] int preferred_height(int width);
	void paintButton(juce::Graphics& graphics, bool highlighted,
					 bool down) override;

private:
	void mouseDown(const juce::MouseEvent& event) override;
	void mouseDrag(const juce::MouseEvent& event) override;
	void mouseUp(const juce::MouseEvent& event) override;

	juce::Colour background;
	Icon icon;
	bool link;
	WrappedText label;
	std::optional<WrappedText> supporting;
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

}	 // namespace shuba::ui
