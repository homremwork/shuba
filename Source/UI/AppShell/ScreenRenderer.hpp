#pragma once

#include "Catalog/PhotoExport.hpp"
#include "Core/Clock.hpp"
#include "Core/Identifier.hpp"
#include "Platform/PlatformServices.hpp"
#include "UI/AppShell/FormEditors.hpp"
#include "UI/AppShell/OperationRunner.hpp"
#include "UI/AppShell/State.hpp"
#include "UI/Session/CatalogSessionState.hpp"
#include "UI/Session/EntityEditTypes.hpp"
#include "UI/Session/ImagePreviewSession.hpp"
#include "UI/View/Primitives/Forms.hpp"
#include "UI/View/Primitives/Previews.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace shuba::localization {
class Localization;
}

namespace shuba::ui {
class ContentComponent;

enum class ItemDetailActionKind : std::uint8_t {
	EditItem,
	OpenStorage,
};

struct ItemDetailAction final {
	ItemDetailActionKind kind{ItemDetailActionKind::EditItem};
	std::optional<core::StableIdentifier> destination_id;

	friend bool operator==(const ItemDetailAction&,
						   const ItemDetailAction&) = default;
};

[[nodiscard]] std::vector<ItemDetailAction> item_detail_actions(
	const persistence::ItemEnvelope& item,
	const catalog::ItemProjection& projection,
	const catalog::CatalogRepositoryState& repository);

inline constexpr ImagePreviewSize list_preview_target_size{.max_width  = 96U,
														   .max_height = 96U};
inline constexpr ImagePreviewSize compact_storage_preview_target_size{
	.max_width = 128U, .max_height = 128U};
inline constexpr ImagePreviewSize detail_preview_size{.max_width  = 640U,
													  .max_height = 420U};

class ScreenRenderer final {
public:
	struct Queries final {
		std::function<std::string()> catalog_query;
		std::function<std::string()> storage_query;
	};

	struct Actions final {
		std::function<void(RootDestination)> select_root;
		std::function<void()> show_guides;
		std::function<void()> continue_editing;
		std::function<void()> discard_changes;
		std::function<void(core::StableIdentifier)> open_item_detail;
		std::function<void(core::StableIdentifier)> open_storage_detail;
		std::function<void(const domain::PhotoOwner&,
						   const std::optional<core::StableIdentifier>&)>
			open_report_record;
		std::function<void(const domain::PhotoOwner&,
						   const std::optional<core::StableIdentifier>&)>
			open_photo_viewer;
		std::function<void(std::optional<core::StableIdentifier>)>
			open_new_item_form;
		std::function<void(core::StableIdentifier)> open_existing_item_form;
		std::function<void(std::optional<core::StableIdentifier>)>
			open_new_storage_form;
		std::function<void(core::StableIdentifier)> open_existing_storage_form;
		std::function<void(const domain::PhotoOwner&)> request_add_photos;
		std::function<void()> request_add_pending_item_photos;
		std::function<void()> request_add_pending_storage_photos;
		std::function<void(const core::StableIdentifier&)> request_export_photo;
		std::function<void()> request_export_backup;
		std::function<void()> request_export_diagnostic_archive;
		std::function<void()> request_import_backup;
		std::function<void()> retry_normal_startup;
		std::function<void()> confirm_staged_backup_import;
		std::function<void()> discard_staged_backup_import;
		std::function<void(std::optional<std::size_t>)> request_local_catalog;
		std::function<void()> cleanup_item_pending_photos;
		std::function<void()> cleanup_storage_pending_photos;
		std::function<void(std::size_t)> remove_item_pending_photo;
		std::function<void(std::size_t)> remove_storage_pending_photo;
		std::function<void(std::size_t)> set_item_pending_photo_as_main;
		std::function<void(std::size_t)> set_storage_pending_photo_as_main;
		std::function<void(const core::StableIdentifier&)> request_delete_photo;
		std::function<void(const core::StableIdentifier&)> confirm_delete_photo;
		std::function<void()> cancel_delete_photo;
		std::function<void()> show_catalog_storages;
		std::function<void()> reset_search;
		std::function<void(const core::StableIdentifier&)>
			request_set_main_photo;
		std::function<void(core::StableIdentifier, ImagePreviewSize,
						   ImagePreviewRequestPriority)>
			request_internal_preview;
		std::function<void(PendingPhotoSource, ImagePreviewSize,
						   ImagePreviewRequestPriority)>
			request_staged_preview;
		std::function<std::optional<juce::String>(
			const ImagePreviewRequestIdentity&)>
			preview_failure_message;
		std::function<void(core::StableIdentifier)> request_photo_display;
		std::function<void()> refresh_all;
		std::function<void()> refresh_content;
	};

	struct Dependencies final {
		CatalogSessionState& session;
		RouteState& route;
		CatalogFilterState& catalog_filter_state;
		ItemFormState& item_form;
		StorageFormState& storage_form;
		FeedbackState& feedback;
		BackupState& backup;
		PhotoDisplayState& photo_display;
		ImagePreviewCache& preview_cache;
		OperationState& shell_operation_state;
		localization::Localization& localization;
		// Aggregate initialization requires this reference.
		// cppcheck-suppress uninitMemberVarNoCtor
		ContentComponent& content;
		FormEditors& editors;
		Queries queries;
		Actions actions;
	};

	explicit ScreenRenderer(Dependencies dependencies);

	[[nodiscard]] juce::String screen_title() const;
	void build_screen();
	void build_catalog_content();
	void build_filter_panel();
	void build_storages_content();
	void build_item_detail_content();
	void build_storage_detail_content();
	void build_item_form_content();
	void build_storage_form_content();
	void build_photo_viewer_content();
	void build_backup_recovery_content();
	void build_add_content();
	void build_more_content();
	void build_settings_content();

private:
	void build_storage_filter_panel();
	void add_classification_filters(bool storages);
	void add_photo_filter(catalog::SearchPhotoPresenceFilter& current);
	void add_archive_filter(bool& include_archived);
	void add_active_filters(bool storages);
	struct PreviewCardBuildResult final {
		PreviewCardContent content;
	};
	[[nodiscard]] std::string catalog_query() const;
	[[nodiscard]] std::string storage_query() const;
	[[nodiscard]] PreviewCardBuildResult build_item_result_preview_card(
		const catalog::SearchResult& result,
		ImagePreviewRequestPriority preview_priority);
	[[nodiscard]] PreviewCardBuildResult build_storage_result_preview_card(
		const catalog::SearchResult& result,
		ImagePreviewRequestPriority preview_priority);
	[[nodiscard]] CompactStorageCardContent build_storage_result_compact_card(
		const catalog::SearchResult& result,
		ImagePreviewRequestPriority preview_priority);
	[[nodiscard]] PreviewCardBuildResult build_storage_preview_card(
		const persistence::StorageEnvelope& storage,
		const catalog::StorageProjection& projection,
		ImagePreviewRequestPriority preview_priority);
	[[nodiscard]] CompactStorageCardContent build_storage_compact_card(
		const persistence::StorageEnvelope& storage,
		const catalog::StorageProjection& projection,
		ImagePreviewRequestPriority preview_priority);
	void apply_representative_preview(
		const catalog::SearchResult& result,
		ImagePreviewRequestPriority preview_priority,
		PreviewCardBuildResult& card);
	void apply_representative_preview(
		const catalog::SearchResult& result,
		ImagePreviewRequestPriority preview_priority,
		CompactStorageCardContent& card);
	void apply_representative_preview(
		catalog::PhotoPresenceState photo_presence,
		const std::optional<core::StableIdentifier>& representative_photo_id,
		const std::optional<core::StableIdentifier>&
			representative_usable_photo_id,
		ImagePreviewRequestPriority preview_priority,
		PreviewCardBuildResult& card);
	void apply_representative_preview(
		catalog::PhotoPresenceState photo_presence,
		const std::optional<core::StableIdentifier>& representative_photo_id,
		const std::optional<core::StableIdentifier>&
			representative_usable_photo_id,
		ImagePreviewRequestPriority preview_priority,
		CompactStorageCardContent& card);
	[[nodiscard]] ImagePreviewRenderState load_internal_preview_image(
		const core::StableIdentifier& photo_id, ImagePreviewSize target_size,
		ImagePreviewRequestPriority priority);
	[[nodiscard]] ImagePreviewRenderState load_staged_preview_image(
		const PendingPhotoSource& source, ImagePreviewSize target_size,
		ImagePreviewRequestPriority priority);
	void add_item_results(juce::String title,
						  std::span<const catalog::SearchResult> results,
						  catalog::SearchOrder& order, ResultListState& list,
						  std::size_t preview_candidate_count);
	void add_storage_contents(const catalog::StorageProjection& projection);
	void add_storage_link(const core::StableIdentifier& storage_id);
	void add_list_heading(juce::String title, std::size_t count,
						  catalog::SearchOrder& order, ResultListState& list);
	void add_more_results(std::size_t count, ResultListState& list);
	void add_empty_results(bool storages, bool new_catalog);
	void add_identity_fields(domain::PhotoOwnerType owner);
	void add_storage_selector(domain::PhotoOwnerType owner);
	void add_tag_fields(domain::PhotoOwnerType owner);
	void add_listing_and_finance_fields();
	void add_photo_feedback();
	void build_discard_review();
	void add_photo_management_deck(
		std::optional<domain::PhotoOwner> owner,
		std::span<const PendingPhotoSource> pending_sources,
		ManagedPhotoDeckState& deck_state,
		std::function<void()> add_staged_handler,
		std::function<void()> clear_staged_handler,
		std::function<void(std::size_t)> remove_staged_handler,
		std::function<void(std::size_t)> set_main_staged_handler);
	void add_owner_photos(const domain::PhotoOwner& owner);
	[[nodiscard]] std::optional<core::StableIdentifier>
	selected_photo_id_for_owner(const domain::PhotoOwner& owner) const;
	void select_root(RootDestination destination);
	void open_item_detail(core::StableIdentifier item_id);
	void open_storage_detail(core::StableIdentifier storage_id);
	void open_photo_viewer(
		const domain::PhotoOwner& owner,
		const std::optional<core::StableIdentifier>& requested_photo_id);
	void open_new_item_form(std::optional<core::StableIdentifier> storage_id,
							bool start_with_photos = false);
	void open_existing_item_form(core::StableIdentifier item_id);
	void open_new_storage_form(std::optional<core::StableIdentifier> parent_id);
	void open_existing_storage_form(core::StableIdentifier storage_id);
	void request_add_photos(const domain::PhotoOwner& owner);
	void request_add_pending_item_photos();
	void request_add_pending_storage_photos();
	void request_export_photo(const core::StableIdentifier& photo_id);
	void request_export_backup();
	void request_export_diagnostic_archive();
	void request_import_backup();
	void retry_normal_startup();
	void add_backup_details();
	void add_recovery_records();
	void build_backup_review();
	void build_local_catalogs();
	void confirm_staged_backup_import();
	void cleanup_item_pending_photos();
	void cleanup_storage_pending_photos();
	void remove_item_pending_photo(std::size_t pending_photo_index);
	void remove_storage_pending_photo(std::size_t pending_photo_index);
	void set_item_pending_photo_as_main(std::size_t pending_photo_index);
	void set_storage_pending_photo_as_main(std::size_t pending_photo_index);
	void request_delete_photo(const core::StableIdentifier& photo_id);
	void confirm_delete_photo(const core::StableIdentifier& photo_id);
	void cancel_delete_photo();
	void show_catalog_storages();
	void reset_search();
	void request_set_main_photo(
		const core::StableIdentifier& selected_photo_id);
	void refresh_all();
	void refresh_content();

	CatalogSessionState& session;
	RouteState& route;
	CatalogFilterState& catalog_filter_state;
	ItemFormState& item_form;
	StorageFormState& storage_form;
	FeedbackState& feedback;
	BackupState& backup;
	PhotoDisplayState& photo_display;
	ImagePreviewCache& preview_cache;
	OperationState& shell_operation_state;
	localization::Localization& localization;
	ContentComponent* content{};
	FormEditors& editors;
	std::function<std::string()> catalog_query_provider;
	std::function<std::string()> storage_query_provider;
	std::function<void(RootDestination)> select_root_handler;
	std::function<void()> show_guides_handler;
	std::function<void()> continue_editing_handler;
	std::function<void()> discard_changes_handler;
	std::function<void(core::StableIdentifier)> open_item_detail_handler;
	std::function<void(core::StableIdentifier)> open_storage_detail_handler;
	std::function<void(const domain::PhotoOwner&,
					   const std::optional<core::StableIdentifier>&)>
		open_report_record_handler;
	std::function<void(const domain::PhotoOwner&,
					   const std::optional<core::StableIdentifier>&)>
		open_photo_viewer_handler;
	std::function<void(std::optional<core::StableIdentifier>)>
		open_new_item_form_handler;
	std::function<void(core::StableIdentifier)> open_existing_item_form_handler;
	std::function<void(std::optional<core::StableIdentifier>)>
		open_new_storage_form_handler;
	std::function<void(core::StableIdentifier)>
		open_existing_storage_form_handler;
	std::function<void(const domain::PhotoOwner&)> request_add_photos_handler;
	std::function<void()> request_add_pending_item_photos_handler;
	std::function<void()> request_add_pending_storage_photos_handler;
	std::function<void(const core::StableIdentifier&)>
		request_export_photo_handler;
	std::function<void()> request_export_backup_handler;
	std::function<void()> request_export_diagnostic_archive_handler;
	std::function<void()> request_import_backup_handler;
	std::function<void()> retry_normal_startup_handler;
	std::function<void()> confirm_staged_backup_import_handler;
	std::function<void()> discard_staged_backup_import_handler;
	std::function<void(std::optional<std::size_t>)>
		request_local_catalog_handler;
	std::function<void()> cleanup_item_pending_photos_handler;
	std::function<void()> cleanup_storage_pending_photos_handler;
	std::function<void(std::size_t)> remove_item_pending_photo_handler;
	std::function<void(std::size_t)> remove_storage_pending_photo_handler;
	std::function<void(std::size_t)> set_item_pending_photo_as_main_handler;
	std::function<void(std::size_t)> set_storage_pending_photo_as_main_handler;
	std::function<void(const core::StableIdentifier&)>
		request_delete_photo_handler;
	std::function<void(const core::StableIdentifier&)>
		confirm_delete_photo_handler;
	std::function<void()> cancel_delete_photo_handler;
	std::function<void()> show_catalog_storages_handler;
	std::function<void()> reset_search_handler;
	std::function<void(const core::StableIdentifier&)>
		request_set_main_photo_handler;
	std::function<void(core::StableIdentifier, ImagePreviewSize,
					   ImagePreviewRequestPriority)>
		request_internal_preview_handler;
	std::function<void(PendingPhotoSource, ImagePreviewSize,
					   ImagePreviewRequestPriority)>
		request_staged_preview_handler;
	std::function<std::optional<juce::String>(
		const ImagePreviewRequestIdentity&)>
		preview_failure_message_handler;
	std::function<void(core::StableIdentifier)> request_photo_display_handler;
	std::function<void()> refresh_all_handler;
	std::function<void()> refresh_content_handler;
};
}	 // namespace shuba::ui
