#include "Localization/Facade.hpp"
#include "UI/AppShell/ContentComponent.hpp"
#include "UI/AppShell/ScreenRenderer.hpp"
#include "UI/View/ScreenText.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace shuba::ui {
namespace {
using Message = localization::MessageId;
using Owner	  = domain::PhotoOwnerType;

// Only accepted records have navigation targets. Use their typed projections
// so an item and a storage can share an ID without opening the wrong record.
struct AffectedRecord final {
	domain::PhotoOwner owner;
	Message hint{};
	std::optional<core::StableIdentifier> photo;
};

struct RecordPage final {
	static constexpr std::size_t per_page = 5;
	std::size_t page{};
	std::size_t total{};
	std::vector<AffectedRecord> visible;

	void add(const core::StableIdentifier& owner, Owner type, Message hint,
			 const std::optional<core::StableIdentifier>& photo = {}) {
		if (total / per_page == page)
			visible.push_back({{.type = type, .id = owner}, hint, photo});
		++total;
	}

	[[nodiscard]] std::size_t last() const noexcept {
		return total == 0 ? 0 : (total - 1) / per_page;
	}
};

[[nodiscard]] RecordPage record_page(
	const catalog::CatalogRepositoryState& records, std::size_t page) {
	RecordPage result{.page = page};
	const auto albums = [&](const auto& groups) {
		for (const auto& [key, album] : groups) {
			for (const auto& id : album.broken_photo_ids)
				result.add(album.owner_id, album.owner_type,
						   Message::RecoveryMissingPhoto, id);
			if (album.has_multiple_main_photos
				&& album.representative_usable_photo_id)
				result.add(album.owner_id, album.owner_type,
						   Message::RecoverySeveralMain,
						   album.representative_usable_photo_id);
			if (album.has_duplicate_sort_orders)
				result.add(album.owner_id, album.owner_type,
						   Message::RecoverySamePosition);
		}
	};
	albums(records.item_photo_projections);
	albums(records.storage_photo_projections);
	for (const auto& [key, item] : records.item_projections)
		if (item.broken_storage_reference)
			result.add(item.id, Owner::Item, Message::DetailsMissingStorage);
	for (const auto& [key, storage] : records.storage_projections)
		if (storage.has_parent_cycle)
			result.add(storage.id, Owner::Storage, Message::DetailsParentCycle);
		else if (storage.parent_reference_state
				 == domain::ReferenceState::Broken)
			result.add(storage.id, Owner::Storage,
					   Message::DetailsMissingParent);
	return result;
}
}	 // namespace

void ScreenRenderer::add_recovery_records() {
	if (!session.ready_for_browsing() || backup.detail_open())
		return;
	const auto& records = session.repository;
	const auto text		= [this](Message key) {
		return juce_text(localization.text(key));
	};
	if (std::ranges::any_of(session.startup_diagnostics, [](const auto& issue) {
		return issue.code == "media_scan_unavailable";
	}))
		content->add_label(text(Message::RecoveryMediaOffline), 52,
						   warning_panel_colour());

	const auto& load = session.load_result;
	if (load.items.summary.rejected_lines
		|| load.storages.summary.rejected_lines
		|| load.photos.summary.rejected_lines
		|| !records.orphan_photo_media_files.empty()
		|| !records.unexpected_photo_media_files.empty()
		|| std::ranges::any_of(records.diagnostics, [](const auto& issue) {
		return issue.code == "missing_photo_owner";
	}))
		content->add_label(text(Message::RecoveryUnlinkedHelp), 52,
						   panel_colour());
	auto& page	= backup.report.records_page;
	auto issues = record_page(records, page);
	// A correction can remove the last link on this page.
	if (issues.page > issues.last()) {
		page   = issues.last();
		issues = record_page(records, page);
	}
	if (issues.visible.empty())
		return;
	const auto counter = [](std::size_t n) {
		return juce::String(static_cast<juce::int64>(n));
	};
	content->add_heading({.title = text(Message::RecoveryRecords),
						  .count = counter(issues.total)});
	const bool enabled =
		!shell_operation_state.active() && !backup.picker_generation;
	const auto change_page = [&](Message label, Icon icon, std::size_t next) {
		auto& button =
			content->add_button(text(label) + "  " + counter(page + 1) + " / "
									+ counter(issues.last() + 1),
								48, icon);
		button.setEnabled(enabled);
		button.onClick = [this, next] {
			backup.report.records_page = next;
			refresh_all();
		};
	};
	if (page)
		change_page(Message::RecoveryRecordsBack, Icon::Back, page - 1);
	bool first = true;
	for (const auto& issue : issues.visible) {
		const auto& owner = issue.owner;
		const bool item	  = owner.type == Owner::Item;
		const auto* entry =
			item ? catalog::find_item_envelope(records, owner.id) : nullptr;
		const auto* storage =
			item ? nullptr : catalog::find_storage_envelope(records, owner.id);
		if (!entry && !storage)
			continue;
		const auto name = juce_text(entry ? entry->record.display_name
										  : storage->record.display_name);
		auto hint		= text(issue.hint);
		if (issue.photo && issue.hint == Message::RecoveryMissingPhoto) {
			const auto* album = owner_photo_projection(records, owner);
			if (album && album->ordered_photo_ids.size() > 1) {
				const auto& ids = album->ordered_photo_ids;
				if (const auto index =
						find_photo_index_in_order(ids, *issue.photo))
					hint = juce_text(localization.photo_position(
							   false, *index + 1, ids.size()))
						   + juce_text(" · ") + hint;
			}
		}
		auto& button = content->add_button(
			name, 76, item ? Icon::Item : Icon::Storage, hint);
		if (first)
			mark_guide_target(button, GuideTarget::AffectedRecord);
		first = false;
		button.setEnabled(enabled);
		button.onClick = [this, owner, photo = issue.photo] {
			if (open_report_record_handler)
				open_report_record_handler(owner, photo);
		};
	}
	if (page < issues.last())
		change_page(Message::RecoveryRecordsNext, Icon::Forward, page + 1);
}
}	 // namespace shuba::ui
