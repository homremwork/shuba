#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace shuba::ui {
// Installed on the app shell only. Platform dialogs keep their native style.
class Theme final : public juce::LookAndFeel_V4 {
public:
	Theme();

	void drawButtonBackground(juce::Graphics&, juce::Button&,
							  const juce::Colour&, bool highlighted,
							  bool down) override;
	void drawButtonText(juce::Graphics&, juce::TextButton&, bool highlighted,
						bool down) override;
	void drawToggleButton(juce::Graphics&, juce::ToggleButton&,
						  bool highlighted, bool down) override;
	void fillTextEditorBackground(juce::Graphics&, int, int,
								  juce::TextEditor&) override;
	void drawTextEditorOutline(juce::Graphics&, int, int,
							   juce::TextEditor&) override;
	int getDefaultScrollbarWidth() override;
	void drawScrollbar(juce::Graphics&, juce::ScrollBar&, int x, int y,
					   int width, int height, bool vertical, int thumb_start,
					   int thumb_size, bool highlighted, bool down) override;
};
}	 // namespace shuba::ui
