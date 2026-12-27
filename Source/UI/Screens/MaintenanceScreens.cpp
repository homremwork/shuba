#include "Localization/Facade.hpp"
#include "UI/AppShell/ScreenRenderer.hpp"
#include "UI/AppShell/ContentComponent.hpp"
#include "UI/View/ScreenText.hpp"

#include "UI/Session/BackupRecoverySession.hpp"
#include "UI/Session/CatalogStartupSession.hpp"

#include <algorithm>
#include <span>
#include <string>
#include <string_view>

namespace shuba::ui {
namespace {
[[nodiscard]] bool contains_action(std::span<const RecoveryAction> actions,
								   RecoveryAction expected) {
	return std::ranges::find(actions, expected) != actions.end();
}
}	 // namespace

void ScreenRenderer::build_add_content() {
	const bool mutation_allowed = !shell_operation_state.active();
	content->add_label(
		juce_text(localization.text(localization::MessageId::AddDescription)),
		70, panel_colour(), true);
	juce::Button& item = content->add_button(
		localization.text(localization::MessageId::TitleAddItem), 52);
	mark_guide_target(item, GuideTarget::NewItem);
	item.onClick = [this] { open_new_item_form(std::nullopt); };
	item.setEnabled(mutation_allowed);
	juce::Button& storage = content->add_button(
		localization.text(localization::MessageId::TitleAddStorage), 52);
	mark_guide_target(storage, GuideTarget::NewStorage);
	storage.onClick = [this] { open_new_storage_form(std::nullopt); };
	storage.setEnabled(mutation_allowed);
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
	const bool mutation_allowed = !shell_operation_state.active();
	content->add_label(
		juce_text(localization.text(localization::MessageId::MoreDescription)),
		82, panel_colour(), true);
	auto& guides = content->add_button(
		juce_text(localization.text(localization::MessageId::GuideIndex)), 52,
		Icon::Help);
	guides.setEnabled(mutation_allowed);
	guides.onClick			  = show_guides_handler;
	juce::Button& maintenance = content->add_button(
		localization.text(localization::MessageId::MoreOpenRecovery), 52);
	mark_guide_target(maintenance, GuideTarget::Recovery);
	maintenance.onClick = [this] {
		select_root(RootDestination::BackupRecovery);
	};
	maintenance.setEnabled(mutation_allowed);
	if (session.degraded()) {
		content->add_label(juce_text(localization.text(
							   localization::MessageId::MoreDegradedGuidance)),
						   78, warning_panel_colour(), true);
	}
	content->add_label(
		juce_text(localization.text(localization::MessageId::MoreScopeNote)),
		82);
}
}	 // namespace shuba::ui
