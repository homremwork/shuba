#include "UI/AppShell/RouteCoordinator.hpp"

#include "UI/Session/PhotoSession.hpp"
#include "UI/View/ScreenText.hpp"

#include <algorithm>
#include <utility>

namespace shuba::ui {
std::optional<int> ScreenScrollHistory::transition(const RouteState& route,
												   bool filtering,
												   int previous_y) {
	const Key next{
		.destination	   = route.destination,
		.record			   = route.destination == RootDestination::ItemDetail
								 ? route.selected_item_id
							 : route.destination == RootDestination::StorageDetail
								 ? route.selected_storage_id
								 : std::nullopt,
		.filtering		   = supports_filters(route.destination) && filtering,
		.reviewing_discard = route.reviewing_discard};
	if (current == next)
		return std::nullopt;
	// Only a trip from an expanded report owns its scroll offset. Opening an
	// issue should show the record heading and selected photo even when this
	// detail has a saved offset from an earlier visit through the catalog.
	const auto& stack = route.contextual_return_locations;
	if (next.destination != RootDestination::BackupRecovery
		&& (stack.empty()
			|| stack.front().destination != RootDestination::BackupRecovery))
		report_offset = 0;
	if (current && current->destination == RootDestination::BackupRecovery
		&& !stack.empty()
		&& stack.back().destination == RootDestination::BackupRecovery) {
		report_offset = std::max(0, previous_y);
		current		  = next;
		return 0;
	}
	if (current && next.destination == current->destination
		&& next.reviewing_discard != current->reviewing_discard) {
		// Treat the confirmation as an overlay. Preserve a form offset only
		// for this round trip, never for a different edit of the same type.
		current = next;
		if (next.reviewing_discard) {
			form_offset = std::max(0, previous_y);
			return 0;
		}
		return form_offset;
	}
	const auto remember = [](const Key& key) {
		return !key.filtering
			   && (supports_filters(key.destination)
				   || key.destination == RootDestination::StorageDetail
				   || key.destination == RootDestination::ItemDetail);
	};
	if (current && remember(*current)) {
		std::erase_if(positions, [this](const Entry& entry) {
			return entry.key == *current;
		});
		positions.push_back({*current, std::max(0, previous_y)});
		if (positions.size()
			> RouteState::maximum_contextual_return_locations + 2U) {
			// Retain the two list tabs even when a long trip through nested
			// storage exhausts the bounded detail history.
			const auto oldest =
				std::ranges::find_if(positions, [](const Entry& entry) {
				return entry.key.destination == RootDestination::ItemDetail
					   || entry.key.destination
							  == RootDestination::StorageDetail;
			});
			if (oldest != positions.end())
				positions.erase(oldest);
		}
	}
	current			 = next;
	if (next.destination == RootDestination::BackupRecovery)
		return std::exchange(report_offset, 0);
	const auto saved = std::ranges::find(positions, next, &Entry::key);
	return saved == positions.end() ? 0 : saved->offset;
}

void ScreenScrollHistory::forget(RootDestination destination) {
	if (destination == RootDestination::BackupRecovery)
		report_offset = 0;
	if (current && current->destination == destination)
		current.reset();
	std::erase_if(positions, [destination](const Entry& entry) {
		return entry.key.destination == destination;
	});
}

bool BackDecision::consumed() const noexcept {
	return action != BackAction::Unhandled;
}

BackDecision decide_back_navigation(
	const BackNavigationState& state) noexcept {
	if (state.shell_operation_active)
		return {};
	if (state.destination == RootDestination::BackupRecovery
		&& state.staged_import_confirmation_pending)
		return {.action = BackAction::CancelBackupReview};
	if (state.destination == RootDestination::BackupRecovery
		&& state.viewing_local_copies)
		return {.action = BackAction::CloseBackupHistory};
	if (state.session_fatal)
		return {};

	if (supports_filters(state.destination)
		&& state.catalog_filter_panel_visible) {
		return BackDecision{
			.action = BackAction::CloseCatalogFilterPanel};
	}

	if ((state.destination == RootDestination::PhotoViewer
		 || state.destination == RootDestination::ItemForm
		 || state.destination == RootDestination::StorageForm)
		&& state.photo_deletion_confirmation_pending
		&& !state.reviewing_discard) {
		return BackDecision{
			.action = BackAction::CancelPhotoDeletion};
	}

	switch (state.destination) {
		case RootDestination::ItemDetail:
		case RootDestination::StorageDetail:
			return state.contextual_return_available
					   ? BackDecision{.action = BackAction::
												  RestoreContextualLocation}
					   : BackDecision{};
		case RootDestination::ItemForm:
		case RootDestination::StorageForm:
		case RootDestination::Settings:
			if (state.reviewing_discard)
				return {.action = BackAction::KeepEditing};
			if (state.tag_clear_confirmation_pending)
				return {.action = BackAction::CancelTagClear};
			if (state.form_has_changes)
				return {.action = BackAction::ReviewFormDiscard};
			return BackDecision{
				.action = BackAction::ReturnToFormDestination};
		case RootDestination::PhotoViewer:
			if (state.selected_viewer_owner_is_item
				|| state.selected_viewer_owner_is_storage) {
				return BackDecision{
					.action = BackAction::ReturnPhotoViewerToOwner};
			}
			return {};
		case RootDestination::BackupRecovery:
			return {.action = BackAction::ReturnFromBackupRecovery};
		case RootDestination::Catalog:
			return {};
		case RootDestination::Storages:
		case RootDestination::Add:
		case RootDestination::More:
			return BackDecision{.action =
											BackAction::SelectCatalog};
	}

	return {};
}

RouteCoordinator::RouteCoordinator(Dependencies dependencies)
	: session(dependencies.session)
	, route(dependencies.route)
	, backup(dependencies.backup)
	, feedback(dependencies.feedback)
	, photo_display(dependencies.photo_display)
	, cleanup_item_pending_photos_handler(
		  std::move(dependencies.cleanup_item_pending_photos))
	, cleanup_storage_pending_photos_handler(
		  std::move(dependencies.cleanup_storage_pending_photos))
	, refresh_all_handler(std::move(dependencies.refresh_all)) {}

void RouteCoordinator::select_root(RootDestination destination_value) {
	// A review owns files. Only its explicit discard or replacement may
	// release them. A stale navigation event must not orphan the review.
	if (backup.detail_open()
		&& destination_value != RootDestination::BackupRecovery)
		return;
	feedback.clear_edit();
	feedback.clear_photo();
	const RootDestination previous_destination = route.destination;
	if (destination_value == RootDestination::BackupRecovery
		&& previous_destination != destination_value)
		route.recovery_origin =
			previous_destination == RootDestination::Catalog
					|| previous_destination == RootDestination::Storages
				? previous_destination
				: RootDestination::More;
	if (destination_value != RootDestination::Add)
		route.add_location = {};
	if (destination_value == RootDestination::Settings) {
		route.form_return_destination = RootDestination::More;
		route.settings_issue		  = CatalogSettingsIssue::None;
	}
	leave_current_form_if_needed(destination_value);
	route.contextual_return_locations.clear();
	route.destination = destination_value;
	reset_transient_state_for_destination(
		destination_value, destination_value != previous_destination);
	refresh_all();
}

void RouteCoordinator::open_item_detail(
	core::StableIdentifier item_id) {
	feedback.clear_edit();
	feedback.clear_photo();
	if (const std::optional<RouteLocation> location =
			current_location())
		route.remember_location(*location);
	clear_photo_viewer_state();
	route.selected_storage_id.reset();
	route.selected_item_id = std::move(item_id);
	route.destination	   = RootDestination::ItemDetail;
	refresh_all();
}

void RouteCoordinator::open_storage_detail(
	core::StableIdentifier storage_id) {
	feedback.clear_edit();
	feedback.clear_photo();
	if (const std::optional<RouteLocation> location =
			current_location())
		route.remember_location(*location);
	clear_photo_viewer_state();
	route.selected_item_id.reset();
	route.selected_storage_id	  = std::move(storage_id);
	route.destination			  = RootDestination::StorageDetail;
	route.storage_detail		  = {};
	refresh_all();
}

void RouteCoordinator::open_report_record(
	const domain::PhotoOwner& owner,
	const std::optional<core::StableIdentifier>& photo_id) {
	if (route.destination != RootDestination::BackupRecovery
		|| !backup.report.expanded || backup.detail_open()
		|| backup.picker_generation || !session.ready_for_browsing())
		return;
	const bool item = owner.type == domain::PhotoOwnerType::Item;
	if (item ? !catalog::find_item_envelope(session.repository, owner.id)
			 : !catalog::find_storage_envelope(session.repository, owner.id))
		return;
	if (photo_id) {
		const auto* photo =
			catalog::find_photo_envelope(session.repository, *photo_id);
		if (!photo || domain::owner_of(photo->record) != owner)
			return;
	}
	route.remember_location({.destination	= RootDestination::BackupRecovery,
							 .backup_report = backup.report});
	backup = {};
	feedback.clear_backup();
	feedback.clear_edit();
	feedback.clear_photo();
	clear_photo_viewer_state();
	route.selected_item_id.reset();
	route.selected_storage_id.reset();
	if (item) {
		route.selected_item_id = owner.id;
		route.destination	   = RootDestination::ItemDetail;
	} else {
		route.selected_storage_id = owner.id;
		route.storage_detail	  = {};
		route.destination		  = RootDestination::StorageDetail;
	}
	if (photo_id) {
		route.selected_photo_owner = owner;
		route.selected_photo_id	   = photo_id;
	}
	refresh_all();
}

void RouteCoordinator::open_photo_viewer(
	const domain::PhotoOwner& owner,
	const std::optional<core::StableIdentifier>& requested_photo_id) {
	feedback.clear_edit();
	feedback.clear_photo();
	route.selected_photo_owner = owner;
	route.selected_photo_id =
		requested_photo_id.has_value()
			? requested_photo_id
			: first_viewable_photo_id(session.repository, owner);
	if (owner.type == domain::PhotoOwnerType::Item)
		route.selected_item_id = owner.id;
	else
		route.selected_storage_id = owner.id;
	photo_display.reset();
	route.destination = RootDestination::PhotoViewer;
	refresh_all();
}

void RouteCoordinator::return_from_form(
	RootDestination destination_value) {
	feedback.clear_edit();
	feedback.clear_photo();
	const RootDestination previous_destination = route.destination;
	leave_current_form_if_needed(destination_value);
	if (feedback.photo_diagnostics.empty())
		feedback.clear_photo();
	route.destination = destination_value;
	reset_transient_state_for_destination(
		destination_value, destination_value != previous_destination);
	refresh_all();
}

bool RouteCoordinator::handle_system_back(
	const BackDecision& decision) {
	switch (decision.action) {
		case BackAction::RestoreContextualLocation:
			if (route.contextual_return_locations.empty())
				return false;
			restore_contextual_return_location();
			return true;
		case BackAction::SelectCatalog:
			select_root(RootDestination::Catalog);
			return true;
		case BackAction::ReviewFormDiscard:
		case BackAction::KeepEditing:
			route.reviewing_discard =
				decision.action == BackAction::ReviewFormDiscard;
			refresh_all();
			return true;
		case BackAction::ReturnToFormDestination:
			return_from_form(route.form_return_destination.value_or(
				RootDestination::Catalog));
			return true;
		case BackAction::ReturnPhotoViewerToOwner: {
			if (!route.selected_photo_owner.has_value())
				return false;
			if (route.selected_photo_owner->type
				== domain::PhotoOwnerType::Item) {
				route.selected_item_id = route.selected_photo_owner->id;
				route.destination	   = RootDestination::ItemDetail;
			} else {
				route.selected_storage_id = route.selected_photo_owner->id;
				route.destination		  = RootDestination::StorageDetail;
			}
			photo_display.reset();
			refresh_all();
			return true;
		}
		case BackAction::ReturnFromBackupRecovery:
			select_root(route.recovery_origin);
			return true;
		case BackAction::Unhandled:
		case BackAction::CloseCatalogFilterPanel:
		case BackAction::CancelBackupReview:
		case BackAction::CloseBackupHistory:
		case BackAction::CancelPhotoDeletion:
		case BackAction::CancelTagClear:
			return false;
	}

	return false;
}

std::optional<RouteLocation>
RouteCoordinator::current_location() const {
	switch (route.destination) {
		case RootDestination::Catalog:
		case RootDestination::Storages:
		case RootDestination::Add:
		case RootDestination::More:
			return RouteLocation{.destination = route.destination};
		case RootDestination::ItemDetail:
			if (!route.selected_item_id.has_value())
				return std::nullopt;
			return RouteLocation{
				.destination		  = RootDestination::ItemDetail,
				.selected_item_id	  = route.selected_item_id,
				.selected_photo_owner = route.selected_photo_owner,
				.selected_photo_id	  = route.selected_photo_id};
		case RootDestination::StorageDetail:
			if (!route.selected_storage_id.has_value())
				return std::nullopt;
			return RouteLocation{
				.destination		  = RootDestination::StorageDetail,
				.selected_storage_id  = route.selected_storage_id,
				.selected_photo_owner = route.selected_photo_owner,
				.selected_photo_id	  = route.selected_photo_id,
				.storage_detail		  = route.storage_detail};
		case RootDestination::ItemForm:
		case RootDestination::StorageForm:
		case RootDestination::Settings:
		case RootDestination::PhotoViewer:
		case RootDestination::BackupRecovery:
			return std::nullopt;
	}

	return std::nullopt;
}

void RouteState::remember_location(const RouteLocation& location) {
	if (contextual_return_locations.size()
		>= RouteState::maximum_contextual_return_locations) {
		if (contextual_return_locations.size() > 1U) {
			contextual_return_locations.erase(
				contextual_return_locations.begin() + 1);
		} else {
			return;
		}
	}
	contextual_return_locations.push_back(location);
}

void RouteState::finish_form_save(
	const std::optional<core::StableIdentifier>& record_id, FormMode mode,
	const std::optional<core::StableIdentifier>& imported_photo_id) {
	const auto origin =
		form_return_destination.value_or(RootDestination::Catalog);
	form_return_destination.reset();
	if (!record_id) {
		destination = origin;
		return;
	}
	if (mode == FormMode::Create) {
		RouteLocation location{.destination = origin};
		if (origin == RootDestination::StorageDetail) {
			location.selected_storage_id  = selected_storage_id;
			location.storage_detail		  = storage_detail;
			location.selected_photo_owner = selected_photo_owner;
			location.selected_photo_id	  = selected_photo_id;
		}
		remember_location(location);
		selected_photo_owner.reset();
		selected_photo_id.reset();
		storage_detail = {};
	}
	const bool item = destination == RootDestination::ItemForm;
	destination =
		item ? RootDestination::ItemDetail : RootDestination::StorageDetail;
	selected_item_id	= item ? record_id : std::nullopt;
	selected_storage_id = item ? std::nullopt : record_id;
	if (imported_photo_id) {
		selected_photo_id = imported_photo_id;
		selected_photo_owner =
			domain::PhotoOwner{.type = item ? domain::PhotoOwnerType::Item
											: domain::PhotoOwnerType::Storage,
							   .id	 = *record_id};
	}
}

void RouteCoordinator::restore_contextual_return_location() {
	feedback.clear_edit();
	feedback.clear_photo();
	const RouteLocation location =
		route.contextual_return_locations.back();
	route.contextual_return_locations.pop_back();
	apply_location(location);
	reset_transient_state_for_destination(location.destination, true);
	if (location.destination == RootDestination::BackupRecovery)
		backup.report = location.backup_report;
	route.storage_detail	   = location.storage_detail;
	route.selected_photo_owner = location.selected_photo_owner;
	route.selected_photo_id	   = location.selected_photo_id;
	refresh_all();
}

void RouteCoordinator::apply_location(
	const RouteLocation& location) {
	route.destination		  = location.destination;
	route.selected_item_id	  = location.selected_item_id;
	route.selected_storage_id = location.selected_storage_id;
}

void RouteCoordinator::clear_photo_viewer_state() {
	route.selected_photo_owner.reset();
	route.selected_photo_id.reset();
	photo_display.reset();
}

void RouteCoordinator::reset_transient_state_for_destination(
	RootDestination destination_value, bool destination_changed) {
	if (route.destination != RootDestination::ItemDetail
		&& route.destination != RootDestination::ItemForm
		&& !(route.destination == RootDestination::PhotoViewer
			 && route.selected_photo_owner
			 && route.selected_photo_owner->type
					== domain::PhotoOwnerType::Item)) {
		route.selected_item_id.reset();
	}
	if (route.destination != RootDestination::StorageDetail
		&& route.destination != RootDestination::StorageForm
		&& route.destination != RootDestination::ItemForm
		&& !(route.destination == RootDestination::PhotoViewer
			 && route.selected_photo_owner
			 && route.selected_photo_owner->type
					== domain::PhotoOwnerType::Storage)) {
		route.selected_storage_id.reset();
	}
	if (route.destination == RootDestination::ItemDetail
		|| route.destination == RootDestination::StorageDetail)
		photo_display.reset();
	else if (route.destination != RootDestination::PhotoViewer)
		clear_photo_viewer_state();
	if (destination_changed)
		photo_display.pending_delete_photo_id.reset();
	if (route.destination != RootDestination::ItemForm
		&& route.destination != RootDestination::StorageForm
		&& route.destination != RootDestination::Settings) {
		route.form_return_destination.reset();
		route.reviewing_discard = false;
		route.settings_issue	= CatalogSettingsIssue::None;
	}
	if (destination_value != RootDestination::BackupRecovery) {
		backup = {};
		feedback.clear_backup();
	}
}

void RouteCoordinator::leave_current_form_if_needed(
	RootDestination destination_value) {
	if (route.destination == RootDestination::ItemForm
		&& destination_value != RootDestination::ItemForm
		&& cleanup_item_pending_photos_handler) {
		cleanup_item_pending_photos_handler();
	}
	if (route.destination == RootDestination::StorageForm
		&& destination_value != RootDestination::StorageForm
		&& cleanup_storage_pending_photos_handler) {
		cleanup_storage_pending_photos_handler();
	}
}

void RouteCoordinator::refresh_all() {
	if (refresh_all_handler)
		refresh_all_handler();
}
}	 // namespace shuba::ui
