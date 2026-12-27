#include "Localization/Facade.hpp"
#include "UI/AppShell/ScreenRenderer.hpp"
#include "UI/AppShell/ContentComponent.hpp"
#include "UI/View/ScreenText.hpp"

#include <algorithm>
#include <cstddef>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace shuba::ui {
namespace {
constexpr int preview_result_row_height		   = 94;
[[nodiscard]] ImagePreviewRequestPriority list_preview_priority(
	std::size_t preview_candidate_index) noexcept {
	return preview_candidate_index < 8U ? ImagePreviewRequestPriority::Normal
										: ImagePreviewRequestPriority::Low;
}

}	 // namespace

void ScreenRenderer::add_list_heading(juce::String title, std::size_t count,
									  catalog::SearchOrder& order,
									  ResultListState& list) {
	using catalog::SearchOrder;
	using localization::MessageId;
	const auto sort_label = [](SearchOrder value) {
		switch (value) {
			case SearchOrder::BestMatch:
				return MessageId::CatalogSortSuggested;
			case SearchOrder::Name:
				return MessageId::CatalogSortName;
			case SearchOrder::RecentlyUpdated:
				return MessageId::CatalogSortRecent;
			case SearchOrder::OldestUpdated:
				return MessageId::CatalogSortOldest;
		}
		return MessageId::CatalogSortSuggested;
	};

	const auto label = order == SearchOrder::BestMatch
						   ? MessageId::CatalogSortTitle
						   : sort_label(order);
	content->add_heading(
		{.title	  = std::move(title),
		 .count	  = juce::String(static_cast<juce::int64>(count)),
		 .action  = juce_text(localization.text(label)),
		 .icon	  = list.sort_expanded ? Icon::Up : Icon::Sort,
		 .handler = [this, &list] {
		list.sort_expanded = !list.sort_expanded;
		refresh_content();
	}});
	content->mark_last_row(GuideTarget::Sort);
	if (!list.sort_expanded)
		return;

	std::vector<ChipGridComponent::Action> actions;
	for (const auto option :
		 {SearchOrder::BestMatch, SearchOrder::Name,
		  SearchOrder::RecentlyUpdated, SearchOrder::OldestUpdated}) {
		actions.push_back(
			{.label	   = juce_text(localization.text(sort_label(option))),
			 .selected = option == order,
			 .handler  = [this, &list, &order, option] {
			 order = option;
			 list  = {};
			 refresh_content();
		}});
	}
	content->add_chip_grid({}, std::move(actions), 2,
						   ChipGridComponent::preferred_height(4, 2, false));
}

void ScreenRenderer::add_more_results(std::size_t count,
									  ResultListState& list) {
	if (count <= list.visible)
		return;
	auto& more = content->add_button(
		juce_text(localization.text(localization::MessageId::CatalogShowMore)),
		52, Icon::Down);
	more.onClick = [this, &list] {
		list.visible += ResultListState::page_size;
		refresh_content();
	};
}

void ScreenRenderer::add_empty_results(bool storages, bool new_catalog) {
	using localization::MessageId;
	if (!new_catalog) {
		if (!storages && catalog::normalize_search_text(catalog_query()).empty()
			&& !has_catalog_filters(catalog_filter_state.applied)) {
			content->add_empty_state(
				Icon::Archive,
				juce_text(localization.text(MessageId::CatalogAllArchived)),
				juce_text(
					localization.text(MessageId::CatalogAllArchivedHint)));
			auto& archive = content->add_button(
				juce_text(localization.text(MessageId::CatalogIncludeArchived)),
				56, Icon::Archive);
			archive.onClick = [this] {
				catalog_filter_state.applied.include_archived = true;
				catalog_filter_state.draft = catalog_filter_state.applied;
				refresh_all();
			};
			return;
		}
		content->add_empty_state(
			Icon::Search,
			juce_text(localization.text(MessageId::CatalogNoMatches)),
			juce_text(localization.text(MessageId::CatalogNoMatchesHint)));
		auto& reset = content->add_button(
			juce_text(localization.text(MessageId::CatalogResetSearch)), 56,
			Icon::Close);
		reset.onClick = [this] { reset_search(); };
		return;
	}
	content->add_empty_state(
		storages ? Icon::Storage : Icon::Item,
		juce_text(localization.text(storages ? MessageId::StoragesNewTitle
											 : MessageId::CatalogNewTitle)),
		juce_text(localization.text(storages ? MessageId::StoragesNewHint
											 : MessageId::CatalogNewHint)));
	if (!storages) {
		auto& add_item = content->add_button(
			juce_text(localization.text(MessageId::TitleAddItem)), 60,
			Icon::Item);
		add_item.onClick = [this] { open_new_item_form(std::nullopt); };
		add_item.setEnabled(!shell_operation_state.active());
	}
	auto& add_storage = content->add_button(
		juce_text(localization.text(MessageId::TitleAddStorage)), 60,
		Icon::Storage);
	add_storage.onClick = [this] { open_new_storage_form(std::nullopt); };
	add_storage.setEnabled(!shell_operation_state.active());
}

void ScreenRenderer::build_catalog_content() {
	using localization::MessageId;
	if (catalog_filter_state.panel_visible) {
		build_filter_panel();
		return;
	}
	if (session.degraded() || session.previous_catalog_restored()) {
		auto& review = content->add_button(
			juce_text(localization.text(session.previous_catalog_restored()
											? MessageId::RecoveryInterruptedLink
											: MessageId::CatalogReviewIssues)),
			48, Icon::Warning);
		mark_guide_target(review, GuideTarget::Warning);
		review.onClick = [this] {
			select_root(RootDestination::BackupRecovery);
		};
	}
	const auto& applied = catalog_filter_state.applied;
	auto& list			= catalog_filter_state.catalog_list;
	if (has_catalog_filters(applied)) {
		auto& filters =
			content->add_button(juce_text(active_filter_summary(
									applied, session.repository, localization)),
								58, Icon::Filters);
		filters.onClick = [this] {
			catalog_filter_state.draft		   = catalog_filter_state.applied;
			catalog_filter_state.panel_visible = true;
			catalog_filter_state.reset_choice_searches();
			refresh_all();
		};
	}
	const auto results = catalog::search_catalog(
		session.search_index, catalog_query(), applied,
		{.include_storage_results_for_empty_query = true,
		 .order = catalog_filter_state.order});
	if (results.total_count == 0U) {
		add_empty_results(false, session.repository.items.empty()
									 && session.repository.storages.empty());
		return;
	}

	std::size_t preview_candidate_count{};
	if (!results.storage_results.empty()) {
		const auto count = results.storage_results.size();
		content->add_heading(
			{.title = juce_text(
				 localization.text(MessageId::CatalogHeadingStorages)),
			 .count	  = juce::String(static_cast<juce::int64>(count)),
			 .action  = juce_text(localization.text(MessageId::CatalogViewAll)),
			 .icon	  = Icon::Storage,
			 .handler = [this] { show_catalog_storages(); }});
		std::vector<CompactStorageCardContent> storage_cards;
		// The full list is accessible through View all, including the current
		// query.
		const std::size_t strip_count = std::min<std::size_t>(count, 12U);
		storage_cards.reserve(strip_count);
		for (const auto& result :
			 std::span(results.storage_results).first(strip_count)) {
			const auto priority =
				list_preview_priority(preview_candidate_count);
			if (result.representative_usable_photo_id)
				++preview_candidate_count;
			auto card = build_storage_result_compact_card(result, priority);
			card.on_activate = [this, id = result.record_id] {
				open_storage_detail(id);
			};
			storage_cards.push_back(std::move(card));
		}
		content->add_compact_storage_strip(
			std::move(storage_cards), localization,
			CompactStorageStripComponent::preferred_height());
	}

	add_item_results(
		juce_text(localization.text(MessageId::CatalogHeadingItems)),
		results.item_results, catalog_filter_state.order, list,
		preview_candidate_count);
}

void ScreenRenderer::add_item_results(
	juce::String title, std::span<const catalog::SearchResult> results,
	catalog::SearchOrder& order, ResultListState& list,
	std::size_t preview_candidate_count) {
	const auto count = results.size();
	if (count == 0)
		return;
	add_list_heading(std::move(title), count, order, list);
	for (const auto& result : results.first(std::min(count, list.visible))) {
		const auto priority = list_preview_priority(preview_candidate_count);
		if (result.representative_usable_photo_id)
			++preview_candidate_count;
		auto card	 = build_item_result_preview_card(result, priority);
		auto& button = content->add_preview_card(
			std::move(card.content), localization, preview_result_row_height);
		mark_guide_target(button, GuideTarget::Record);
		button.onClick = [this, id = result.record_id] {
			open_item_detail(id);
		};
	}
	add_more_results(count, list);
}

void ScreenRenderer::build_filter_panel() {
	const std::vector<std::string> categories =
		distinct_categories(session.search_index);
	if (categories.empty()) {
		content->add_label(
			juce_text(localization.text(
				localization::MessageId::CatalogCategoriesEmpty)),
			34, panel_colour());
	} else {
		std::vector<ChipGridComponent::Action> category_actions;
		category_actions.reserve(categories.size());
		for (const std::string& category : categories) {
			category_actions.push_back(ChipGridComponent::Action{
				.label	  = juce_text(category),
				.selected = contains_string(
					catalog_filter_state.draft.categories, category),
				.enabled = true,
				.handler = [this, category] {
				toggle_string(catalog_filter_state.draft.categories, category);
				refresh_all();
			}});
		}
		content->add_choices(
			catalog_filter_state.category_choices, localization,
			juce_text(
				localization.text(localization::MessageId::CatalogCategories)),
			std::move(category_actions), 2);
		content->mark_last_row(GuideTarget::Categories);
	}

	std::vector<ChipGridComponent::Action> status_actions;
	for (domain::ItemStatus status :
		 {domain::ItemStatus::Draft, domain::ItemStatus::Planned,
		  domain::ItemStatus::Listed, domain::ItemStatus::Sold,
		  domain::ItemStatus::Archived}) {
		status_actions.push_back(ChipGridComponent::Action{
			.label = juce_text(localization.item_status_label(status)),
			.selected =
				contains_status(catalog_filter_state.draft.statuses, status),
			.enabled = true,
			.handler = [this, status] {
			toggle_status(catalog_filter_state.draft.statuses, status);
			if (!catalog_filter_state.draft.statuses.empty())
				catalog_filter_state.draft.include_archived = false;
			refresh_all();
		}});
	}
	content->add_chip_grid(
		juce_text(localization.text(localization::MessageId::CatalogStatus)),
		std::move(status_actions), 2,
		ChipGridComponent::preferred_height(5, 2));
	content->mark_last_row(GuideTarget::Statuses);

	std::vector<ChipGridComponent::Action> storage_actions;
	storage_actions.reserve(session.search_index.storages.size() + 2U);
	storage_actions.push_back(ChipGridComponent::Action{
		.label = juce_text(
			localization.text(localization::MessageId::CatalogStorageAny)),
		.selected = !catalog_filter_state.draft.storage_id.has_value()
					&& !catalog_filter_state.draft.storage_unassigned_only,
		.enabled  = true,
		.handler  = [this] {
		catalog_filter_state.draft.storage_id.reset();
		catalog_filter_state.draft.storage_unassigned_only = false;
		refresh_all();
	}});
	storage_actions.push_back(ChipGridComponent::Action{
		.label	  = juce_text(localization.text(
			localization::MessageId::CatalogStorageUnassigned)),
		.selected = catalog_filter_state.draft.storage_unassigned_only,
		.enabled  = true,
		.handler  = [this] {
		catalog_filter_state.draft.storage_id.reset();
		catalog_filter_state.draft.storage_unassigned_only = true;
		refresh_all();
	}});
	for (const catalog::StorageSearchDocument& storage :
		 session.search_index.storages) {
		const core::StableIdentifier storage_id = storage.projection.id;
		storage_actions.push_back(ChipGridComponent::Action{
			.label = storage_path(session.repository, storage_id, localization),
			.selected = catalog_filter_state.draft.storage_id.has_value()
						&& *catalog_filter_state.draft.storage_id == storage_id,
			.enabled = true,
			.handler = [this, storage_id] {
			catalog_filter_state.draft.storage_id			   = storage_id;
			catalog_filter_state.draft.storage_unassigned_only = false;
			catalog_filter_state.draft.include_nested_storage  = true;
			refresh_all();
		}});
	}
	content->add_choices(
		catalog_filter_state.storage_choices, localization,
		juce_text(localization.text(localization::MessageId::CatalogStorage)),
		std::move(storage_actions), 1);
	content->mark_last_row(GuideTarget::FilterStorage);

	if (catalog_filter_state.draft.storage_id) {
		auto& nested = content->add_toggle(
			juce_text(localization.text(
				localization::MessageId::CatalogNestedContents)),
			catalog_filter_state.draft.include_nested_storage, 50);
		nested.onClick = [this] {
			catalog_filter_state.draft.include_nested_storage =
				!catalog_filter_state.draft.include_nested_storage;
			refresh_all();
		};
	}

	std::vector<ChipGridComponent::Action> photo_actions;
	for (catalog::SearchPhotoPresenceFilter filter :
		 {catalog::SearchPhotoPresenceFilter::Any,
		  catalog::SearchPhotoPresenceFilter::HasPhotos,
		  catalog::SearchPhotoPresenceFilter::NoPhotos,
		  catalog::SearchPhotoPresenceFilter::BrokenPhotos}) {
		photo_actions.push_back(ChipGridComponent::Action{
			.label	  = juce_text(localization.photo_filter_label(filter)),
			.selected = catalog_filter_state.draft.photo_presence == filter,
			.enabled  = true,
			.handler  = [this, filter] {
			catalog_filter_state.draft.photo_presence = filter;
			refresh_all();
		}});
	}
	content->add_chip_grid(
		juce_text(
			localization.text(localization::MessageId::CatalogPhotoPresence)),
		std::move(photo_actions), 2, ChipGridComponent::preferred_height(4, 2));
	content->mark_last_row(GuideTarget::PhotoFilter);

	if (!catalog_filter_state.draft.statuses.empty())
		return;
	auto& archived = content->add_toggle(
		juce_text(
			localization.text(localization::MessageId::CatalogIncludeArchived)),
		catalog_filter_state.draft.include_archived, 50);
	mark_guide_target(archived, GuideTarget::Archived);
	archived.onClick = [this] {
		catalog_filter_state.draft.include_archived =
			!catalog_filter_state.draft.include_archived;
		refresh_all();
	};
}
}	 // namespace shuba::ui
