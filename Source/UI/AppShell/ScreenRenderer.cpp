#include "UI/AppShell/ScreenRenderer.hpp"

#include "Localization/Facade.hpp"
#include "UI/AppShell/ContentComponent.hpp"
#include "UI/View/ScreenText.hpp"

#include <algorithm>
#include <string>
#include <string_view>
#include <utility>

namespace shuba::ui {
namespace {
void set_item_summary(PreviewCardContent& card, const domain::ItemRecord& item,
					  const catalog::ItemProjection& projection,
					  const localization::Localization& localization) {
	using localization::MessageId;
	card.metadata	  = juce_text(localization.item_status_label(item.status));
	card.badge_colour = item_status_colour(item.status);
	card.location_warning =
		projection.broken_storage_reference || projection.storage_archived;
	card.media_warning =
		projection.photo_presence
		== catalog::PhotoPresenceState::MixedUsableAndBrokenPhotos;
	if (projection.broken_storage_reference)
		card.subtitle =
			juce_text(localization.text(MessageId::CatalogMissingStorage));
	else if (projection.storage_archived)
		card.subtitle =
			juce_text(localization.text(MessageId::CatalogInArchive))
			+ juce_text(" · ") + juce_text(projection.storage_display_name);
	else if (!item.storage_id)
		card.subtitle =
			juce_text(localization.text(MessageId::CatalogUnassigned));
	else
		card.subtitle = juce_text(projection.storage_path_label.empty()
									  ? projection.storage_display_name
									  : projection.storage_path_label);
	const auto& price = item.status == domain::ItemStatus::Sold
							? item.finance.real_sale_price
							: item.listing.price;
	card.extra		  = juce_text(price ? money_summary(price) : item.category);
}

void set_storage_summary(PreviewCardContent& card,
						 const domain::StorageRecord& storage,
						 const catalog::StorageProjection& projection,
						 const catalog::CatalogRepositoryState& repository,
						 const localization::Localization& localization) {
	using localization::MessageId;
	card.icon = Icon::Storage;
	card.metadata =
		juce_text(localization.item_count(projection.nested_item_count));
	card.badge_colour = accent_colour();
	card.location_warning =
		projection.parent_reference_state == domain::ReferenceState::Broken
		|| projection.has_parent_cycle;
	card.media_warning =
		projection.photo_presence
		== catalog::PhotoPresenceState::MixedUsableAndBrokenPhotos;
	if (card.location_warning)
		card.subtitle =
			juce_text(localization.text(MessageId::CatalogMissingParent));
	else if (storage.parent_storage_id) {
		const auto parent = repository.storage_projections.find(
			storage.parent_storage_id->value());
		if (parent != repository.storage_projections.end())
			card.subtitle = juce_text(parent->second.path_label);
	}
	if (!card.location_warning && !storage.location.empty()) {
		if (card.subtitle.isNotEmpty())
			card.subtitle += juce_text(" · ");
		card.subtitle += juce_text(storage.location);
	}
	if (storage.lifecycle_status == domain::StorageLifecycleStatus::Archived)
		card.extra = juce_text(
			localization.storage_lifecycle_label(storage.lifecycle_status));
	else
		card.extra = juce_text(storage.storage_type);
}

[[nodiscard]] juce::String representative_broken_placeholder(
	catalog::PhotoPresenceState presence) {
	if (presence == catalog::PhotoPresenceState::OnlyBrokenPhotos)
		return "Photo media needs attention.";
	if (presence == catalog::PhotoPresenceState::MixedUsableAndBrokenPhotos)
		return "Representative photo needs attention.";
	return "Photo preview is unavailable.";
}
}	 // namespace
ScreenRenderer::ScreenRenderer(Dependencies dependencies)
	: session(dependencies.session)
	, route(dependencies.route)
	, catalog_filter_state(dependencies.catalog_filter_state)
	, item_form(dependencies.item_form)
	, storage_form(dependencies.storage_form)
	, feedback(dependencies.feedback)
	, backup(dependencies.backup)
	, photo_display(dependencies.photo_display)
	, preview_cache(dependencies.preview_cache)
	, shell_operation_state(dependencies.shell_operation_state)
	, localization(dependencies.localization)
	, content(&dependencies.content)
	, editors(dependencies.editors)
	, catalog_query_provider(std::move(dependencies.queries.catalog_query))
	, storage_query_provider(std::move(dependencies.queries.storage_query))
	, select_root_handler(std::move(dependencies.actions.select_root))
	, show_guides_handler(std::move(dependencies.actions.show_guides))
	, continue_editing_handler(std::move(dependencies.actions.continue_editing))
	, discard_changes_handler(std::move(dependencies.actions.discard_changes))
	, open_item_detail_handler(std::move(dependencies.actions.open_item_detail))
	, open_storage_detail_handler(
		  std::move(dependencies.actions.open_storage_detail))
	, open_report_record_handler(
		  std::move(dependencies.actions.open_report_record))
	, open_photo_viewer_handler(
		  std::move(dependencies.actions.open_photo_viewer))
	, open_new_item_form_handler(
		  std::move(dependencies.actions.open_new_item_form))
	, open_existing_item_form_handler(
		  std::move(dependencies.actions.open_existing_item_form))
	, open_new_storage_form_handler(
		  std::move(dependencies.actions.open_new_storage_form))
	, open_existing_storage_form_handler(
		  std::move(dependencies.actions.open_existing_storage_form))
	, request_add_photos_handler(
		  std::move(dependencies.actions.request_add_photos))
	, request_add_pending_item_photos_handler(
		  std::move(dependencies.actions.request_add_pending_item_photos))
	, request_add_pending_storage_photos_handler(
		  std::move(dependencies.actions.request_add_pending_storage_photos))
	, request_export_photo_handler(
		  std::move(dependencies.actions.request_export_photo))
	, request_export_backup_handler(
		  std::move(dependencies.actions.request_export_backup))
	, request_export_diagnostic_archive_handler(
		  std::move(dependencies.actions.request_export_diagnostic_archive))
	, request_import_backup_handler(
		  std::move(dependencies.actions.request_import_backup))
	, retry_normal_startup_handler(
		  std::move(dependencies.actions.retry_normal_startup))
	, confirm_staged_backup_import_handler(
		  std::move(dependencies.actions.confirm_staged_backup_import))
	, discard_staged_backup_import_handler(
		  std::move(dependencies.actions.discard_staged_backup_import))
	, request_local_catalog_handler(
		  std::move(dependencies.actions.request_local_catalog))
	, cleanup_item_pending_photos_handler(
		  std::move(dependencies.actions.cleanup_item_pending_photos))
	, cleanup_storage_pending_photos_handler(
		  std::move(dependencies.actions.cleanup_storage_pending_photos))
	, remove_item_pending_photo_handler(
		  std::move(dependencies.actions.remove_item_pending_photo))
	, remove_storage_pending_photo_handler(
		  std::move(dependencies.actions.remove_storage_pending_photo))
	, set_item_pending_photo_as_main_handler(
		  std::move(dependencies.actions.set_item_pending_photo_as_main))
	, set_storage_pending_photo_as_main_handler(
		  std::move(dependencies.actions.set_storage_pending_photo_as_main))
	, request_delete_photo_handler(
		  std::move(dependencies.actions.request_delete_photo))
	, confirm_delete_photo_handler(
		  std::move(dependencies.actions.confirm_delete_photo))
	, cancel_delete_photo_handler(
		  std::move(dependencies.actions.cancel_delete_photo))
	, show_catalog_storages_handler(
		  std::move(dependencies.actions.show_catalog_storages))
	, reset_search_handler(std::move(dependencies.actions.reset_search))
	, request_set_main_photo_handler(
		  std::move(dependencies.actions.request_set_main_photo))
	, request_internal_preview_handler(
		  std::move(dependencies.actions.request_internal_preview))
	, request_staged_preview_handler(
		  std::move(dependencies.actions.request_staged_preview))
	, preview_failure_message_handler(
		  std::move(dependencies.actions.preview_failure_message))
	, request_photo_display_handler(
		  std::move(dependencies.actions.request_photo_display))
	, refresh_all_handler(std::move(dependencies.actions.refresh_all))
	, refresh_content_handler(std::move(dependencies.actions.refresh_content)) {
}

juce::String ScreenRenderer::screen_title() const {
	using M			   = localization::MessageId;
	using D			   = RootDestination;
	const auto message = [this] {
		switch (route.destination) {
			case D::Catalog:
				return M::NavigationCatalog;
			case D::Storages:
				return M::NavigationStorages;
			case D::Add:
				return M::NavigationAdd;
			case D::More:
				return M::NavigationMore;
			case D::Settings:
				return M::SettingsTitle;
			case D::ItemDetail:
				return M::TitleItemDetail;
			case D::StorageDetail:
				return M::TitleStorageDetail;
			case D::ItemForm:
				return item_form.mode == FormMode::Create ? M::TitleAddItem
														  : M::TitleEditItem;
			case D::StorageForm:
				return storage_form.mode == FormMode::Create
						   ? M::TitleAddStorage
						   : M::TitleEditStorage;
			case D::PhotoViewer:
				return M::TitlePhotoViewer;
			case D::BackupRecovery:
				if (backup.pending_import_staging)
					return M::BackupReviewTitle;
				if (backup.history)
					return M::BackupLocalTitle;
				return session.fatal() ? M::TitleFatalRecovery
									   : M::TitleBackupRecovery;
		}
		return M::NavigationCatalog;
	}();
	return juce_text(localization.text(message));
}

void ScreenRenderer::add_photo_feedback() {
	using Message	   = localization::MessageId;
	const auto& issues = feedback.photo_diagnostics;
	if (feedback.photo_message.empty() && issues.empty())
		return;
	auto summary =
		juce_text(feedback.photo_message.empty()
					  ? localization.text(Message::PhotosFeedbackReview)
					  : feedback.photo_message);
	if (std::ranges::any_of(issues, [](const auto& issue) {
		return issue.code == "photo_import_duplicate_source_warning";
	}))
		summary +=
			" " + juce_text(localization.text(Message::PhotosDuplicateAdded));
	auto& result = content->add_label(
		summary, 46,
		issues.empty() ? selected_colour() : warning_panel_colour(), true);
	mark_guide_target(result, GuideTarget::PhotoResult);
	if (issues.empty())
		return;

	auto& toggle = content->add_button(
		juce_text(localization.text(feedback.photo_details_expanded
										? Message::FeedbackHideDetails
										: Message::FeedbackShowDetails)),
		48, feedback.photo_details_expanded ? Icon::Up : Icon::Down);
	toggle.setEnabled(!shell_operation_state.active());
	toggle.onClick = [this] {
		feedback.photo_details_expanded = !feedback.photo_details_expanded;
		refresh_content();
	};
	if (feedback.photo_details_expanded)
		content->add_label(juce_text(core_diagnostic_summary(issues)), 54,
						   panel_colour());
}

void ScreenRenderer::build_screen() {
	if (route.reviewing_discard && session.ready_for_browsing())
		return build_discard_review();
	if (session.ready_for_browsing() && !feedback.edit_message.empty()) {
		const bool review =
			feedback.edit_warning || !feedback.edit_diagnostics.empty();
		content->add_label(juce_text(feedback.edit_message), review ? 84 : 46,
						   review ? warning_panel_colour() : selected_colour(),
						   true);
	}
	using D = RootDestination;
	if (route.destination == D::ItemDetail
		|| route.destination == D::StorageDetail)
		add_photo_feedback();
	switch (route.destination) {
		case D::Catalog:
			return build_catalog_content();
		case D::Storages:
			return build_storages_content();
		case D::Add:
			return build_add_content();
		case D::More:
			return build_more_content();
		case D::Settings:
			return build_settings_content();
		case D::ItemDetail:
			return build_item_detail_content();
		case D::StorageDetail:
			return build_storage_detail_content();
		case D::ItemForm:
			return build_item_form_content();
		case D::StorageForm:
			return build_storage_form_content();
		case D::PhotoViewer:
			return build_photo_viewer_content();
		case D::BackupRecovery:
			return build_backup_recovery_content();
	}
}

std::string ScreenRenderer::catalog_query() const {
	return catalog_query_provider ? catalog_query_provider() : std::string{};
}

std::string ScreenRenderer::storage_query() const {
	return storage_query_provider ? storage_query_provider() : std::string{};
}

ScreenRenderer::PreviewCardBuildResult
ScreenRenderer::build_item_result_preview_card(
	const catalog::SearchResult& result,
	ImagePreviewRequestPriority preview_priority) {
	PreviewCardBuildResult card;
	card.content.title =
		result.display_title.empty()
			? juce_text(localization.text(
				  localization::MessageId::CatalogPreviewUntitledItem))
			: juce_text(result.display_title);

	const auto* item =
		catalog::find_item_envelope(session.repository, result.record_id);
	const auto projection =
		session.repository.item_projections.find(result.record_id.value());
	if (item != nullptr
		&& projection != session.repository.item_projections.end())
		set_item_summary(card.content, item->record, projection->second,
						 localization);
	apply_representative_preview(result, preview_priority, card);
	return card;
}

ScreenRenderer::PreviewCardBuildResult
ScreenRenderer::build_storage_result_preview_card(
	const catalog::SearchResult& result,
	ImagePreviewRequestPriority preview_priority) {
	PreviewCardBuildResult card;
	card.content.title =
		result.display_title.empty()
			? juce_text(localization.text(
				  localization::MessageId::CatalogPreviewDefaultStorage))
			: juce_text(result.display_title);

	const auto* storage =
		catalog::find_storage_envelope(session.repository, result.record_id);
	const auto projection =
		session.repository.storage_projections.find(result.record_id.value());
	if (storage != nullptr
		&& projection != session.repository.storage_projections.end())
		set_storage_summary(card.content, storage->record, projection->second,
							session.repository, localization);
	apply_representative_preview(result, preview_priority, card);
	return card;
}

CompactStorageCardContent
ScreenRenderer::build_storage_result_compact_card(
	const catalog::SearchResult& result,
	ImagePreviewRequestPriority preview_priority) {
	CompactStorageCardContent card;
	card.name =
		result.display_title.empty()
			? juce_text(localization.text(
				  localization::MessageId::CatalogPreviewDefaultStorage))
			: juce_text(result.display_title);
	card.item_count =
		juce_text(localization.item_count(result.nested_item_count));
	card.warning = result.warnings.broken_parent_reference
				   || result.warnings.broken_photos;
	apply_representative_preview(result, preview_priority, card);
	return card;
}

ScreenRenderer::PreviewCardBuildResult
ScreenRenderer::build_storage_preview_card(
	const persistence::StorageEnvelope& storage,
	const catalog::StorageProjection& projection,
	ImagePreviewRequestPriority preview_priority) {
	PreviewCardBuildResult card;
	card.content.title =
		storage.record.display_name.empty()
			? juce_text(localization.text(
				  localization::MessageId::CatalogPreviewDefaultStorage))
			: juce_text(storage.record.display_name);

	set_storage_summary(card.content, storage.record, projection,
						session.repository, localization);
	apply_representative_preview(
		projection.photo_presence, projection.representative_photo_id,
		projection.representative_usable_photo_id, preview_priority, card);
	return card;
}

CompactStorageCardContent ScreenRenderer::build_storage_compact_card(
	const persistence::StorageEnvelope& storage,
	const catalog::StorageProjection& projection,
	ImagePreviewRequestPriority preview_priority) {
	CompactStorageCardContent card;
	card.name =
		storage.record.display_name.empty()
			? juce_text(localization.text(
				  localization::MessageId::CatalogPreviewDefaultStorage))
			: juce_text(storage.record.display_name);
	card.item_count =
		juce_text(localization.item_count(projection.nested_item_count));
	card.warning =
		projection.parent_reference_state == domain::ReferenceState::Broken
		|| projection.has_parent_cycle
		|| projection.photo_presence
			   == catalog::PhotoPresenceState::MixedUsableAndBrokenPhotos;
	apply_representative_preview(
		projection.photo_presence, projection.representative_photo_id,
		projection.representative_usable_photo_id, preview_priority, card);
	return card;
}

void ScreenRenderer::apply_representative_preview(
	const catalog::SearchResult& result,
	ImagePreviewRequestPriority preview_priority,
	PreviewCardBuildResult& card) {
	apply_representative_preview(
		result.photo_presence, result.representative_photo_id,
		result.representative_usable_photo_id, preview_priority, card);
}

void ScreenRenderer::apply_representative_preview(
	const catalog::SearchResult& result,
	ImagePreviewRequestPriority preview_priority,
	CompactStorageCardContent& card) {
	apply_representative_preview(
		result.photo_presence, result.representative_photo_id,
		result.representative_usable_photo_id, preview_priority, card);
}

void ScreenRenderer::apply_representative_preview(
	catalog::PhotoPresenceState photo_presence,
	const std::optional<core::StableIdentifier>& representative_photo_id,
	const std::optional<core::StableIdentifier>& representative_usable_photo_id,
	ImagePreviewRequestPriority preview_priority,
	PreviewCardBuildResult& card) {
	if (!representative_photo_id.has_value()) {
		card.content.state = PreviewImageVisualState::Empty;
		return;
	}

	if (!representative_usable_photo_id.has_value()) {
		card.content.state = PreviewImageVisualState::Broken;
		card.content.placeholder =
			representative_broken_placeholder(photo_presence);
		return;
	}

	card.content.load_thumbnail =
		[this, photo_id = *representative_usable_photo_id, preview_priority] {
		return load_internal_preview_image(photo_id, list_preview_target_size,
										   preview_priority);
	};
}

void ScreenRenderer::apply_representative_preview(
	catalog::PhotoPresenceState photo_presence,
	const std::optional<core::StableIdentifier>& representative_photo_id,
	const std::optional<core::StableIdentifier>& representative_usable_photo_id,
	ImagePreviewRequestPriority preview_priority,
	CompactStorageCardContent& card) {
	if (!representative_photo_id.has_value()) {
		card.state = PreviewImageVisualState::Empty;
		return;
	}

	if (!representative_usable_photo_id.has_value()) {
		card.state		 = PreviewImageVisualState::Broken;
		card.placeholder = representative_broken_placeholder(photo_presence);
		return;
	}

	card.load_thumbnail = [this, photo_id = *representative_usable_photo_id,
						   preview_priority] {
		return load_internal_preview_image(
			photo_id, compact_storage_preview_target_size, preview_priority);
	};
}

ImagePreviewRenderState ScreenRenderer::load_internal_preview_image(
	const core::StableIdentifier& photo_id, ImagePreviewSize target_size,
	ImagePreviewRequestPriority priority) {
	ImagePreviewRenderState state;
	const ImagePreviewRequestIdentity identity =
		make_internal_photo_preview_identity(photo_id, target_size);
	const platform::ImagePixels* cached_pixels = preview_cache.find(identity);
	if (cached_pixels != nullptr) {
		state.image = juce_image_from_pixels(*cached_pixels);
		state.state = state.image.isValid() ? PreviewImageVisualState::Loaded
											: PreviewImageVisualState::Broken;
		state.placeholder = state.image.isValid()
								? juce::String{}
								: "Cached preview could not be displayed.";
		return state;
	}

	if (preview_failure_message_handler) {
		std::optional<juce::String> failure =
			preview_failure_message_handler(identity);
		if (failure.has_value()) {
			state.state		  = PreviewImageVisualState::Broken;
			state.placeholder = *failure;
			return state;
		}
	}

	if (!session.paths.has_value()) {
		state.state		  = PreviewImageVisualState::Broken;
		state.placeholder = "App-private media paths are unavailable.";
		return state;
	}

	if (request_internal_preview_handler)
		request_internal_preview_handler(photo_id, target_size, priority);
	state.state		  = PreviewImageVisualState::Loading;
	state.placeholder = "Preview loading in background.";
	return state;
}

ImagePreviewRenderState ScreenRenderer::load_staged_preview_image(
	const PendingPhotoSource& source, ImagePreviewSize target_size,
	ImagePreviewRequestPriority priority) {
	ImagePreviewRenderState state;
	state.state = PreviewImageVisualState::Staged;
	if (!source.ready_for_import() || !source.staged_path.has_value()) {
		state.state		  = PreviewImageVisualState::Broken;
		state.placeholder = "Staged photo is not ready for preview.";
		return state;
	}

	const ImagePreviewRequestIdentity identity =
		make_staged_photo_preview_identity(source, target_size);
	const platform::ImagePixels* cached_pixels = preview_cache.find(identity);
	if (cached_pixels != nullptr) {
		state.image = juce_image_from_pixels(*cached_pixels);
		state.state = state.image.isValid() ? PreviewImageVisualState::Staged
											: PreviewImageVisualState::Broken;
		state.placeholder = state.image.isValid()
								? juce::String{}
								: "Cached preview could not be displayed.";
		return state;
	}
	if (preview_failure_message_handler) {
		std::optional<juce::String> failure =
			preview_failure_message_handler(identity);
		if (failure.has_value()) {
			state.state		  = PreviewImageVisualState::Broken;
			state.placeholder = *failure;
			return state;
		}
	}

	if (request_staged_preview_handler)
		request_staged_preview_handler(source, target_size, priority);
	state.state		  = PreviewImageVisualState::Loading;
	state.placeholder = "Staged preview loading in background.";
	return state;
}

std::optional<core::StableIdentifier>
ScreenRenderer::selected_photo_id_for_owner(
	const domain::PhotoOwner& owner) const {
	const catalog::OwnerPhotoProjection* projection =
		owner_photo_projection(session.repository, owner);
	if (projection == nullptr || projection->ordered_photo_ids.empty())
		return std::nullopt;

	if (route.selected_photo_owner.has_value()
		&& *route.selected_photo_owner == owner && route.selected_photo_id
		&& find_photo_index_in_order(projection->ordered_photo_ids,
									 *route.selected_photo_id)) {
		return route.selected_photo_id;
	}

	return first_viewable_photo_id(session.repository, owner);
}

void ScreenRenderer::add_owner_photos(const domain::PhotoOwner& owner) {
	using Message		   = localization::MessageId;
	const auto enabled	   = !shell_operation_state.active();
	const auto* projection = owner_photo_projection(session.repository, owner);
	if (const auto selected = selected_photo_id_for_owner(owner);
		selected && projection) {
		const auto& ids = projection->ordered_photo_ids;
		const auto index =
			find_photo_index_in_order(ids, *selected).value_or(0);
		const auto is_usable = [projection](const core::StableIdentifier& id) {
			return std::ranges::find(projection->usable_photo_ids, id)
				   != projection->usable_photo_ids.end();
		};
		const auto usable = is_usable(*selected);
		PhotoCarouselSlide slide{.state = PreviewImageVisualState::Broken,
								 .index = index,
								 .count = ids.size()};
		if (usable) {
			const auto preview =
				load_internal_preview_image(*selected, detail_preview_size,
											ImagePreviewRequestPriority::High);
			slide.image = preview.image;
			slide.state = preview.state;
		}
		// Only the neighbours can be reached by the next swipe. Avoid
		// allocating slides or inspecting media for the rest of the album.
		const auto prefetch = [this,
							   is_usable](const core::StableIdentifier& id) {
			if (is_usable(id))
				(void)load_internal_preview_image(
					id, detail_preview_size,
					ImagePreviewRequestPriority::Normal);
		};
		if (ids.size() > 1)
			prefetch(ids[(index + 1) % ids.size()]);
		if (ids.size() > 2)
			prefetch(ids[index == 0 ? ids.size() - 1 : index - 1]);
		auto select = [this, owner](std::size_t selected_index) {
			const auto* current =
				owner_photo_projection(session.repository, owner);
			if (!current || selected_index >= current->ordered_photo_ids.size())
				return;
			route.selected_photo_owner = owner;
			route.selected_photo_id =
				current->ordered_photo_ids[selected_index];
			photo_display.displayed_photo_id.reset();
			refresh_content();
		};
		const bool failed = slide.state == PreviewImageVisualState::Broken;
		const auto height =
			ids.size() == 1 && failed
				? 92
				: std::clamp(content->viewport_height_hint() * 4 / 10, 170, 336)
					  + (ids.size() > 1 ? 54 : 0);
		auto& carousel = content->add_photo_carousel(
			std::move(slide), localization, std::move(select),
			[this, owner, selected] { open_photo_viewer(owner, selected); },
			height);
		mark_guide_target(carousel, GuideTarget::Carousel);
		carousel.setEnabled(enabled);
		if (usable && !failed) {
			auto& save = content->add_button(
				juce_text(localization.text(Message::DetailsExportPhoto)), 52,
				Icon::Export);
			save.setEnabled(enabled);
			mark_guide_target(save, GuideTarget::AlbumExport);
			save.onClick = [this, id = *selected] { request_export_photo(id); };
		}
	}
	auto& add = content->add_button(
		juce_text(localization.text(Message::PhotoAdd)), 52, Icon::Camera);
	mark_guide_target(add, GuideTarget::AddPhotos);
	add.onClick = [this, owner] { request_add_photos(owner); };
	add.setEnabled(enabled);
}

void ScreenRenderer::select_root(RootDestination destination) {
	if (select_root_handler)
		select_root_handler(destination);
}

void ScreenRenderer::open_item_detail(core::StableIdentifier item_id) {
	if (open_item_detail_handler)
		open_item_detail_handler(std::move(item_id));
}

void ScreenRenderer::open_storage_detail(
	core::StableIdentifier storage_id) {
	if (open_storage_detail_handler)
		open_storage_detail_handler(std::move(storage_id));
}

void ScreenRenderer::open_photo_viewer(
	const domain::PhotoOwner& owner,
	const std::optional<core::StableIdentifier>& requested_photo_id) {
	if (open_photo_viewer_handler)
		open_photo_viewer_handler(owner, requested_photo_id);
}

void ScreenRenderer::open_new_item_form(
	std::optional<core::StableIdentifier> storage_id, bool start_with_photos) {
	if (!open_new_item_form_handler)
		return;
	// Opening the form rebuilds the list and destroys the calling button.
	open_new_item_form_handler(std::move(storage_id));
	if (start_with_photos && route.destination == RootDestination::ItemForm
		&& item_form.mode == FormMode::Create)
		request_add_pending_item_photos();
}

void ScreenRenderer::open_existing_item_form(
	core::StableIdentifier item_id) {
	if (open_existing_item_form_handler)
		open_existing_item_form_handler(std::move(item_id));
}

void ScreenRenderer::open_new_storage_form(
	std::optional<core::StableIdentifier> parent_id) {
	if (open_new_storage_form_handler)
		open_new_storage_form_handler(std::move(parent_id));
}

void ScreenRenderer::open_existing_storage_form(
	core::StableIdentifier storage_id) {
	if (open_existing_storage_form_handler)
		open_existing_storage_form_handler(std::move(storage_id));
}

void ScreenRenderer::request_add_photos(
	const domain::PhotoOwner& owner) {
	if (request_add_photos_handler)
		request_add_photos_handler(owner);
}

void ScreenRenderer::request_add_pending_item_photos() {
	if (request_add_pending_item_photos_handler)
		request_add_pending_item_photos_handler();
}

void ScreenRenderer::request_add_pending_storage_photos() {
	if (request_add_pending_storage_photos_handler)
		request_add_pending_storage_photos_handler();
}

void ScreenRenderer::request_export_photo(
	const core::StableIdentifier& photo_id) {
	if (request_export_photo_handler)
		request_export_photo_handler(photo_id);
}

void ScreenRenderer::request_export_backup() {
	if (request_export_backup_handler)
		request_export_backup_handler();
}

void ScreenRenderer::request_export_diagnostic_archive() {
	if (request_export_diagnostic_archive_handler)
		request_export_diagnostic_archive_handler();
}

void ScreenRenderer::request_import_backup() {
	if (request_import_backup_handler)
		request_import_backup_handler();
}

void ScreenRenderer::retry_normal_startup() {
	if (retry_normal_startup_handler)
		retry_normal_startup_handler();
}

void ScreenRenderer::confirm_staged_backup_import() {
	if (confirm_staged_backup_import_handler)
		confirm_staged_backup_import_handler();
}

void ScreenRenderer::cleanup_item_pending_photos() {
	if (cleanup_item_pending_photos_handler)
		cleanup_item_pending_photos_handler();
}

void ScreenRenderer::cleanup_storage_pending_photos() {
	if (cleanup_storage_pending_photos_handler)
		cleanup_storage_pending_photos_handler();
}

void ScreenRenderer::remove_item_pending_photo(
	std::size_t pending_photo_index) {
	if (remove_item_pending_photo_handler)
		remove_item_pending_photo_handler(pending_photo_index);
}

void ScreenRenderer::remove_storage_pending_photo(
	std::size_t pending_photo_index) {
	if (remove_storage_pending_photo_handler)
		remove_storage_pending_photo_handler(pending_photo_index);
}

void ScreenRenderer::set_item_pending_photo_as_main(
	std::size_t pending_photo_index) {
	if (set_item_pending_photo_as_main_handler)
		set_item_pending_photo_as_main_handler(pending_photo_index);
}

void ScreenRenderer::set_storage_pending_photo_as_main(
	std::size_t pending_photo_index) {
	if (set_storage_pending_photo_as_main_handler)
		set_storage_pending_photo_as_main_handler(pending_photo_index);
}

void ScreenRenderer::request_delete_photo(
	const core::StableIdentifier& photo_id) {
	if (request_delete_photo_handler)
		request_delete_photo_handler(photo_id);
}

void ScreenRenderer::confirm_delete_photo(
	const core::StableIdentifier& photo_id) {
	if (confirm_delete_photo_handler)
		confirm_delete_photo_handler(photo_id);
}

void ScreenRenderer::cancel_delete_photo() {
	if (cancel_delete_photo_handler)
		cancel_delete_photo_handler();
}

void ScreenRenderer::show_catalog_storages() {
	if (show_catalog_storages_handler)
		show_catalog_storages_handler();
}

void ScreenRenderer::reset_search() {
	if (reset_search_handler)
		reset_search_handler();
}

void ScreenRenderer::request_set_main_photo(const core::StableIdentifier& id) {
	if (request_set_main_photo_handler)
		request_set_main_photo_handler(id);
}

void ScreenRenderer::refresh_all() {
	if (refresh_all_handler)
		refresh_all_handler();
}

void ScreenRenderer::refresh_content() {
	if (refresh_content_handler)
		refresh_content_handler();
}
}	 // namespace shuba::ui
