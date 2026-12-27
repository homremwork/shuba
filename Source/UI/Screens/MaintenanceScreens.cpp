#include "Localization/Facade.hpp"
#include "UI/AppShell/ScreenRenderer.hpp"
#include "UI/AppShell/ContentComponent.hpp"
#include "UI/View/ScreenText.hpp"

#include "UI/Session/BackupRecoverySession.hpp"
#include "UI/Session/CatalogStartupSession.hpp"

#include <algorithm>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace shuba::ui {
namespace {
[[nodiscard]] bool contains_action(std::span<const RecoveryAction> actions,
								   RecoveryAction expected) {
	return std::ranges::find(actions, expected) != actions.end();
}
}	 // namespace

void ScreenRenderer::build_add_content() {
	using Message	= localization::MessageId;
	const auto text = [this](Message id) {
		return juce_text(localization.text(id));
	};
	const bool enabled =
		session.ready_for_browsing() && !shell_operation_state.active();
	const auto& repository = session.repository;
	auto& place			   = route.add_location;
	const auto available   = [&](const auto& id) {
		  const auto projection = repository.storage_projections.find(id.value());
		  return projection != repository.storage_projections.end()
				 && projection->second.visible_by_default
				 && !projection->second.has_parent_cycle;
	};
	if (place.selected && !available(*place.selected))
		place = {};

	const auto add = [&](Message title, Icon icon, Message hint,
						 GuideTarget target, std::function<void()> handler) {
		auto& control = content->add_button(text(title), 84, icon, text(hint));
		control.setEnabled(enabled);
		mark_guide_target(control, target);
		control.onClick = std::move(handler);
	};
	content->add_heading({.title = text(Message::AddDescription)});
	add(Message::TitleAddItem, Icon::Item, Message::AddItemHint,
		GuideTarget::NewItem,
		[this] { open_new_item_form(route.add_location.selected); });
	add(Message::AddWithPhotos, Icon::Camera, Message::AddWithPhotosHint,
		GuideTarget::StartWithPhotos,
		[this] { open_new_item_form(route.add_location.selected, true); });
	add(Message::TitleAddStorage, Icon::Storage, Message::AddStorageHint,
		GuideTarget::NewStorage,
		[this] { open_new_storage_form(route.add_location.selected); });
	if (std::ranges::none_of(repository.storages, [&](const auto& storage) {
		return available(storage.record.id);
	}))
		return;
	content->add_heading({.title = text(Message::AddDestination)});
	auto& selector = content->add_button(
		place.selected ? storage_path(repository, *place.selected, localization)
					   : text(Message::AddUnassigned),
		52, place.expanded ? Icon::Up : Icon::Location);
	selector.setEnabled(enabled);
	mark_guide_target(selector, GuideTarget::AddLocation);
	selector.onClick = [this, &place] {
		place.expanded = !place.expanded;
		place.choices  = {};
		refresh_content();
	};
	if (!place.expanded) {
		content->add_label(text(Message::AddLocationHint), 48, panel_colour());
		return;
	}
	const auto choose = [this,
						 &place](std::optional<core::StableIdentifier> id) {
		place.selected = std::move(id);
		place.expanded = false;
		place.choices  = {};
		refresh_content();
	};
	std::vector<ChipGridComponent::Action> choices;
	for (const auto& storage : repository.storages) {
		const auto& id = storage.record.id;
		if (!available(id))
			continue;
		choices.push_back({.label = storage_path(repository, id, localization),
						   .selected = place.selected == id,
						   .enabled	 = enabled,
						   .handler	 = [choose, id] { choose(id); }});
	}
	std::ranges::sort(choices, [](const auto& left, const auto& right) {
		return left.label.compareNatural(right.label) < 0;
	});
	if (place.selected) {
		auto& clear = content->add_button(text(Message::AddLocationClear), 48,
										  Icon::Close);
		clear.setEnabled(enabled);
		clear.onClick = [choose] { choose(std::nullopt); };
	}
	content->add_choices(place.choices, localization, {}, std::move(choices),
						 1);
}

void ScreenRenderer::build_backup_recovery_content() {
	const bool mutation_allowed			   = !shell_operation_state.active();
	const CatalogRecoveryUiSummary summary = make_recovery_ui_summary(session);
	content->add_label(juce_text(recovery_summary(summary, localization)), 86,
					   summary.fatal() || summary.degraded()
						   ? warning_panel_colour()
						   : panel_colour(),
					   true);
	content->add_label(
		juce_text(recovery_counts_summary(summary, localization)), 72,
		surface_colour(), true);
	content->add_label(
		juce_text(recovery_action_summary(summary.safe_actions, localization)),
		62, panel_colour());
	content->add_label(juce_text(localization.text(
						   localization::MessageId::RecoveryZipWarning)),
					   70, warning_panel_colour(), true);
	if (session.degraded()) {
		content->add_label(
			juce_text(localization.text(
				localization::MessageId::RecoveryDegradedBackupGuidance)),
			82, warning_panel_colour(), true);
	}
	if (session.fatal()) {
		content->add_label(juce_text(localization.text(
							   localization::MessageId::RecoveryFatalGuidance)),
						   82, warning_panel_colour(), true);
	}

	if (!feedback.backup_message.empty()) {
		content->add_label(juce_text(feedback.backup_message), 66,
						   accent_colour().withAlpha(0.34f), true);
	}
	if (has_diagnostics(feedback.backup_diagnostics)) {
		content->add_label(
			juce_text(core_diagnostic_summary(feedback.backup_diagnostics)), 86,
			warning_panel_colour(), true);
	}
	juce::Button& backup_button = content->add_button(
		localization.text(localization::MessageId::BackupExportButton), 46);
	backup_button.setEnabled(!session.fatal() && mutation_allowed);
	mark_guide_target(backup_button, GuideTarget::Export);
	backup_button.onClick	 = [this] { request_export_backup(); };
	juce::Button& diagnostic = content->add_button(
		localization.text(localization::MessageId::DiagnosticExportButton), 46);
	diagnostic.setEnabled(session.paths.has_value() && mutation_allowed);
	mark_guide_target(diagnostic, GuideTarget::Diagnostics);
	diagnostic.onClick	 = [this] { request_export_diagnostic_archive(); };
	juce::Button& import = content->add_button(
		localization.text(localization::MessageId::ImportBackupButton), 46);
	import.setEnabled(session.paths.has_value() && mutation_allowed);
	mark_guide_target(import, GuideTarget::Import);
	import.onClick = [this] { request_import_backup(); };
	if (contains_action(summary.safe_actions,
						RecoveryAction::RetryNormalLaunch)) {
		content->add_label(juce_text(localization.text(
							   localization::MessageId::RecoveryRetryGuidance)),
						   78, warning_panel_colour(), true);
		juce::Button& retry = content->add_button(
			localization.text(localization::MessageId::RetryNormalLaunchButton),
			46);
		mark_guide_target(retry, GuideTarget::Retry);
		retry.onClick = [this] { retry_normal_startup(); };
		retry.setEnabled(mutation_allowed);
	}

	if (backup.pending_import_staging) {
		content->add_label(
			juce_text(import_validation_summary(
				backup.pending_import_staging->validation, localization)),
			76, surface_colour(), true);
		content->mark_last_row(GuideTarget::Review);
		if (backup.pending_import_staging->validation
				.explicit_warning_required()) {
			content->add_label(
				backup.pending_import_degraded_acknowledged
					? localization.text(localization::MessageId::
											RecoveryDegradedImportAcknowledged)
					: localization.text(localization::MessageId::
											RecoveryDegradedImportConfirmation),
				78, warning_panel_colour(), true);
		}
		juce::Button& confirm = content->add_button(
			backup.pending_import_staging->validation
						.explicit_warning_required()
					&& !backup.pending_import_degraded_acknowledged
				? localization.text(
					  localization::MessageId::AcknowledgeDegradedImport)
				: localization.text(localization::MessageId::
										ConfirmValidatedBackupReplacement),
			48);
		mark_guide_target(confirm, GuideTarget::Replace);
		confirm.onClick = [this] { confirm_staged_backup_import(); };
		confirm.setEnabled(mutation_allowed);
		juce::Button& clear = content->add_button(
			localization.text(localization::MessageId::CancelStagedImport), 42);
		mark_guide_target(clear, GuideTarget::CancelImport);
		clear.onClick = [this] {
			backup.pending_import_staging.reset();
			backup.pending_import_degraded_acknowledged = false;
			feedback.backup_message						= localization.text(
				localization::MessageId::ValidatedStagedImportCleared);
			refresh_all();
		};
		clear.setEnabled(mutation_allowed);
	}

	if (!summary.technical_details.empty()) {
		content->add_label(
			juce_text(localization.technical_information_heading()), 38,
			panel_colour(), true);
		std::string details;
		const std::size_t max_entries =
			std::min<std::size_t>(summary.technical_details.size(), 6U);
		for (std::size_t index = 0; index < max_entries; ++index) {
			if (!details.empty())
				details += "\n";
			details += summary.technical_details[index];
		}
		content->add_label(juce_text(details), 124, panel_colour());
		content->mark_last_row(GuideTarget::Report);
	}
}

void ScreenRenderer::build_more_content() {
	using Message	= localization::MessageId;
	const auto text = [this](Message id) {
		return juce_text(localization.text(id));
	};
	const bool enabled = !shell_operation_state.active();
	content->add_heading({.title = text(Message::MoreDescription)});
	const auto count = [](std::size_t n) {
		return juce::String(static_cast<juce::int64>(n));
	};
	content->add_properties({{text(Message::CatalogHeadingItems),
							  count(session.repository.items.size())},
							 {text(Message::CatalogHeadingStorages),
							  count(session.repository.storages.size())},
							 {text(Message::DeckHeading),
							  count(session.repository.photos.size())}});
	const bool attention = session.degraded();
	auto& maintenance =
		content->add_button(text(Message::MoreOpenRecovery), 84,
							attention ? Icon::Warning : Icon::Backup,
							text(attention ? Message::MoreDegradedGuidance
										   : Message::MoreBackupHint));
	mark_guide_target(maintenance, GuideTarget::Recovery);
	maintenance.onClick = [this] {
		select_root(RootDestination::BackupRecovery);
	};
	maintenance.setEnabled(enabled);
	auto& guides =
		content->add_button(text(Message::GuideIndex), 84, Icon::Help,
							text(Message::MoreGuideHint));
	guides.setEnabled(enabled);
	guides.onClick = show_guides_handler;
	content->add_label(text(Message::MoreScopeNote), 54, panel_colour());
}
}	 // namespace shuba::ui
