#include "Localization/Facade.hpp"
#include "UI/AppShell/ScreenRenderer.hpp"
#include "UI/AppShell/ContentComponent.hpp"
#include "UI/View/ScreenText.hpp"
#include "UI/Session/PhotoSession.hpp"

#include <algorithm>
#include <cstddef>
#include <functional>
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
constexpr ImagePreviewSize viewer_preview_target_size{.max_width  = 640U,
													  .max_height = 420U};

void add_choices(ContentComponent& content, juce::String label,
				 std::vector<Choice> choices, int columns) {
	const auto height = ChipGridComponent::preferred_height(
		static_cast<int>(choices.size()), columns, label.isNotEmpty());
	content.add_chip_grid(std::move(label), std::move(choices), columns,
						  height);
}

[[nodiscard]] juce::String storage_path(
	const catalog::CatalogRepositoryState& repository,
	const core::StableIdentifier& id,
	const localization::Localization& localization) {
	const auto* storage = catalog::find_storage_envelope(repository, id);
	if (!storage)
		return juce_text(localization.missing_storage_label(id.value()));
	const auto projection = repository.storage_projections.find(id.value());
	auto path = juce_text(projection != repository.storage_projections.end()
								  && !projection->second.path_label.empty()
							  ? projection->second.path_label
							  : storage->record.display_name);
	if (domain::is_archived(storage->record))
		path +=
			" · "
			+ juce_text(localization.text(Message::CatalogShortcutArchived));
	return path;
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
	if (!expanded)
		return;
	auto labels = item ? recent_labels(session.repository.items,
									   [](const auto& record) -> const auto& {
		return record.category;
	})
					   : recent_labels(session.repository.storages,
									   [](const auto& record) -> const auto& {
		return record.storage_type;
	});
	std::vector<Choice> choices;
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
		add_choices(*content, {}, std::move(choices), 2);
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
	button.onClick = [this, &expanded] {
		expanded = !expanded;
		refresh_all();
	};
	if (!expanded)
		return;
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
	add_choices(*content, {}, std::move(choices), 1);
}

void ScreenRenderer::add_tag_fields(domain::PhotoOwnerType owner) {
	const bool item	   = owner == Owner::Item;
	const bool enabled = !shell_operation_state.active();
	auto& tags		   = item ? item_form.draft.tags : storage_form.draft.tags;
	auto& expanded	   = item ? item_form.tag_candidates_expanded
							  : storage_form.tag_candidates_expanded;
	auto& confirming =
		item ? item_form.confirm_clear_tags : storage_form.confirm_clear_tags;
	auto& errors	= item ? item_form.errors : storage_form.errors;
	const auto text = [this](Message id) {
		return juce_text(localization.text(id));
	};
	content->add_heading(
		{.title	  = text(Message::FormsTagsTitle),
		 .count	  = juce::String(static_cast<juce::int64>(tags.size())),
		 .action  = text(Message::FormsTagsAddRow),
		 .icon	  = Icon::Add,
		 .handler = enabled ? std::function<void()>{[this, &tags, &confirming] {
		confirming = false;
		tags.emplace_back();
		refresh_all();
	}}
							: std::function<void()>{}});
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
			 tags.erase(tags.begin() + static_cast<std::ptrdiff_t>(position));
			 if (errors.tag == position)
				 errors.tag.reset();
			 else if (errors.tag && *errors.tag > position)
				 --*errors.tag;
			 confirming = false;
			 refresh_all();
		 },
			 TagRowEditorComponent::height
				 + (invalid ? TagRowEditorComponent::error_height : 0),
			 enabled);
		if (invalid) {
			row.show_key_error();
			editors.invalid_tag_key = &row.key_input();
		}
	}
	const auto groups = derive_tag_key_candidate_groups(session.repository);
	if (!groups.item_keys.empty() || !groups.storage_keys.empty()) {
		auto& button = content->add_button(text(Message::FormsTagSuggestions),
										   50, expanded ? Icon::Up : Icon::Tag);
		button.setEnabled(enabled);
		button.onClick = [this, &expanded] {
			expanded = !expanded;
			refresh_all();
		};
		if (expanded) {
			std::set<std::string> seen;
			std::vector<Choice> choices;
			const auto append = [&](const auto& keys) {
				for (const auto& key : keys) {
					if (!seen.insert(key).second)
						continue;
					choices.push_back({.label	= juce_text(key),
									   .enabled = enabled,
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
			add_choices(*content, {}, std::move(choices), 2);
		}
	}
	if (tags.size() > 1) {
		if (confirming) {
			content->add_label(text(Message::FormsTagClearConfirm), 50,
							   warning_panel_colour(), true);
			auto& keep = content->add_button(text(Message::FormsTagKeep), 50,
											 Icon::Check);
			keep.setEnabled(enabled);
			keep.onClick = [this, &confirming] {
				confirming = false;
				refresh_all();
			};
		}
		auto& clear =
			content->add_button(text(Message::FormsTagsClearAll), 50,
								confirming ? Icon::Warning : Icon::Close);
		clear.setEnabled(enabled);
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
	add_listing_and_finance_fields();
	add_tag_fields(Owner::Item);
	content->add_field({.editor	   = editors.item_notes_editor,
						.label	   = text(Message::FormsNotes),
						.multiline = true,
						.enabled   = enabled});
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
	add_tag_fields(Owner::Storage);
	content->add_field({.editor	   = editors.storage_notes_editor,
						.label	   = text(Message::FormsNotes),
						.multiline = true,
						.enabled   = enabled});
	if (storage_form.mode == FormMode::Edit) {
		using State	  = domain::StorageLifecycleStatus;
		auto& archive = content->add_toggle(
			text(Message::FormsArchiveSwitch),
			storage_form.draft.lifecycle_status == State::Archived, 52);
		archive.setEnabled(enabled);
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

void ScreenRenderer::build_photo_viewer_content() {
	const bool mutation_allowed = !shell_operation_state.active();
	if (!route.selected_photo_owner) {
		content->add_label("No photo owner selected.", 54, panel_colour(),
						   true);
		return;
	}
	const domain::PhotoOwner owner = *route.selected_photo_owner;
	const catalog::OwnerPhotoProjection* projection =
		owner_photo_projection(session.repository, owner);
	if (projection == nullptr || projection->ordered_photo_ids.empty()) {
		content->add_label(juce_text(owner_caption(session.repository, owner)),
						   50, surface_colour(), true);
		content->add_label(
			"No photo records for this owner yet. Add photos to import into "
			"app-private JPEG XL storage.",
			70, panel_colour(), true);
		juce::Button& add_photo = content->add_button(
			juce_text(localization.text(localization::MessageId::PhotoAdd)),
			42);
		add_photo.onClick = [this, owner] { request_add_photos(owner); };
		add_photo.setEnabled(mutation_allowed);
		return;
	}

	if (!route.selected_photo_id
		|| !find_photo_index_in_order(projection->ordered_photo_ids,
									  *route.selected_photo_id)) {
		route.selected_photo_id =
			first_viewable_photo_id(session.repository, owner);
	}
	if (!route.selected_photo_id) {
		content->add_label("No selected photo.", 54, panel_colour(), true);
		return;
	}

	const persistence::PhotoEnvelope* photo = catalog::find_photo_envelope(
		session.repository, *route.selected_photo_id);
	if (photo == nullptr) {
		content->add_label(
			"Selected photo record is missing from the accepted catalog.", 64,
			warning_panel_colour(), true);
		return;
	}

	const std::optional<std::size_t> index = find_photo_index_in_order(
		projection->ordered_photo_ids, *route.selected_photo_id);
	const std::size_t position = index.has_value() ? *index + 1U : 1U;
	const std::size_t total	   = projection->ordered_photo_ids.size();
	content->add_label(juce_text(owner_caption(session.repository, owner)), 48,
					   surface_colour(), true);
	if (photo_display.viewer_transform_photo_id != route.selected_photo_id) {
		photo_display.viewer_transform_photo_id		= route.selected_photo_id;
		photo_display.viewer_rotation_quarter_turns = 0;
	}

	if (photo_display.displayed_photo_id != route.selected_photo_id) {
		if (photo_display.requested_display_photo_id
			!= route.selected_photo_id) {
			photo_display.result = catalog::PhotoDisplayResult{};
			if (request_photo_display_handler)
				request_photo_display_handler(*route.selected_photo_id);
		}
	}

	juce::Image image;
	juce::String placeholder = juce_text(
		localization.text(localization::MessageId::PreviewViewerLoading));
	PreviewImageVisualState viewer_state{PreviewImageVisualState::Loading};
	if (photo_display.result.succeeded()
		&& photo_display.result.pixels.has_value()) {
		image = juce_image_from_pixels(*photo_display.result.pixels);
		if (image.isValid()) {
			placeholder	 = "";
			viewer_state = PreviewImageVisualState::Loaded;
		} else {
			placeholder	 = juce_text(localization.text(
				localization::MessageId::PreviewViewerDecodeUnavailable));
			viewer_state = PreviewImageVisualState::Broken;
		}
	} else {
		const ImagePreviewRenderState preview = load_internal_preview_image(
			*route.selected_photo_id, viewer_preview_target_size,
			ImagePreviewRequestPriority::High);
		image = preview.image;
		if (!preview.placeholder.isEmpty())
			placeholder = preview.placeholder;
		viewer_state = preview.state;
		if (image.isValid()) {
			placeholder	 = "";
			viewer_state = PreviewImageVisualState::Loaded;
		} else if (viewer_state == PreviewImageVisualState::Broken) {
			placeholder = preview.placeholder.isEmpty()
							  ? juce_text(localization.text(
									localization::MessageId::
										PreviewViewerCachedUnavailable))
							  : preview.placeholder;
		}

		if (total > 1U) {
			const std::optional<core::StableIdentifier> previous_id =
				adjacent_photo_id(session.repository, owner,
								  *route.selected_photo_id, -1);
			const std::optional<core::StableIdentifier> next_id =
				adjacent_photo_id(session.repository, owner,
								  *route.selected_photo_id, 1);
			if (previous_id.has_value()) {
				(void)load_internal_preview_image(
					*previous_id, viewer_preview_target_size,
					ImagePreviewRequestPriority::Normal);
			}
			if (next_id.has_value() && next_id != previous_id) {
				(void)load_internal_preview_image(
					*next_id, viewer_preview_target_size,
					ImagePreviewRequestPriority::Normal);
			}
		}
	}
	if (image.isValid()) {
		placeholder = "";
	} else if (photo_display.result.placeholder.has_value()) {
		placeholder	 = juce_text(photo_display.result.placeholder->message);
		viewer_state = PreviewImageVisualState::Broken;
	} else if (photo_display.result.was_user_cancelled()) {
		placeholder = juce_text(
			localization.text(localization::MessageId::PreviewViewerCancelled));
		viewer_state = PreviewImageVisualState::Broken;
	} else {
		placeholder = juce_text(localization.text(
			localization::MessageId::PreviewViewerPlaceholder));
	}

	std::function<void(int)> select_adjacent = [this, owner](int direction) {
		if (!route.selected_photo_id)
			return;
		const std::optional<core::StableIdentifier> adjacent_id =
			adjacent_photo_id(session.repository, owner,
							  *route.selected_photo_id, direction);
		if (!adjacent_id.has_value())
			return;
		route.selected_photo_id = adjacent_id;
		photo_display.displayed_photo_id.reset();
		photo_display.viewer_transform_photo_id.reset();
		photo_display.viewer_rotation_quarter_turns = 0;
		refresh_all();
	};
	std::function<void(int)> rotate_viewer = [this](int direction) {
		int rotation = photo_display.viewer_rotation_quarter_turns + direction;
		rotation %= 4;
		if (rotation < 0)
			rotation += 4;
		photo_display.viewer_rotation_quarter_turns = rotation;
		refresh_content();
	};

	PhotoViewerImageModel viewer_model;
	viewer_model.image	 = image;
	viewer_model.title	 = juce_text(photo_summary(*photo, position, total));
	viewer_model.caption = juce_text(
		owner_caption(session.repository, owner) + " · "
		+ localization.text(localization::MessageId::PreviewViewerGestureHint));
	viewer_model.placeholder = placeholder;
	viewer_model.state		 = viewer_state;
	viewer_model.rotation_quarter_turns =
		photo_display.viewer_rotation_quarter_turns;
	viewer_model.multiple_photos = total > 1U;
	PhotoViewerImageHandlers viewer_handlers{
		.select_previous = [select_adjacent] { select_adjacent(-1); },
		.select_next	 = [select_adjacent] { select_adjacent(1); }};
	const int viewer_height =
		std::max(360, content->viewport_height_hint() - 12);
	content->add_photo_viewer_image(std::move(viewer_model),
									std::move(viewer_handlers), localization,
									viewer_height);

	const bool multiple_photos = total > 1U;
	const bool rotate_enabled  = image.isValid();
	std::vector<ButtonGridComponent::Action> viewer_actions;
	viewer_actions.push_back(ButtonGridComponent::Action{
		.label =
			juce_text(localization.text(localization::MessageId::Previous)),
		.handler = [select_adjacent] { select_adjacent(-1); },
		.enabled = mutation_allowed && multiple_photos});
	viewer_actions.push_back(ButtonGridComponent::Action{
		.label	 = juce_text(localization.text(localization::MessageId::Next)),
		.handler = [select_adjacent] { select_adjacent(1); },
		.enabled = mutation_allowed && multiple_photos});
	viewer_actions.push_back(ButtonGridComponent::Action{
		.label	 = juce_text(localization.text(
			localization::MessageId::PreviewViewerRotateLeft)),
		.handler = [rotate_viewer] { rotate_viewer(-1); },
		.enabled = mutation_allowed && rotate_enabled});
	viewer_actions.push_back(ButtonGridComponent::Action{
		.label	 = juce_text(localization.text(
			localization::MessageId::PreviewViewerRotateRight)),
		.handler = [rotate_viewer] { rotate_viewer(1); },
		.enabled = mutation_allowed && rotate_enabled});
	content->add_button_grid(
		juce_text(
			localization.text(localization::MessageId::PreviewViewerControls)),
		std::move(viewer_actions), 2,
		ButtonGridComponent::preferred_height(4, 2));

	if (!feedback.photo_message.empty()) {
		content->add_label(juce_text(feedback.photo_message), 54,
						   accent_colour().withAlpha(0.34f), true);
	}
	if (!feedback.photo_diagnostics.empty()) {
		content->add_label(
			juce_text(core_diagnostic_summary(feedback.photo_diagnostics)), 76,
			warning_panel_colour(), true);
	}
	if (!photo_display.result.diagnostics.empty()) {
		content->add_label(juce_text(core_diagnostic_summary(
							   photo_display.result.diagnostics)),
						   76, warning_panel_colour(), true);
	}
	juce::Button& set_main = content->add_button(
		photo->record.is_main
			? juce_text(
				  localization.text(localization::MessageId::PhotoAlreadyMain))
			: juce_text(localization.text(localization::MessageId::SetMain)),
		42);
	set_main.setEnabled(!photo->record.is_main && mutation_allowed);
	set_main.onClick = [this, photo_id = *route.selected_photo_id] {
		EntityEditResult result = set_main_photo_in_session(
			EntityEditRequest{.current_session = session,
							  .identifiers	   = edit_identifiers,
							  .clock		   = edit_clock},
			photo_id);
		apply_photo_edit_result(std::move(result), photo_id);
	};
	juce::Button& export_button = content->add_button(
		juce_text(localization.text(localization::MessageId::PhotoExportJpeg)),
		42);
	export_button.setEnabled(photo_display.result.succeeded()
							 && mutation_allowed);
	export_button.onClick = [this, photo_id = *route.selected_photo_id] {
		request_export_photo(photo_id);
	};
	if (photo_display.pending_delete_photo_id.has_value()
		&& *photo_display.pending_delete_photo_id == *route.selected_photo_id) {
		content->add_inline_buttons(
			juce_text(
				localization.text(localization::MessageId::PhotoDeletePrompt)),
			{InlineButtonRowComponent::Action{
				 .label = juce_text(
					 localization.text(localization::MessageId::ConfirmDelete)),
				 .handler =
					 [this, photo_id = *route.selected_photo_id] {
			confirm_delete_photo(photo_id);
		}},
			 InlineButtonRowComponent::Action{
				 .label	  = "Cancel",
				 .handler = [this] { cancel_delete_photo(); }}},
			44);
	} else {
		juce::Button& delete_button = content->add_button(
			juce_text(
				localization.text(localization::MessageId::PhotoDeleteCurrent)),
			42);
		delete_button.onClick = [this, photo_id = *route.selected_photo_id] {
			request_delete_photo(photo_id);
		};
		delete_button.setEnabled(mutation_allowed);
	}
	juce::Button& add_photo = content->add_button(
		juce_text(localization.text(localization::MessageId::PhotoAddMore)),
		42);
	add_photo.onClick = [this, owner] { request_add_photos(owner); };
	add_photo.setEnabled(mutation_allowed);
}

}	 // namespace shuba::ui
