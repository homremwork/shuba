#pragma once

#include "Catalog/LocalCatalogCopies.hpp"
#include "Catalog/PhotoExport.hpp"
#include "Catalog/Search.hpp"
#include "Core/Identifier.hpp"
#include "Domain/Domain.hpp"
#include "UI/Session/BackupRecoveryTypes.hpp"
#include "UI/Session/CatalogSettingsSession.hpp"
#include "UI/Session/EntityEditTypes.hpp"
#include "UI/Session/ItemFinanceFields.hpp"
#include "UI/Session/PhotoSessionTypes.hpp"
#include "UI/View/ChoiceState.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace shuba::ui {
enum class RootDestination : std::uint8_t {
	Catalog,
	Storages,
	Add,
	More,
	ItemDetail,
	StorageDetail,
	ItemForm,
	StorageForm,
	PhotoViewer,
	BackupRecovery,
	Settings,
};

[[nodiscard]] constexpr bool supports_filters(
	RootDestination destination) noexcept {
	return destination == RootDestination::Catalog
		   || destination == RootDestination::Storages;
}

enum class FormMode : std::uint8_t {
	Create,
	Edit,
};

struct ManagedPhotoDeckState final {
	bool staged_selected{};
	std::size_t selected_index{};
	std::optional<std::size_t> staged_main_index;
	bool confirming_clear{};
};

struct ResultListState final {
	static constexpr std::size_t page_size = 24;
	std::size_t visible{page_size};
	bool sort_expanded{};
	friend bool operator==(const ResultListState&,
						   const ResultListState&) = default;
};

struct StorageDetailState final {
	bool include_nested{true};
	bool include_archived{};
	bool expand_children{};
	ResultListState children;
	ResultListState items;
	catalog::SearchOrder item_order{catalog::SearchOrder::BestMatch};
	friend bool operator==(const StorageDetailState&,
						   const StorageDetailState&) = default;
};

struct BackupReportState final {
	bool expanded{};
	bool technical{};
	std::size_t page{};
	std::size_t records_page{};
	friend bool operator==(const BackupReportState&,
						   const BackupReportState&) = default;
};

struct RouteLocation final {
	RootDestination destination{RootDestination::Catalog};
	std::optional<core::StableIdentifier> selected_item_id;
	std::optional<core::StableIdentifier> selected_storage_id;
	std::optional<domain::PhotoOwner> selected_photo_owner;
	std::optional<core::StableIdentifier> selected_photo_id;
	StorageDetailState storage_detail;
	BackupReportState backup_report;

	friend bool operator==(const RouteLocation&,
						   const RouteLocation&) = default;
};

struct AddLocationState final {
	std::optional<core::StableIdentifier> selected;
	bool expanded{};
	ChoiceState choices;
};

struct RouteState final {
	static constexpr std::size_t maximum_contextual_return_locations{64U};

	RootDestination destination{RootDestination::Catalog};
	std::optional<core::StableIdentifier> selected_item_id;
	std::optional<core::StableIdentifier> selected_storage_id;
	std::optional<domain::PhotoOwner> selected_photo_owner;
	std::optional<core::StableIdentifier> selected_photo_id;
	std::optional<RootDestination> form_return_destination;
	std::vector<RouteLocation> contextual_return_locations;
	StorageDetailState storage_detail;
	RootDestination recovery_origin{RootDestination::More};
	AddLocationState add_location;
	bool reviewing_discard{};
	CatalogSettingsIssue settings_issue{CatalogSettingsIssue::None};

	void remember_location(const RouteLocation& location);
	void finish_form_save(
		const std::optional<core::StableIdentifier>& record_id, FormMode mode,
		const std::optional<core::StableIdentifier>& imported_photo_id =
			std::nullopt);
};

struct CatalogFilterState final {
	catalog::CatalogSearchFilters applied;
	catalog::CatalogSearchFilters draft;
	bool panel_visible{};
	catalog::SearchOrder order{catalog::SearchOrder::BestMatch};
	catalog::StorageSearchFilters storage_filters;
	catalog::StorageSearchFilters storage_draft;
	ResultListState catalog_list;
	ResultListState storage_list;
	ChoiceState category_choices;
	ChoiceState storage_choices;

	void reset_choice_searches() {
		category_choices = {};
		storage_choices	 = {};
	}

	void open_panel(RootDestination destination) {
		if (!supports_filters(destination))
			return;
		reset_choice_searches();
		if (destination == RootDestination::Storages)
			storage_draft = storage_filters;
		else
			draft = applied;
		panel_visible = true;
	}

	void clear_draft(RootDestination destination) {
		reset_choice_searches();
		if (destination == RootDestination::Storages)
			storage_draft = {.order = storage_filters.order};
		else
			draft = {};
	}

	void apply_draft(RootDestination destination) {
		if (destination == RootDestination::Storages) {
			storage_filters = storage_draft;
			storage_list	= {};
		} else {
			applied		 = draft;
			catalog_list = {};
		}
		panel_visible = false;
	}

	void close_panel() {
		draft		  = applied;
		storage_draft = storage_filters;
		panel_visible = false;
	}
};

struct FormChoices final {
	ChoiceState classification;
	ChoiceState storage;
	ChoiceState tags;
};

struct FormErrors final {
	bool name{};
	bool classification{};
	std::optional<std::size_t> tag;

	[[nodiscard]] bool any() const noexcept {
		return name || classification || tag.has_value();
	}
};

struct ItemFormState final {
	ItemDraft draft;
	ItemDraft initial;
	FormErrors errors;
	FormChoices choices;
	FormMode mode{FormMode::Create};
	std::vector<PendingPhotoSource> pending_photos;
	ManagedPhotoDeckState photo_deck;
	bool storage_candidates_expanded{};
	bool tag_candidates_expanded{};
	bool category_candidates_expanded{};
	bool confirm_clear_tags{};
	bool listing_expanded{};
	bool finance_expanded{};
	std::optional<ItemFinanceError> finance_error;
};

struct StorageFormState final {
	StorageDraft draft;
	StorageDraft initial;
	FormErrors errors;
	FormChoices choices;
	FormMode mode{FormMode::Create};
	std::vector<PendingPhotoSource> pending_photos;
	ManagedPhotoDeckState photo_deck;
	bool parent_candidates_expanded{};
	bool tag_candidates_expanded{};
	bool type_candidates_expanded{};
	bool confirm_clear_tags{};
	bool archive_warning_acknowledged{};
};

struct FeedbackState final {
	std::string edit_message;
	std::vector<EntityEditDiagnostic> edit_diagnostics;
	bool edit_warning{};
	bool reveal_edit_message{};
	void clear_edit() {
		edit_message.clear();
		edit_diagnostics.clear();
		edit_warning		= false;
		reveal_edit_message = false;
	}
	std::string photo_message;
	std::vector<core::Diagnostic> photo_diagnostics;
	bool photo_details_expanded{};
	// Clearing a visit also retires any picker it opened, even when the
	// next screen is another new draft with no record ID.
	std::uint64_t photo_generation{};
	void clear_photo() {
		++photo_generation;
		photo_details_expanded = false;
		photo_message.clear();
		photo_diagnostics.clear();
	}

	std::string backup_message;
	std::vector<core::Diagnostic> backup_diagnostics;
	bool backup_warning{};
	void clear_backup() {
		backup_message.clear();
		backup_diagnostics.clear();
		backup_warning = false;
	}
};

struct LocalCatalogHistory final {
	std::vector<catalog::LocalCatalogCopy> copies;
	std::size_t page{};
	std::optional<std::size_t> selection;
};

struct BackupState final {
	std::optional<catalog::BackupImportStagingResult> pending_import_staging;
	std::optional<LocalCatalogHistory> history;
	bool import_warning_acknowledged{};
	BackupReportState report;
	bool reveal_start{};
	std::optional<std::uint64_t> picker_generation;
	[[nodiscard]] bool detail_open() const noexcept {
		return pending_import_staging || history;
	}
	void close_review() {
		pending_import_staging.reset();
		import_warning_acknowledged			 = false;
		report								 = {};
		reveal_start						 = true;
		if (history)
			history->selection.reset();
	}
	// A perfectly valid empty backup can still remove every current record.
	// Only skip this warning when both catalogs are known to be empty.
	[[nodiscard]] bool empty_replacement_warning(
		const CatalogSessionState& current) const noexcept {
		if (!pending_import_staging)
			return false;
		const auto& incoming = pending_import_staging->validation;
		const auto& records	 = current.repository;
		return incoming.import_allowed() && incoming.items_accepted == 0
			   && incoming.storages_accepted == 0
			   && incoming.photos_accepted == 0
			   && (current.fatal() || current.degraded()
				   || !records.items.empty() || !records.storages.empty()
				   || !records.photos.empty());
	}

	[[nodiscard]] bool warning_required(
		const CatalogSessionState& current) const noexcept {
		return pending_import_staging
			   && (pending_import_staging->validation
					   .explicit_warning_required()
				   || empty_replacement_warning(current));
	}

	[[nodiscard]] bool awaiting_acknowledgement(
		const CatalogSessionState& current) const noexcept {
		return !import_warning_acknowledged && warning_required(current);
	}
};

struct PhotoDisplayState final {
	catalog::PhotoDisplayResult result;
	std::optional<core::StableIdentifier> displayed_photo_id;
	std::optional<core::StableIdentifier> requested_display_photo_id;
	std::optional<core::StableIdentifier> pending_delete_photo_id;
	std::optional<core::StableIdentifier> viewer_transform_photo_id;
	std::uint64_t display_request_generation{};
	int viewer_rotation_quarter_turns{};
	float viewer_zoom{1.0f};
	float viewer_pan_x{};
	float viewer_pan_y{};
	bool metadata_expanded{};

	// Late callbacks from the previous viewer must not replace the new photo.
	void reset() {
		const auto next_generation = display_request_generation + 1;
		*this					   = {};
		display_request_generation = next_generation;
	}
};

}	 // namespace shuba::ui
