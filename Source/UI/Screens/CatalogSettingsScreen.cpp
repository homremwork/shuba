#include "Localization/Facade.hpp"
#include "UI/AppShell/ContentComponent.hpp"
#include "UI/AppShell/ScreenRenderer.hpp"
#include "UI/View/Primitives/Palette.hpp"

#include <array>
#include <optional>
#include <utility>
#include <vector>

namespace shuba::ui {
namespace {
using Issue	  = CatalogSettingsIssue;
using Message = localization::MessageId;

[[nodiscard]] std::optional<Message> save_problem(Issue issue) {
	switch (issue) {
		case Issue::Busy:
			return Message::ShellOperationBusy;
		case Issue::Changed:
			return Message::SettingsConflict;
		case Issue::Unavailable:
			return Message::SettingsUnavailable;
		case Issue::WriteFailed:
			return Message::SettingsFailed;
		case Issue::Currency:
		case Issue::Quality:
		case Issue::None:
			return std::nullopt;
	}
	return std::nullopt;
}
}	 // namespace

void ScreenRenderer::build_settings_content() {
	const auto text = [this](Message id) {
		return juce_text(localization.text(id));
	};
	const bool enabled = !shell_operation_state.active();
	if (const auto problem = save_problem(route.settings_issue))
		content->add_label(text(*problem), 52, warning_panel_colour(), true);
	const auto field = [&](juce::TextEditor& editor, Message label, Issue issue,
						   Message error, GuideTarget target) {
		content->add_field({.editor		   = editor,
							.label		   = text(label),
							.enabled	   = enabled,
							.error		   = route.settings_issue == issue
												 ? text(error)
												 : juce::String{},
							.dismiss_error = [this, issue] {
			if (route.settings_issue == issue)
				route.settings_issue = Issue::None;
		}});
		content->mark_last_row(target);
	};
	field(editors.settings_currency, Message::SettingsCurrency, Issue::Currency,
		  Message::SettingsCurrencyError, GuideTarget::SuggestedCurrency);
	content->add_label(text(Message::SettingsCurrencyHelp), 48, panel_colour());

	auto& quality = editors.settings_quality;
	quality.setKeyboardType(juce::TextInputTarget::numericKeyboard);
	field(quality, Message::SettingsQuality, Issue::Quality,
		  Message::SettingsQualityError, GuideTarget::ExportQuality);
	static constexpr std::array presets{70, 85, 90, 100};
	std::vector<ChipGridComponent::Action> actions;
	actions.reserve(presets.size());
	for (const int value : presets) {
		actions.push_back({.label	= juce::String(value) + "%",
						   .enabled = enabled,
						   .handler = [this, value] {
			editors.settings_quality.setText(juce::String(value));
		}});
	}
	auto& grid = content->add_chip_grid(
		{}, std::move(actions), 4,
		ChipGridComponent::preferred_height(4, 4, false));
	quality.onTextChange =
		[&quality,
		 row = juce::Component::SafePointer<ChipGridComponent>{&grid}] {
		if (!row)
			return;
		const auto input = quality.getText().trim();
		std::optional<std::size_t> selected;
		for (std::size_t i = 0; i < presets.size(); ++i)
			if (input == juce::String(presets[i]))
				selected = i;
		row->set_selected_index(selected);
	};
	quality.onTextChange();
	content->add_label(text(Message::SettingsQualityHelp), 48, panel_colour());

	auto& reset =
		content->add_button(text(Message::SettingsReset), 74, Icon::Retry,
							text(Message::SettingsResetHint));
	mark_guide_target(reset, GuideTarget::ResetSettings);
	reset.setEnabled(enabled);
	reset.onClick = [this] {
		editors.load_settings({});
		route.settings_issue = Issue::None;
		refresh_all();
	};
}
}	 // namespace shuba::ui
