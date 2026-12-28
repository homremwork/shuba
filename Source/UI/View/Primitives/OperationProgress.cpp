#include "UI/View/Primitives/OperationProgress.hpp"

#include "UI/View/GuideTarget.hpp"
#include "UI/View/Primitives/Palette.hpp"

#include <algorithm>
#include <utility>

namespace shuba::ui {
ShellOperationProgressComponent::ShellOperationProgressComponent(
	std::function<void()> cancel_handler) {
	setOpaque(true);
	mark_guide_target(*this, GuideTarget::Progress);
	heading_label.setJustificationType(juce::Justification::centredLeft);
	heading_label.setColour(juce::Label::textColourId, text_colour());
	heading_label.setMinimumHorizontalScale(0.88f);
	heading_label.setFont(juce::FontOptions(16.5f, juce::Font::bold));
	addAndMakeVisible(heading_label);

	summary_label.setJustificationType(juce::Justification::centredLeft);
	summary_label.setColour(juce::Label::textColourId, muted_text_colour());
	summary_label.setMinimumHorizontalScale(0.90f);
	summary_label.setFont(juce::FontOptions(14.5f));
	addAndMakeVisible(summary_label);

	style_text_button(cancel_button);
	mark_guide_target(cancel_button, GuideTarget::CancelOperation);
	cancel_button.onClick = std::move(cancel_handler);
	addAndMakeVisible(cancel_button);
	setVisible(false);
}

void ShellOperationProgressComponent::update_model(
	ShellOperationProgressModel model_value) {
	if (model_value.fraction)
		model_value.fraction = std::clamp(*model_value.fraction, 0.0, 1.0);
	const bool layout_changed =
		model.cancellation_available != model_value.cancellation_available;
	const bool newly_active = !model.active && model_value.active;
	model = std::move(model_value);
	setTitle(model.heading);
	setDescription(model.summary);
	heading_label.setText(model.heading, juce::dontSendNotification);
	summary_label.setText(model.summary, juce::dontSendNotification);
	cancel_button.setButtonText(model.cancel_label);
	cancel_button.setTitle(model.cancel_description.isNotEmpty()
							   ? model.cancel_description
							   : model.cancel_label);
	cancel_button.setVisible(model.cancellation_available);
	cancel_button.setEnabled(model.cancellation_available);
	setVisible(model.active);
	if (layout_changed || newly_active)
		resized();
	update_pulse();
	repaint();
}

void ShellOperationProgressComponent::visibilityChanged() {
	update_pulse();
}

void ShellOperationProgressComponent::update_pulse() {
	if (model.active && !model.fraction && isShowing()) {
		if (!isTimerRunning()) {
			pulse = 0;
			startTimerHz(24);
		}
	} else {
		stopTimer();
	}
}

void ShellOperationProgressComponent::timerCallback() {
	if (!isShowing()) {
		stopTimer();
		return;
	}
	pulse = (pulse + 1) % 64;
	repaint(track);
}

void ShellOperationProgressComponent::resized() {
	auto bounds = getLocalBounds().reduced(12, 8);
	track		= bounds.removeFromBottom(5).reduced(4, 0);
	bounds.removeFromBottom(4);
	if (model.cancellation_available) {
		const auto width = std::clamp(bounds.getWidth() / 4, 78, 102);
		const auto area	 = bounds.removeFromRight(width);
		cancel_button.setBounds(
			area.withSizeKeepingCentre(width, std::min(48, area.getHeight())));
		bounds.removeFromRight(8);
	} else
		cancel_button.setBounds({});
	heading_label.setBounds(bounds.removeFromTop(24));
	summary_label.setBounds(bounds);
}

void ShellOperationProgressComponent::paint(juce::Graphics& graphics) {
	graphics.fillAll(background_colour());
	draw_card_background(graphics, getLocalBounds(), panel_colour(), false);
	if (track.isEmpty())
		return;
	const auto bar = track.toFloat();
	graphics.setColour(outline_colour());
	graphics.fillRoundedRectangle(bar, 2.5f);
	auto mark = bar;
	if (model.fraction) {
		mark.setWidth(bar.getWidth() * static_cast<float>(*model.fraction));
	} else {
		mark.setWidth(bar.getWidth() / 4);
		const auto distance =
			static_cast<float>(std::min(pulse, 64 - pulse)) / 32.0f;
		mark.translate((bar.getWidth() - mark.getWidth()) * distance, 0);
	}
	if (!mark.isEmpty()) {
		graphics.setColour(accent_colour());
		graphics.fillRoundedRectangle(mark,
									  std::min(mark.getWidth() / 2, 2.5f));
	}
}

}	 // namespace shuba::ui
