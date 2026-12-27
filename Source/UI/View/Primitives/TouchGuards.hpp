#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace shuba::ui {
class TouchScrollActivationGuard final {
public:
	void begin(const juce::MouseEvent& event) noexcept;
	void update(const juce::MouseEvent& event) noexcept;
	[[nodiscard]] bool consume_suppressed_release(
		const juce::MouseEvent& event) noexcept;

private:
	static constexpr int scroll_suppression_distance_pixels = 8;

	bool tracking_touch_like{};
	bool suppress_release{};
};
// Scrollable pages must ignore the release that ends a swipe, even when
// the pointer finishes inside the original control.
template<typename Button>
class TouchSafeButton final : public Button {
public:
	using Button::Button;

private:
	void mouseDown(const juce::MouseEvent& event) override {
		guard.begin(event);
		Button::mouseDown(event);
	}
	void mouseDrag(const juce::MouseEvent& event) override {
		guard.update(event);
		Button::mouseDrag(event);
	}
	void mouseUp(const juce::MouseEvent& event) override {
		if (guard.consume_suppressed_release(event)) {
			this->setState(juce::Button::buttonNormal);
			return;
		}
		Button::mouseUp(event);
	}
	TouchScrollActivationGuard guard;
};
using TouchSafeToggleButton = TouchSafeButton<juce::ToggleButton>;
using TouchSafeTextButton	= TouchSafeButton<juce::TextButton>;
}	 // namespace shuba::ui
