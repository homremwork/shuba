#pragma once

#include "UI/Guide/GuideBook.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>

namespace shuba::localization {
class Localization;
}

namespace shuba::ui {
struct GuideLayout final {
	juce::Rectangle<int> card;
	juce::Rectangle<int> highlight;
	bool example{};
};

enum class GuideExit { RestorePosition, KeepHighlight };

// A single input-blocking layer. Changes to the app's route, form values and
// operation state are intentionally absent from this interface.
class GuideOverlay final : public juce::Component {
public:
	struct Callbacks final {
		std::function<juce::Rectangle<int>(GuideTarget)> locate;
		std::function<void(GuideExit)> dismissed;
		// Find the current component without scrolling behind the directory.
		std::function<juce::Component*(GuideTarget)> control;
	};

	GuideOverlay(localization::Localization& localization, Callbacks callbacks);
	~GuideOverlay() override;
	void layout(juce::Rectangle<int> bounds, juce::Rectangle<int> safe);
	void open(GuidePage page, bool directory = false);
	void show_step(GuidePosition position);
	void refresh_target();
	void close();
	[[nodiscard]] bool handle_back();
	[[nodiscard]] GuidePosition position() const;
	[[nodiscard]] GuideLayout current_layout() const;
	[[nodiscard]] bool showing_index() const;
	bool keyPressed(const juce::KeyPress& key) override;
	void paint(juce::Graphics& graphics) override;

private:
	void dismiss(GuideExit exit);
	class Presentation;
	std::unique_ptr<Presentation> presentation;
};
}	 // namespace shuba::ui
