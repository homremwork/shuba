#include "Localization/Facade.hpp"
#include "UI/AppShell/ScreenRenderer.hpp"
#include "UI/AppShell/ContentComponent.hpp"
#include "UI/View/ScreenText.hpp"

#include <algorithm>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace shuba::ui {
namespace {
constexpr int preview_result_row_height = 94;

[[nodiscard]] ImagePreviewRequestPriority list_preview_priority(
	std::size_t preview_candidate_index) noexcept {
	return preview_candidate_index < 8U ? ImagePreviewRequestPriority::Normal
										: ImagePreviewRequestPriority::Low;
}
}	 // namespace

std::vector<ItemDetailAction> item_detail_actions(
	const persistence::ItemEnvelope& item,
	const catalog::ItemProjection& projection,
	const catalog::CatalogRepositoryState& repository) {
	std::vector<ItemDetailAction> actions{
		ItemDetailAction{.kind			 = ItemDetailActionKind::EditItem,
						 .destination_id = item.record.id}};
	if (!item.record.storage_id || projection.broken_storage_reference)
		return actions;

	const persistence::StorageEnvelope* storage =
		catalog::find_storage_envelope(repository, *item.record.storage_id);
	if (storage != nullptr) {
		actions.push_back(
			ItemDetailAction{.kind = ItemDetailActionKind::OpenStorage,
							 .destination_id = storage->record.id});
	}
	return actions;
}

void ScreenRenderer::build_storage_filter_panel() {
	using localization::MessageId;
	auto& draft = catalog_filter_state.storage_draft;
	add_classification_filters(true);
	std::vector<ChipGridComponent::Action> parents;
	const auto add_parent =
		[this, &draft, &parents](
			juce::String label,
			std::optional<core::StableIdentifier> parent = {},
			bool top_level								 = false) {
		parents.push_back({.label	 = std::move(label),
						   .selected = draft.root_only == top_level
									   && draft.parent_storage_id == parent,
						   .handler = [this, &draft, parent, top_level] {
			draft.root_only			= top_level;
			draft.parent_storage_id = parent;
			refresh_all();
		}});
	};
	add_parent(juce_text(localization.text(MessageId::CatalogStorageAny)));
	add_parent(juce_text(localization.text(MessageId::CatalogRootOnly)), {},
			   true);
	for (const auto& storage : session.search_index.storages) {
		const auto& projection = storage.projection;
		if (projection.direct_child_count == 0
			&& draft.parent_storage_id != projection.id)
			continue;
		add_parent(
			storage_path(session.repository, projection.id, localization),
			projection.id);
	}
	content->add_choices(
		catalog_filter_state.storage_choices, localization,
		juce_text(localization.text(MessageId::StorageFilterParent)),
		std::move(parents), 1);
	content->mark_last_row(GuideTarget::StorageParents);
	add_photo_filter(draft.photo_presence);
	add_archive_filter(draft.include_archived);
}

void ScreenRenderer::build_storages_content() {
	using localization::MessageId;
	if (catalog_filter_state.panel_visible) {
		build_storage_filter_panel();
		return;
	}
	if (session.repository.storages.empty()) {
		add_empty_results(true, true);
		return;
	}

	auto& filters = catalog_filter_state.storage_filters;
	const auto changed = [this] {
		catalog_filter_state.storage_list = {};
		refresh_all();
	};
	content->add_chip_grid(
		{},
		{{.label	= juce_text(localization.text(MessageId::CatalogRootOnly)),
		  .selected = filters.root_only,
		  .handler =
			  [&filters, changed] {
		filters.root_only = !filters.root_only;
		filters.parent_storage_id.reset();
		changed();
	}},
		 {.label =
			  juce_text(localization.text(MessageId::CatalogIncludeArchived)),
		  .selected = filters.include_archived,
		  .handler =
			  [&filters, changed] {
		filters.include_archived = !filters.include_archived;
		changed();
	}}},
		2, ChipGridComponent::preferred_height(2, 2, false));
	content->mark_last_row(GuideTarget::StorageFilters);
	if (!filters.storage_types.empty()) {
		juce::StringArray labels;
		for (const auto& type : std::span(filters.storage_types)
									.first(std::min<std::size_t>(
										filters.storage_types.size(), 2))) {
			labels.add(juce_text(type));
		}
		auto label = labels.joinIntoString(", ");
		if (filters.storage_types.size() > 2)
			label += " +"
					 + juce::String(static_cast<juce::int64>(
						 filters.storage_types.size() - 2));
		auto& types = content->add_button(
			label, 48, Icon::Close,
			juce_text(localization.text(MessageId::StorageFilterClearTypes)));
		types.onClick = [&filters, changed] {
			filters.storage_types.clear();
			changed();
		};
	}
	if (filters.parent_storage_id) {
		auto& parent = content->add_button(
			storage_path(session.repository, *filters.parent_storage_id,
						 localization),
			48, Icon::Close,
			juce_text(localization.text(MessageId::StorageFilterClearParent)));
		parent.onClick = [&filters, changed] {
			filters.parent_storage_id.reset();
			changed();
		};
	}
	if (filters.photo_presence != catalog::SearchPhotoPresenceFilter::Any) {
		auto& clear = content->add_button(
			juce_text(localization.photo_filter_label(filters.photo_presence)),
			48, Icon::Close);
		clear.onClick = [&filters, changed] {
			filters.photo_presence = catalog::SearchPhotoPresenceFilter::Any;
			changed();
		};
	}

	auto& list		   = catalog_filter_state.storage_list;
	const auto results = catalog::search_storages(session.search_index,
												  storage_query(), filters);
	const auto count   = results.storage_results.size();
	if (count == 0U) {
		add_empty_results(true, false);
		return;
	}
	add_list_heading(
		juce_text(localization.text(MessageId::CatalogHeadingStorages)), count,
		filters.order, list);
	std::size_t preview_candidate_count{};
	for (const auto& result : std::span(results.storage_results)
								  .first(std::min(count, list.visible))) {
		const auto priority = list_preview_priority(preview_candidate_count);
		if (result.representative_usable_photo_id)
			++preview_candidate_count;
		auto card	 = build_storage_result_preview_card(result, priority);
		auto& button = content->add_preview_card(
			std::move(card.content), localization, preview_result_row_height);
		mark_guide_target(button, GuideTarget::Record);
		button.onClick = [this, id = result.record_id] {
			open_storage_detail(id);
		};
	}
	add_more_results(count, list);
}

namespace {
using Message = localization::MessageId;

void add_tags_and_notes(ContentComponent& content,
						const localization::Localization& localization,
						std::span<const domain::TagRow> tags,
						const std::string& notes) {
	if (!tags.empty()) {
		content.add_heading(
			{.title = juce_text(localization.text(Message::FormsTagsTitle)),
			 .count = juce::String(static_cast<juce::int64>(tags.size()))});
		std::vector<Property> properties;
		properties.reserve(tags.size());
		for (const auto& tag : tags)
			properties.push_back({juce_text(tag.key), juce_text(tag.value)});
		content.add_properties(std::move(properties));
	}
	if (!notes.empty()) {
		content.add_heading(
			{.title = juce_text(localization.text(Message::FormsNotes))});
		content.add_label(juce_text(notes), 44);
	}
}

void add_listing_and_finance(ContentComponent& content,
							 const localization::Localization& localization,
							 const domain::ItemRecord& item) {
	const auto& listing		= item.listing;
	const auto& acquisition = item.acquisition;
	const auto& finance		= item.finance;
	const auto text			= [&](Message message) {
		return juce_text(localization.text(message));
	};
	std::vector<Property> rows;
	const auto add = [&](Message label, std::string_view value,
						 bool highlight = false) {
		if (!value.empty())
			rows.push_back({text(label), juce_text(value), highlight});
	};
	const auto money = [&](Message label,
						   const std::optional<domain::MoneyAmount>& value) {
		if (value)
			add(label, money_summary(value));
	};
	if (!listing.empty()) {
		add(Message::FormsListingMarketplace, listing.marketplace);
		money(Message::FormsListingPrice, listing.price);
		if (listing.listed_on)
			add(Message::FormsListedOn, listing.listed_on->value);
		add(Message::FormsListingUrl, listing.url);
		add(Message::FormsListingNote, listing.note);
		if (!rows.empty()) {
			content.add_heading({.title = text(Message::DetailsListing)});
			content.add_properties(std::move(rows));
			rows.clear();
		}
	}
	add(Message::FormsFinanceAcquisitionSource, acquisition.source);
	if (acquisition.acquired_on)
		add(Message::FormsAcquiredOn, acquisition.acquired_on->value);
	money(Message::FormsAcquisitionCost, acquisition.cost);
	money(Message::FormsOriginalPrice, finance.original_price);
	money(Message::FormsSalePrice, finance.real_sale_price);
	money(Message::FormsExpenses, finance.expenses_total);
	if (acquisition.cost && finance.real_sale_price && finance.expenses_total) {
		const auto profit = profit_summary(acquisition, finance, localization);
		add(Message::FormsProfit, profit.value, profit.available);
	}
	if (!rows.empty()) {
		content.add_heading({.title = text(Message::DetailsFinance)});
		content.add_properties(std::move(rows));
	}
}
}	 // namespace

void ScreenRenderer::add_storage_link(
	const core::StableIdentifier& storage_id) {
	auto& link = content->add_button(
		storage_path(session.repository, storage_id, localization), 52,
		Icon::Storage);
	mark_guide_target(link, GuideTarget::StorageLink);
	link.onClick = [this, storage_id] { open_storage_detail(storage_id); };
	link.setEnabled(!shell_operation_state.active());
}

void ScreenRenderer::build_item_detail_content() {
	const auto text = [this](Message id) {
		return juce_text(localization.text(id));
	};
	if (!route.selected_item_id) {
		content->add_label(text(Message::CatalogItemNoSelection), 54,
						   panel_colour(), true);
		return;
	}
	const auto* item = catalog::find_item_envelope(session.repository,
												   *route.selected_item_id);
	const auto found = session.repository.item_projections.find(
		route.selected_item_id->value());
	if (!item || found == session.repository.item_projections.end()) {
		content->add_label(text(Message::CatalogItemMissing), 64,
						   warning_panel_colour(), true);
		return;
	}
	const auto& record	   = item->record;
	const auto& projection = found->second;
	content->add_detail_heading(
		{.name			 = juce_text(record.display_name),
		 .classification = juce_text(record.category),
		 .status = juce_text(localization.item_status_label(record.status)),
		 .status_colour = item_status_colour(record.status)});
	for (const auto& action :
		 item_detail_actions(*item, projection, session.repository)) {
		if (!action.destination_id)
			continue;
		if (action.kind == ItemDetailActionKind::EditItem) {
			auto& edit = content->add_button(
				text(Message::EntityActionEditItem), 52, Icon::Edit);
			mark_guide_target(edit, GuideTarget::Edit);
			edit.onClick = [this, id = *action.destination_id] {
				open_existing_item_form(id);
			};
			edit.setEnabled(!shell_operation_state.active());
		} else {
			add_storage_link(*action.destination_id);
		}
	}
	if (projection.broken_storage_reference)
		content->add_label(text(Message::DetailsMissingStorage), 52,
						   warning_panel_colour(), true);
	else if (!record.storage_id)
		content->add_label(text(Message::CatalogUnassigned), 44);
	add_owner_photos({.type = domain::PhotoOwnerType::Item, .id = record.id});
	add_listing_and_finance(*content, localization, record);
	add_tags_and_notes(*content, localization, record.tags, record.notes);
}

void ScreenRenderer::build_storage_detail_content() {
	const auto text = [this](Message id) {
		return juce_text(localization.text(id));
	};
	if (!route.selected_storage_id) {
		content->add_label(text(Message::CatalogStorageNoSelection), 54,
						   panel_colour(), true);
		return;
	}
	const auto* storage = catalog::find_storage_envelope(
		session.repository, *route.selected_storage_id);
	const auto found = session.repository.storage_projections.find(
		route.selected_storage_id->value());
	if (!storage || found == session.repository.storage_projections.end()) {
		content->add_label(text(Message::CatalogStorageMissing), 64,
						   warning_panel_colour(), true);
		return;
	}
	const auto& record	   = storage->record;
	const auto& projection = found->second;
	const auto enabled	   = !shell_operation_state.active();
	content->add_detail_heading(
		{.name			 = juce_text(record.display_name),
		 .classification = juce_text(record.storage_type),
		 .status		 = juce_text(
			 localization.storage_lifecycle_label(record.lifecycle_status)),
		 .status_colour = domain::is_archived(record) ? muted_text_colour()
													  : success_colour()});
	auto& edit = content->add_button(text(Message::EntityActionEditStorage), 52,
									 Icon::Edit);
	mark_guide_target(edit, GuideTarget::Edit);
	edit.setEnabled(enabled);
	edit.onClick = [this, id = record.id] { open_existing_storage_form(id); };

	if (projection.has_parent_cycle
		|| projection.parent_reference_state == domain::ReferenceState::Broken)
		content->add_label(
			text(projection.has_parent_cycle ? Message::DetailsParentCycle
											 : Message::DetailsMissingParent),
			52, warning_panel_colour(), true);
	else if (record.parent_storage_id)
		add_storage_link(*record.parent_storage_id);
	if (!record.location.empty())
		content->add_properties({{text(Message::FormsStorageLocation),
								  juce_text(record.location)}});

	add_owner_photos(
		{.type = domain::PhotoOwnerType::Storage, .id = record.id});
	auto& add_item	 = content->add_button(text(Message::CatalogStorageAddItem),
										   52, Icon::Add);
	mark_guide_target(add_item, GuideTarget::AddHere);
	add_item.onClick = [this, id = record.id] { open_new_item_form(id); };
	add_item.setEnabled(enabled);
	auto& add_storage = content->add_button(
		text(Message::CatalogStorageAddNestedStorage), 52, Icon::Storage);
	mark_guide_target(add_storage, GuideTarget::AddNested);
	add_storage.onClick = [this, id = record.id] { open_new_storage_form(id); };
	add_storage.setEnabled(enabled);

	add_storage_contents(projection);
	add_tags_and_notes(*content, localization, record.tags, record.notes);
}

void ScreenRenderer::add_storage_contents(
	const catalog::StorageProjection& projection) {
	const auto text = [this](Message id) {
		return juce_text(localization.text(id));
	};
	auto& state		  = route.storage_detail;
	const auto toggle = [this, &state](bool& value) {
		value				  = !value;
		state.children		  = {};
		state.items			  = {};
		state.expand_children = false;
		refresh_content();
	};
	content->add_chip_grid(
		{},
		{{.label	= text(Message::DetailsNested),
		  .selected = state.include_nested,
		  .handler	= [toggle, &state] { toggle(state.include_nested); }},
		 {.label	= text(Message::CatalogIncludeArchived),
		  .selected = state.include_archived,
		  .handler	= [toggle, &state] { toggle(state.include_archived); }}},
		2, ChipGridComponent::preferred_height(2, 2, false));
	content->mark_last_row(GuideTarget::Scope);

	const auto& ids = state.include_nested
						  ? projection.nested_descendant_storage_ids
						  : projection.direct_child_storage_ids;
	std::size_t preview_count{};
	std::vector<const catalog::StorageProjection*> children;
	children.reserve(ids.size());
	for (const auto& id : ids) {
		const auto found =
			session.repository.storage_projections.find(id.value());
		if (found != session.repository.storage_projections.end()
			&& id != projection.id
			&& (state.include_archived || found->second.visible_by_default))
			children.push_back(&found->second);
	}
	if (!children.empty()) {
		const auto count = children.size();
		SectionHeading heading{
			.title = text(Message::CatalogHeadingStorages),
			.count = juce::String(static_cast<juce::int64>(count))};
		if (count > 2) {
			heading.action =
				text(state.expand_children ? Message::DetailsCollapse
										   : Message::CatalogViewAll);
			heading.icon	= state.expand_children ? Icon::Up : Icon::Down;
			heading.handler = [this, &state] {
				state.expand_children = !state.expand_children;
				state.children		  = {};
				refresh_content();
			};
		}
		content->add_heading(std::move(heading));
		const auto limit =
			state.expand_children ? state.children.visible : std::size_t{12};
		std::vector<CompactStorageCardContent> cards;
		for (const auto* child :
			 std::span(children).first(std::min(count, limit))) {
			const auto* record =
				catalog::find_storage_envelope(session.repository, child->id);
			if (!record)
				continue;
			const auto priority = list_preview_priority(preview_count);
			if (child->representative_usable_photo_id)
				++preview_count;
			auto open = [this, id = child->id] { open_storage_detail(id); };
			if (state.expand_children) {
				auto card =
					build_storage_preview_card(*record, *child, priority);
				auto& button = content->add_preview_card(
					std::move(card.content), localization,
					preview_result_row_height);
				button.onClick = std::move(open);
			} else {
				auto card =
					build_storage_compact_card(*record, *child, priority);
				card.on_activate = std::move(open);
				cards.push_back(std::move(card));
			}
		}
		if (state.expand_children)
			add_more_results(count, state.children);
		else if (!cards.empty())
			content->add_compact_storage_strip(
				std::move(cards), localization,
				CompactStorageStripComponent::preferred_height());
	}

	const auto results = catalog::search_catalog(
		session.search_index, {},
		{.include_archived		 = state.include_archived,
		 .storage_id			 = projection.id,
		 .include_nested_storage = state.include_nested},
		{.order = state.item_order});
	if (results.item_results.empty()) {
		const auto total = state.include_nested ? projection.nested_item_count
												: projection.direct_item_count;
		content->add_label(text(total > 0 && !state.include_archived
									? Message::DetailsHiddenItems
									: Message::DetailsNoItems),
						   48);
	} else {
		add_item_results(text(Message::CatalogHeadingItems),
						 results.item_results, state.item_order, state.items,
						 preview_count);
	}
}

}	 // namespace shuba::ui
