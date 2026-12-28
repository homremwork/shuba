#include "Localization/Facade.hpp"
#include "UI/AppShell/ContentComponent.hpp"
#include "UI/AppShell/ScreenRenderer.hpp"
#include "UI/View/ScreenText.hpp"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace shuba::ui {
namespace {
using Message = localization::MessageId;
using Owner	  = domain::PhotoOwnerType;
using Choice  = ChipGridComponent::Action;
void add_choices(ContentComponent& content, juce::String label,
				 std::vector<Choice> choices, int columns) {
	const auto height = ChipGridComponent::preferred_height(
		static_cast<int>(choices.size()), columns, label.isNotEmpty());
	content.add_chip_grid(std::move(label), std::move(choices), columns,
						  height);
}

// Put recently used labels first and preserve the spelling the user saved.
template<typename Envelopes, typename Classifier>
[[nodiscard]] std::vector<std::string> recent_labels(const Envelopes& records,
													 Classifier classifier) {
	std::map<std::string, core::EpochMilliseconds> timestamps;
	for (const auto& entry : records) {
		const auto& label = classifier(entry.record);
		if (!domain::has_non_whitespace(label))
			continue;
		const auto [found, inserted] =
			timestamps.try_emplace(label, entry.record.timestamps.updated_at);
		if (!inserted)
			found->second =
				std::max(found->second, entry.record.timestamps.updated_at);
	}
	std::vector<std::string> labels;
	labels.reserve(timestamps.size());
	for (const auto& entry : timestamps)
		labels.push_back(entry.first);
	std::ranges::stable_sort(
		labels, [&timestamps](const auto& left, const auto& right) {
		return timestamps.at(left) > timestamps.at(right);
	});
	return labels;
}
}	 // namespace

void ScreenRenderer::add_identity_fields(domain::PhotoOwnerType owner) {
	const auto text = [this](Message id) {
		return juce_text(localization.text(id));
	};
	const bool item	   = owner == Owner::Item;
	const bool enabled = !shell_operation_state.active();
	auto& errors	   = item ? item_form.errors : storage_form.errors;
	auto& name = item ? editors.item_name_editor : editors.storage_name_editor;
	auto& classifier =
		item ? editors.item_category_editor : editors.storage_type_editor;
	auto& expanded = item ? item_form.category_candidates_expanded
						  : storage_form.type_candidates_expanded;
	content->add_field(
		{.editor	  = name,
		 .label		  = text(item ? Message::FormsItemDisplayName
								  : Message::FormsStorageDisplayName),
		 .placeholder = text(item ? Message::FormsItemNameExample
								  : Message::FormsStorageNameExample),
		 .enabled	  = enabled,
		 .error =
			 errors.name ? text(Message::FormsNameRequired) : juce::String{},
		 .dismiss_error = [&errors] { errors.name = false; }});
	content->mark_last_row(GuideTarget::Name);
	content->add_field(
		{.editor		= classifier,
		 .label			= text(item ? Message::FormsItemCategory
									: Message::FormsStorageType),
		 .placeholder	= text(item ? Message::FormsCategoryExample
									: Message::FormsTypeExample),
		 .enabled		= enabled,
		 .error			= errors.classification
							  ? text(item ? Message::FormsCategoryRequired
										  : Message::FormsTypeRequired)
							  : juce::String{},
		 .dismiss_error = [&errors] { errors.classification = false; }});
	content->mark_last_row(GuideTarget::Classification);
	if (item ? session.repository.items.empty()
			 : session.repository.storages.empty())
		return;
	auto& button =
		content->add_button(text(item ? Message::FormsSuggestedCategories
									  : Message::FormsSuggestedTypes),
							50, expanded ? Icon::Up : Icon::Down);
	button.setEnabled(enabled);
	button.onClick = [this, &expanded] {
		expanded = !expanded;
		refresh_all();
	};
	if (!expanded) {
		(item ? item_form.choices.classification
			  : storage_form.choices.classification) = {};
		return;
	}
	auto labels = item ? recent_labels(session.repository.items,
									   [](const auto& record) -> const auto& {
		return record.category;
	})
					   : recent_labels(session.repository.storages,
									   [](const auto& record) -> const auto& {
		return record.storage_type;
	});
	std::vector<Choice> choices;
	choices.reserve(labels.size());
	for (const auto& label : labels) {
		choices.push_back(
			{.label	   = juce_text(label),
			 .selected = classifier.getText() == juce_text(label),
			 .enabled  = enabled,
			 .handler  = [this, &expanded, &classifier, &errors, label] {
			 classifier.setText(juce_text(label), juce::dontSendNotification);
			 expanded			   = false;
			 errors.classification = false;
			 refresh_all();
		}});
	}
	if (!choices.empty())
		content->add_choices(item ? item_form.choices.classification
								  : storage_form.choices.classification,
							 localization, {}, std::move(choices), 2);
}

void ScreenRenderer::add_storage_selector(domain::PhotoOwnerType owner) {
	const bool item	   = owner == Owner::Item;
	const bool enabled = !shell_operation_state.active();
	auto& selected	   = item ? item_form.draft.storage_id
							  : storage_form.draft.parent_storage_id;
	auto& expanded	   = item ? item_form.storage_candidates_expanded
							  : storage_form.parent_candidates_expanded;
	const auto unassigned =
		juce_text(localization.text(item ? Message::FormsStorageUnassigned
										 : Message::FormsStorageNoParent));
	const auto& repository = session.repository;
	content->add_heading(
		{.title = juce_text(localization.text(item ? Message::CatalogStorage
												   : Message::FormsParent))});
	const auto label = selected
						   ? storage_path(repository, *selected, localization)
						   : unassigned;
	if (!selected && repository.storages.empty()) {
		content->add_label(label, 48);
		return;
	}
	auto& button = content->add_button(label, selected ? 62 : 52,
									   expanded ? Icon::Up : Icon::Storage);
	button.setEnabled(enabled);
	mark_guide_target(button, GuideTarget::AssignStorage);
	button.onClick = [this, &expanded] {
		expanded = !expanded;
		refresh_all();
	};
	if (!expanded) {
		(item ? item_form.choices.storage : storage_form.choices.storage) = {};
		return;
	}
	const auto choose = [this, &selected,
						 &expanded](std::optional<core::StableIdentifier> id) {
		selected = std::move(id);
		expanded = false;
		refresh_all();
	};
	std::vector<Choice> choices;
	choices.push_back({.label	 = unassigned,
					   .selected = !selected,
					   .enabled	 = enabled,
					   .handler	 = [choose] { choose(std::nullopt); }});
	std::set<std::string> excluded;
	if (!item && storage_form.draft.existing_id) {
		const auto& own_id = storage_form.draft.existing_id->value();
		excluded.insert(own_id);
		const auto own = repository.storage_projections.find(own_id);
		if (own != repository.storage_projections.end())
			for (const auto& child : own->second.nested_descendant_storage_ids)
				excluded.insert(child.value());
	}
	for (const auto& storage : repository.storages) {
		const auto& id = storage.record.id;
		if (excluded.contains(id.value()))
			continue;
		const auto projection = repository.storage_projections.find(id.value());
		if (!item && projection != repository.storage_projections.end()
			&& projection->second.has_parent_cycle)
			continue;
		choices.push_back({.label = storage_path(repository, id, localization),
						   .selected = selected == id,
						   .enabled	 = enabled,
						   .handler	 = [choose, id] { choose(id); }});
	}
	std::sort(choices.begin() + 1, choices.end(),
			  [](const auto& lhs, const auto& rhs) {
		return lhs.label.compareNatural(rhs.label) < 0;
	});
	content->add_choices(
		item ? item_form.choices.storage : storage_form.choices.storage,
		localization, {}, std::move(choices), 1);
}

void ScreenRenderer::add_tag_fields(domain::PhotoOwnerType owner) {
	const bool item	   = owner == Owner::Item;
	const bool enabled = !shell_operation_state.active();
	auto& tags		   = item ? item_form.draft.tags : storage_form.draft.tags;
	auto& expanded	   = item ? item_form.tag_candidates_expanded
							  : storage_form.tag_candidates_expanded;
	auto& confirming =
		item ? item_form.confirm_clear_tags : storage_form.confirm_clear_tags;
	const bool editable = enabled && !confirming;
	auto& errors	= item ? item_form.errors : storage_form.errors;
	const auto text = [this](Message id) {
		return juce_text(localization.text(id));
	};
	content->add_heading(
		{.title	  = text(Message::FormsTagsTitle),
		 .count	  = juce::String(static_cast<juce::int64>(tags.size())),
		 .action  = text(Message::FormsTagsAddRow),
		 .icon	  = Icon::Add,
		 .handler = editable
						? std::function<void()>{[this, &tags, &confirming] {
		confirming = false;
		tags.emplace_back();
		refresh_all();
	}}
						: std::function<void()>{}});
	content->mark_last_row(GuideTarget::Tags);
	editors.invalid_tag_key = nullptr;
	for (std::size_t index = 0; index < tags.size(); ++index) {
		const bool invalid = errors.tag == index;
		auto& row		   = content->add_tag_editor_row(
			 index, tags[index], localization,
			 [&tags, &errors](std::size_t position, domain::TagRow tag) {
			 if (position >= tags.size())
				 return;
			 if (position == errors.tag && !domain::is_blank_tag_key(tag.key))
				 errors.tag.reset();
			 tags[position] = std::move(tag);
		 },
			 [this, &tags, &errors, &confirming](std::size_t position) {
			 if (position >= tags.size())
				 return;
			 tags.erase(std::next(tags.cbegin(),
								  static_cast<std::ptrdiff_t>(position)));
			 if (errors.tag == position)
				 errors.tag.reset();
			 else if (errors.tag && *errors.tag > position)
				 --*errors.tag;
			 confirming = false;
			 refresh_all();
		 },
			 TagRowEditorComponent::height
				 + (invalid ? TagRowEditorComponent::error_height : 0),
			 editable);
		if (invalid) {
			row.show_key_error();
			mark_guide_target(row, GuideTarget::TagError);
			editors.invalid_tag_key = &row.key_input();
		}
	}
	const auto groups = derive_tag_key_candidate_groups(session.repository);
	if (!groups.item_keys.empty() || !groups.storage_keys.empty()) {
		auto& button = content->add_button(text(Message::FormsTagSuggestions),
										   50, expanded ? Icon::Up : Icon::Tag);
		button.setEnabled(editable);
		button.onClick = [this, &expanded] {
			expanded = !expanded;
			refresh_all();
		};
		if (!expanded)
			(item ? item_form.choices.tags : storage_form.choices.tags) = {};
		if (expanded) {
			std::set<std::string> seen;
			std::vector<Choice> choices;
			const auto append = [&](const auto& keys) {
				for (const auto& key : keys) {
					if (!seen.insert(key).second)
						continue;
					choices.push_back({.label	= juce_text(key),
									   .enabled = editable,
									   .handler = [this, &tags, &expanded,
												   &errors, &confirming, key] {
						apply_tag_key_candidate(tags, key);
						errors.tag.reset();
						expanded   = false;
						confirming = false;
						refresh_all();
					}});
				}
			};
			append(item ? groups.item_keys : groups.storage_keys);
			append(item ? groups.storage_keys : groups.item_keys);
			content->add_choices(
				item ? item_form.choices.tags : storage_form.choices.tags,
				localization, {}, std::move(choices), 2);
		}
	}
	if (tags.size() > 1) {
		if (confirming) {
			content->add_label(text(Message::FormsTagClearConfirm), 50,
							   warning_panel_colour(), true);
			auto& keep = content->add_button(text(Message::FormsTagKeep), 50,
											 Icon::Check);
			keep.setEnabled(enabled);
			mark_guide_target(keep, GuideTarget::KeepTags);
			keep.onClick = [this, &confirming] {
				confirming = false;
				refresh_all();
			};
		}
		auto& clear =
			content->add_button(text(Message::FormsTagsClearAll), 50,
								confirming ? Icon::Warning : Icon::Close);
		clear.setEnabled(enabled);
		mark_guide_target(clear, GuideTarget::ClearTags);
		clear.onClick = [this, &confirming, &tags, &errors] {
			if (confirming) {
				tags.clear();
				errors.tag.reset();
			}
			confirming = !confirming;
			refresh_all();
		};
	}
}

void ScreenRenderer::build_discard_review() {
	const auto text = [this](Message id) {
		return juce_text(localization.text(id));
	};
	content->add_empty_state(Icon::Warning, text(Message::FormsDiscardTitle),
							 text(route.destination == RootDestination::Settings
									  ? Message::SettingsDiscard
									  : Message::FormsDiscardHint));
	auto& keep =
		content->add_button(text(Message::FormsContinue), 54, Icon::Edit);
	mark_guide_target(keep, GuideTarget::ContinueDraft);
	keep.onClick = continue_editing_handler;
	auto& discard =
		content->add_button(text(Message::FormsDiscard), 54, Icon::Warning);
	mark_guide_target(discard, GuideTarget::DiscardDraft);
	discard.onClick = discard_changes_handler;
}

void ScreenRenderer::build_item_form_content() {
	const bool enabled = !shell_operation_state.active();
	const auto text	   = [this](Message id) {
		   return juce_text(localization.text(id));
	};
	add_identity_fields(Owner::Item);
	std::optional<domain::PhotoOwner> owner;
	if (item_form.mode == FormMode::Edit && item_form.draft.existing_id)
		owner = domain::PhotoOwner{.type = Owner::Item,
								   .id	 = *item_form.draft.existing_id};
	add_photo_management_deck(
		owner, item_form.pending_photos, item_form.photo_deck,
		[this] { request_add_pending_item_photos(); }, [this] {
		cleanup_item_pending_photos();
		refresh_all();
	}, [this](std::size_t index) {
		remove_item_pending_photo(index);
	}, [this](std::size_t index) { set_item_pending_photo_as_main(index); });
	add_storage_selector(Owner::Item);
	std::vector<Choice> statuses;
	for (const auto status :
		 {domain::ItemStatus::Draft, domain::ItemStatus::Planned,
		  domain::ItemStatus::Listed, domain::ItemStatus::Sold,
		  domain::ItemStatus::Archived}) {
		statuses.push_back(
			{.label	   = juce_text(localization.item_status_label(status)),
			 .selected = item_form.draft.status == status,
			 .enabled  = enabled,
			 .handler  = [this, status] {
			 item_form.draft.status = status;
			 refresh_all();
		}});
	}
	add_choices(*content, text(Message::FormsItemStatus), std::move(statuses),
				2);
	content->mark_last_row(GuideTarget::Status);
	add_listing_and_finance_fields();
	add_tag_fields(Owner::Item);
	content->add_field({.editor	   = editors.item_notes_editor,
						.label	   = text(Message::FormsNotes),
						.multiline = true,
						.enabled   = enabled});
	content->mark_last_row(GuideTarget::Notes);
}

void ScreenRenderer::build_storage_form_content() {
	const bool enabled = !shell_operation_state.active();
	const auto text	   = [this](Message id) {
		   return juce_text(localization.text(id));
	};
	add_identity_fields(Owner::Storage);
	std::optional<domain::PhotoOwner> owner;
	if (storage_form.mode == FormMode::Edit && storage_form.draft.existing_id)
		owner = domain::PhotoOwner{.type = Owner::Storage,
								   .id	 = *storage_form.draft.existing_id};
	add_photo_management_deck(
		owner, storage_form.pending_photos, storage_form.photo_deck,
		[this] { request_add_pending_storage_photos(); }, [this] {
		cleanup_storage_pending_photos();
		refresh_all();
	}, [this](std::size_t index) {
		remove_storage_pending_photo(index);
	}, [this](std::size_t index) { set_storage_pending_photo_as_main(index); });
	add_storage_selector(Owner::Storage);
	content->add_field({.editor		 = editors.storage_location_editor,
						.label		 = text(Message::FormsStorageLocation),
						.placeholder = text(Message::FormsLocationExample),
						.enabled	 = enabled});
	content->mark_last_row(GuideTarget::Location);
	add_tag_fields(Owner::Storage);
	content->add_field({.editor	   = editors.storage_notes_editor,
						.label	   = text(Message::FormsNotes),
						.multiline = true,
						.enabled   = enabled});
	content->mark_last_row(GuideTarget::Notes);
	if (storage_form.mode == FormMode::Edit) {
		using State	  = domain::StorageLifecycleStatus;
		auto& archive = content->add_toggle(
			text(Message::FormsArchiveSwitch),
			storage_form.draft.lifecycle_status == State::Archived, 52);
		archive.setEnabled(enabled);
		mark_guide_target(archive, GuideTarget::Archive);
		archive.onClick = [this] {
			auto& status = storage_form.draft.lifecycle_status;
			status =
				status == State::Archived ? State::Active : State::Archived;
			storage_form.archive_warning_acknowledged		= false;
			storage_form.draft.archive_warning_acknowledged = false;
			refresh_all();
		};
	}
}

}	 // namespace shuba::ui
