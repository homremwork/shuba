#include "UI/View/Primitives/OperationProgress.hpp"

#include "UI/View/Primitives/Palette.hpp"

#include <algorithm>
#include <utility>

namespace shuba::ui {
ShellOperationProgressComponent::ShellOperationProgressComponent(
	std::function<void()> cancel_handler) {
	setOpaque(true);
	heading_label.setJustificationType(juce::Justification::centredLeft);
	heading_label.setColour(juce::Label::textColourId, text_colour());
	heading_label.setFont(juce::FontOptions(16.5f, juce::Font::bold));
	addAndMakeVisible(heading_label);

	summary_label.setJustificationType(juce::Justification::centredLeft);
	summary_label.setColour(juce::Label::textColourId, text_colour());
	summary_label.setMinimumHorizontalScale(0.70f);
	summary_label.setFont(juce::FontOptions(14.0f, juce::Font::plain));
	addAndMakeVisible(summary_label);

	style_text_button(cancel_button);
	cancel_button.onClick = std::move(cancel_handler);
	addAndMakeVisible(cancel_button);
	setVisible(false);
}

void ShellOperationProgressComponent::update_model(
	ShellOperationProgressModel model_value) {
	model = std::move(model_value);
	heading_label.setText(model.heading, juce::dontSendNotification);
	summary_label.setText(model.summary, juce::dontSendNotification);
	cancel_button.setButtonText(model.cancel_label);
	cancel_button.setTitle(model.cancel_label);
	cancel_button.setVisible(model.cancellation_available);
	cancel_button.setEnabled(model.cancellation_available);
	setVisible(model.active);
	resized();
	repaint();
}

void ShellOperationProgressComponent::resized() {
	auto bounds = getLocalBounds().reduced(12, 6);
	if (model.cancellation_available) {
		const auto width = std::clamp(bounds.getWidth() / 3, 78, 118);
		const auto area	 = bounds.removeFromRight(width);
		cancel_button.setBounds(
			area.withSizeKeepingCentre(width, std::min(48, area.getHeight())));
		bounds.removeFromRight(8);
	} else
		cancel_button.setBounds({});
	heading_label.setBounds(bounds.removeFromTop(30));
	summary_label.setBounds(bounds);
}

void ShellOperationProgressComponent::paint(juce::Graphics& graphics) {
	graphics.fillAll(background_colour());
	draw_card_background(graphics, getLocalBounds(),
						 accent_colour().withAlpha(0.34f), false);
}

}	 // namespace shuba::ui
