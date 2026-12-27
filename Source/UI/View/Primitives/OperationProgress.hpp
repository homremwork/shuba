#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace shuba::ui {
struct ShellOperationProgressModel final {
	juce::String heading;
	juce::String summary;
	juce::String cancel_label;
	bool active{};
	bool cancellation_available{};
};

class ShellOperationProgressComponent final : public juce::Component {
public:
	explicit ShellOperationProgressComponent(
		std::function<void()> cancel_handler);

	void update_model(ShellOperationProgressModel model);
	void resized() override;
	void paint(juce::Graphics& graphics) override;

private:
	ShellOperationProgressModel model;
	juce::Label heading_label;
	juce::Label summary_label;
	juce::TextButton cancel_button;
};

}	 // namespace shuba::ui
