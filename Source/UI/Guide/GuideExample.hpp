#pragma once

#include "UI/Guide/GuideBook.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

namespace shuba::localization {
class Localization;
}

namespace shuba::ui {
class ChromeComponent;

// Returns coordinates in the shell's local space. Only the viewport scroll
// position may change. The caller restores it when the guide closes.
[[nodiscard]] juce::Rectangle<int> reveal_guide_target(ChromeComponent& chrome,
													   juce::Viewport& viewport,
													   GuideTarget target);

struct GuideFrame final {
	juce::Image image;
	juce::Rectangle<int> highlight;
};

// Examples are rendered from a disposable, unattached component tree. No
// application callbacks, user records, file handles or platform services enter
// it.
[[nodiscard]] GuideFrame make_guide_example(
	const GuideStep& step, localization::Localization& localization,
	juce::Rectangle<int> bounds, juce::Rectangle<int> safe, float scale = 1.0f);
}	 // namespace shuba::ui
