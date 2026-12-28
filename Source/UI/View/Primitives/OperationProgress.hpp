#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <optional>

namespace shuba::ui {
struct ShellOperationProgressModel final {
	juce::String heading;
	juce::String summary;
	juce::String cancel_label;
	juce::String cancel_description;
	bool active{};
	bool cancellation_available{};
	std::optional<double> fraction;
};

class ShellOperationProgressComponent final
	: public juce::Component
	, private juce::Timer {
public:
	static constexpr int preferred_height = 82;
	explicit ShellOperationProgressComponent(
		std::function<void()> cancel_handler);

	void update_model(ShellOperationProgressModel model);
	void resized() override;
	void paint(juce::Graphics& graphics) override;
	void visibilityChanged() override;

private:
	void timerCallback() override;
	void update_pulse();

	ShellOperationProgressModel model;
	juce::Rectangle<int> track;
	int pulse{};
	juce::Label heading_label;
	juce::Label summary_label;
	juce::TextButton cancel_button;
};

}	 // namespace shuba::ui
