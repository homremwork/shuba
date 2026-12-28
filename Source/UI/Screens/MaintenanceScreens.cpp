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

using BackupText = localization::MessageId;

juce::String count_text(std::uint64_t n) {
	return juce::String(static_cast<juce::int64>(n));
}

juce::String local_copy_title(const LocalCatalogHistory& history,
							  std::size_t index,
							  const localization::Localization& localization) {
	const auto& copy  = history.copies[index];
	const auto number = history.copies.size() > 1 ? count_text(index + 1) + ". "
												  : juce::String{};
	if (!copy.saved_at)
		return number
			   + juce_text(
				   localization.text(BackupText::BackupLocalInterrupted));
	const juce::Time saved{copy.saved_at->count()};
	return number + saved.formatted("%Y-%m-%d  %H:%M:%S");
}

CatalogCounts catalog_counts(
	const CatalogSessionState& current,
	const localization::Localization& localization,
	const catalog::StagedCatalogValidationResult* pending = nullptr) {
	const auto text = [&](BackupText m) {
		return juce_text(localization.text(m));
	};
	const auto& records = current.repository;
	CatalogCounts result{.labels  = {text(BackupText::CatalogHeadingItems),
									 text(BackupText::CatalogHeadingStorages),
									 text(BackupText::DeckHeading)},
						 .current = {count_text(records.items.size()),
									 count_text(records.storages.size()),
									 count_text(records.photos.size())},
						 .current_title = text(BackupText::BackupCurrent)};
	if (current.fatal())
		result.current.fill(juce::String::charToString(0x2014));
	if (pending) {
		result.incoming		  = {count_text(pending->items_accepted),
								 count_text(pending->storages_accepted),
								 count_text(pending->photos_accepted)};
		result.incoming_title = text(BackupText::BackupIncoming);
	}
	return result;
}

std::vector<Property> backup_issues(
	const CatalogSessionState& current,
	const localization::Localization& localization,
	const catalog::StagedCatalogValidationResult* pending) {
	std::vector<Property> issues;
	if (pending) {
		const auto missing_list = [&](BackupText title, bool missing) {
			if (missing)
				issues.push_back({juce_text(localization.text(title)),
								  juce_text(localization.text(
									  BackupText::BackupEmptyList))});
		};
		missing_list(BackupText::CatalogHeadingItems,
					 pending->defaults.items_missing);
		missing_list(BackupText::CatalogHeadingStorages,
					 pending->defaults.storages_missing);
		missing_list(BackupText::DeckHeading, pending->defaults.photos_missing);
	}
	const auto add = [&](BackupText key, std::uint64_t count) {
		if (count)
			issues.push_back(
				{juce_text(localization.text(key)), count_text(count)});
	};
	const auto& load = current.load_result;
	add(BackupText::RecoveryItemsSkipped,
		pending ? pending->items_skipped : load.items.summary.rejected_lines);
	add(BackupText::RecoveryStoragesSkipped,
		pending ? pending->storages_skipped
				: load.storages.summary.rejected_lines);
	add(BackupText::RecoveryPhotosSkipped,
		pending ? pending->photos_skipped : load.photos.summary.rejected_lines);
	const auto& summary = pending ? pending->derived_recovery_summary
								  : current.repository.recovery_summary;
	const auto count	= [&](std::string_view code) {
		   const auto matches = [code](const auto& issue) {
			   return issue.code == code;
		   };
		   return static_cast<std::uint64_t>(
			   pending ? std::ranges::count_if(pending->diagnostics, matches)
					   : std::ranges::count_if(current.repository.diagnostics,
											   matches));
	};
	const auto missing_photos = count("missing_photo_media");
	const auto no_owner		  = count("missing_photo_owner");
	add(BackupText::RecoveryMediaMissing, missing_photos);
	add(BackupText::RecoveryNoOwner, no_owner);
	add(BackupText::RecoveryBroken,
		summary.broken_reference_count
			- std::min(summary.broken_reference_count,
					   missing_photos + no_owner));
	add(BackupText::RecoveryOrphan, summary.orphan_media_count);
	add(BackupText::RecoveryUnrecognized, count("unexpected_photo_media_file"));
	return issues;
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

void ScreenRenderer::add_backup_details() {
	using Message	= localization::MessageId;
	const auto text = [this](Message m) {
		return juce_text(localization.text(m));
	};
	const bool pending = backup.pending_import_staging.has_value();
	const bool list	   = backup.history && !pending;
	const auto total =
		feedback.backup_diagnostics.size()
		+ (list ? 0
		   : pending
			   ? backup.pending_import_staging->validation.diagnostics.size()
			   : session.repository.diagnostics.size()
					 + session.load_result.diagnostics.size()
					 + session.startup_diagnostics.size());
	if (!total)
		return;
	auto& report = backup.report;
	auto& toggle = content->add_button(
		text(report.technical ? Message::RecoveryDetailsHide
							  : Message::RecoveryReportDetails),
		48, report.technical ? Icon::Up : Icon::Down);
	if (!pending && !list)
		mark_guide_target(toggle, GuideTarget::IssueDetails);
	toggle.onClick = [this] {
		backup.report.technical = !backup.report.technical;
		backup.report.page		= 0;
		refresh_all();
	};
	if (!report.technical)
		return;

	constexpr std::size_t per_page = 4;
	const auto last_page		   = (total - 1) / per_page;
	report.page					   = std::min(report.page, last_page);
	if (report.page > 0)
		content->add_button(text(Message::Previous), 48, Icon::Back).onClick =
			[this] {
			--backup.report.page;
			refresh_all();
		};
	// Materialize just this page, even if a large import rejected many lines.
	auto skip		  = report.page * per_page;
	auto remaining	  = per_page;
	const auto append = [&](const auto& issues) {
		const auto first = std::min(skip, issues.size());
		skip -= first;
		const auto end = std::min(issues.size(), first + remaining);
		for (auto index = first; index < end; ++index) {
			content->add_label(
				juce_text(recovery_technical_line(issues[index])), 42,
				panel_colour());
			--remaining;
		}
	};
	append(feedback.backup_diagnostics);
	if (pending)
		append(backup.pending_import_staging->validation.diagnostics);
	else if (!list) {
		append(session.repository.diagnostics);
		append(session.load_result.diagnostics);
		append(session.startup_diagnostics);
	}
	if (report.page < last_page)
		content
			->add_button(text(Message::RecoveryReportAdditional) + "  "
							 + count_text(report.page + 1) + " / "
							 + count_text(last_page + 1),
						 48, Icon::Forward)
			.onClick = [this] {
			++backup.report.page;
			refresh_all();
		};
}

void ScreenRenderer::build_local_catalogs() {
	using Message	= localization::MessageId;
	const auto text = [this](Message m) {
		return juce_text(localization.text(m));
	};
	const auto enabled =
		!shell_operation_state.active() && session.paths.has_value();
	auto& history	= *backup.history;
	const auto size = history.copies.size();
	add_backup_details();
	if (!size) {
		content->add_empty_state(Icon::History, text(Message::BackupLocalEmpty),
								 text(Message::BackupLocalEmptyHint));
		auto& restore =
			content->add_button(text(Message::ImportBackupButton), 68,
								Icon::Import, text(Message::BackupImportHint));
		mark_guide_target(restore, GuideTarget::EmptyLocal);
		restore.setEnabled(enabled);
		restore.onClick = request_import_backup_handler;
	} else {
		content->add_label(text(Message::BackupLocalIntro), 54, panel_colour());
		constexpr std::size_t per_page = 5;
		const auto last				   = (size - 1) / per_page;
		history.page				   = std::min(history.page, last);
		const auto start			   = history.page * per_page;
		const auto end				   = std::min(size, start + per_page);
		content->add_heading({.title = text(Message::BackupLocalOnDevice),
							  .count = count_text(size)});
		const auto page_button = [&](Message m, Icon icon, std::size_t page) {
			auto& button = content->add_button(text(m), 48, icon);
			button.setEnabled(enabled);
			button.onClick = [this, page] {
				if (!backup.history || shell_operation_state.active())
					return;
				backup.history->page = page;
				backup.reveal_start	 = true;
				refresh_all();
			};
		};
		if (history.page)
			page_button(Message::Previous, Icon::Back, history.page - 1);
		for (auto index = start; index < end; ++index) {
			const bool parked = history.copies[index].kind
								== catalog::LocalCatalogKind::Interrupted;
			auto& entry = content->add_button(
				local_copy_title(history, index, localization), 76,
				parked ? Icon::Warning : Icon::History,
				text(parked ? Message::BackupLocalInterruptedHint
							: Message::BackupLocalSavedHint));
			if (index == start)
				mark_guide_target(entry, GuideTarget::LocalCopy);
			entry.setEnabled(enabled);
			entry.onClick = [this, index] {
				if (request_local_catalog_handler)
					request_local_catalog_handler(index);
			};
		}
		if (history.page < last)
			page_button(Message::Next, Icon::Forward, history.page + 1);
		content->add_label(text(Message::BackupLocalRetention), 54,
						   panel_colour());
	}
	auto& rescan =
		content->add_button(text(Message::BackupLocalRefresh), 54, Icon::Retry);
	rescan.setEnabled(enabled);
	rescan.onClick = [this] {
		if (request_local_catalog_handler)
			request_local_catalog_handler(std::nullopt);
	};
}

void ScreenRenderer::build_backup_review() {
	using Message	= localization::MessageId;
	const auto text = [this](Message m) {
		return juce_text(localization.text(m));
	};
	const auto& stage  = *backup.pending_import_staging;
	const auto& review = stage.validation;
	if (backup.history && backup.history->selection
		&& *backup.history->selection < backup.history->copies.size()) {
		content->add_label(
			local_copy_title(*backup.history, *backup.history->selection,
							 localization),
			40, panel_colour());
	} else if (!stage.source_name.empty()) {
		auto caption = juce_text(stage.source_name);
		if (stage.archive_byte_count)
			caption +=
				juce_text("  ·  ")
				+ localized_file_size(stage.archive_byte_count, localization);
		content->add_label(caption, 40, panel_colour());
	}
	const bool enabled	   = !shell_operation_state.active();
	const bool acknowledge = backup.awaiting_acknowledgement(session);
	auto counts			   = catalog_counts(session, localization, &review);
	if (backup.history)
		counts.incoming_title = text(Message::BackupLocalIncoming);
	content->add_catalog_counts(std::move(counts));
	content->mark_last_row(GuideTarget::Review);
	if (backup.empty_replacement_warning(session))
		content->add_label(text(Message::BackupEmptyReplacement), 54,
						   warning_panel_colour(), true);
	if (review.runtime_files_excluded)
		content->add_label(text(Message::BackupRuntimeFilesExcluded), 48,
						   warning_panel_colour(), true);
	if (review.defaults.settings != catalog::SettingsRecovery::None)
		content->add_label(
			text(review.defaults.settings == catalog::SettingsRecovery::Invalid
					 ? Message::BackupKeepInvalidSettings
					 : Message::BackupUseDefaultSettings),
			48, warning_panel_colour());
	if (review.load_status == persistence::CatalogLoadStatus::Degraded) {
		content->add_label(text(Message::RecoveryDegradedImportConfirmation),
						   48, warning_panel_colour(), true);
		content->add_properties(backup_issues(session, localization, &review));
	}
	add_backup_details();
	// A second tap in the warning's old position must never replace a
	// catalog. Leave an explanation in that slot and keep the safe way out
	// between it and the final decision.
	if (acknowledge) {
		auto& accept = content->add_button(
			text(Message::AcknowledgeDegradedImport), 56, Icon::Warning);
		mark_guide_target(accept, GuideTarget::AcknowledgeImport);
		accept.setEnabled(enabled && review.import_allowed());
		accept.onClick = [this] { confirm_staged_backup_import(); };
	} else if (backup.warning_required(session)) {
		content->add_label(text(Message::RecoveryDegradedImportAcknowledged),
						   60, selected_colour(), true);
	}
	content->add_label(text(session.fatal() ? Message::BackupReviewUnavailable
											: Message::BackupReviewReplace),
					   54, panel_colour());
	auto& keep =
		content->add_button(text(session.fatal() ? Message::BackupCancelRecovery
												 : Message::CancelStagedImport),
							54, Icon::Back);
	mark_guide_target(keep, GuideTarget::CancelImport);
	keep.setEnabled(enabled);
	keep.onClick = discard_staged_backup_import_handler;
	if (acknowledge)
		return;
	auto& replace = content->add_button(
		text(Message::ConfirmValidatedBackupReplacement), 56, Icon::Warning);
	mark_guide_target(replace, GuideTarget::Replace);
	replace.setEnabled(enabled && review.import_allowed());
	replace.onClick = [this] { confirm_staged_backup_import(); };
}

void ScreenRenderer::build_backup_recovery_content() {
	using Message	= localization::MessageId;
	const auto text = [this](Message m) {
		return juce_text(localization.text(m));
	};
	if (!feedback.backup_message.empty()) {
		content->add_label(juce_text(feedback.backup_message), 46,
						   feedback.backup_warning ? warning_panel_colour()
												   : selected_colour(),
						   true);
	}
	if (backup.pending_import_staging) {
		build_backup_review();
		return;
	}
	if (backup.history) {
		build_local_catalogs();
		return;
	}

	const auto summary = make_recovery_ui_summary(session, false);
	const bool safe	   = summary.startup_crash_safe_mode();
	const bool paths   = session.paths.has_value();
	const bool enabled =
		!shell_operation_state.active() && !backup.picker_generation;
	if (session.fatal()) {
		const auto message = !paths ? Message::RecoveryNoFolder
							 : session.interrupted_replacement_blocked()
								 ? Message::RecoveryAmbiguous
							 : safe ? Message::RecoverySafeMode
									: Message::RecoveryOpenFailed;
		content->add_label(text(message), 62, warning_panel_colour(), true);
	} else {
		content->add_catalog_counts(catalog_counts(session, localization));
		if (session.previous_catalog_restored())
			content->add_label(text(Message::RecoveryInterrupted), 56,
							   warning_panel_colour(), true);
	}
	if (contains_action(summary.safe_actions,
						RecoveryAction::RetryNormalLaunch)) {
		auto& retry = content->add_button(
			text(Message::RetryNormalLaunchButton), 70, Icon::Retry,
			text(Message::RecoveryRetryGuidance));
		mark_guide_target(retry, GuideTarget::Retry);
		retry.onClick = [this] { retry_normal_startup(); };
		retry.setEnabled(enabled && paths);
	}
	const bool issues = session.degraded()
						|| !feedback.backup_diagnostics.empty()
						|| !session.repository.diagnostics.empty()
						|| !session.load_result.diagnostics.empty()
						|| !session.startup_diagnostics.empty();
	if (!issues && backup.report.expanded && session.ready_for_browsing())
		content->add_label(text(Message::RecoveryIssuesResolved), 52,
						   selected_colour(), true);
	if (issues) {
		auto& report = content->add_button(
			text(backup.report.expanded ? Message::RecoveryReportHide
										: Message::RecoveryReportShow),
			48, backup.report.expanded ? Icon::Up : Icon::Warning,
			session.degraded() && !backup.report.expanded
				? text(Message::RecoveryDegradedBackupGuidance)
				: juce::String{});
		mark_guide_target(report, GuideTarget::Report);
		report.onClick = [this] {
			backup.report = {.expanded = !backup.report.expanded};
			refresh_all();
		};
		if (backup.report.expanded) {
			if (session.degraded())
				content->add_label(
					text(Message::RecoveryDegradedBackupGuidance), 46,
					warning_panel_colour());
			content->add_properties(
				backup_issues(session, localization, nullptr));
			add_recovery_records();
			add_backup_details();
		}
	}
	if (!paths)
		return;
	content->add_label(text(Message::RecoveryZipWarning), 42, panel_colour());
	if (contains_action(summary.safe_actions,
						RecoveryAction::ExportNormalBackup)) {
		auto& save =
			content->add_button(text(Message::BackupExportButton), 72,
								Icon::Export, text(Message::BackupExportHint));
		mark_guide_target(save, GuideTarget::Export);
		save.onClick = [this] { request_export_backup(); };
		save.setEnabled(enabled);
	}
	auto& restore =
		content->add_button(text(Message::ImportBackupButton), 72, Icon::Import,
							text(Message::BackupImportHint));
	mark_guide_target(restore, GuideTarget::Import);
	restore.onClick = [this] { request_import_backup(); };
	restore.setEnabled(enabled);
	auto& earlier =
		content->add_button(text(Message::BackupLocalFind), 72, Icon::History,
							text(Message::BackupLocalFindHint));
	mark_guide_target(earlier, GuideTarget::FindLocal);
	earlier.onClick = [this] {
		if (request_local_catalog_handler)
			request_local_catalog_handler(std::nullopt);
	};
	earlier.setEnabled(enabled);
	auto& diagnostic =
		content->add_button(text(Message::DiagnosticExportButton), 72,
							Icon::Backup, text(Message::DiagnosticExportHint));
	mark_guide_target(diagnostic, GuideTarget::Diagnostics);
	diagnostic.onClick = [this] { request_export_diagnostic_archive(); };
	diagnostic.setEnabled(enabled);
}

void ScreenRenderer::build_more_content() {
	using Message	= localization::MessageId;
	const auto text = [this](Message id) {
		return juce_text(localization.text(id));
	};
	const bool enabled = !shell_operation_state.active();
	content->add_heading({.title = text(Message::MoreDescription)});
	content->add_catalog_counts(catalog_counts(session, localization));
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
	auto& settings =
		content->add_button(text(Message::SettingsTitle), 84, Icon::Settings,
							juce_text(localization.settings_summary(
								session.settings.default_currency,
								session.settings.jpeg_export.quality)));
	mark_guide_target(settings, GuideTarget::Settings);
	settings.setEnabled(enabled && session.ready_for_browsing());
	settings.onClick = [this] { select_root(RootDestination::Settings); };
	content->add_label(text(Message::MoreScopeNote), 54, panel_colour());
}
}	 // namespace shuba::ui
