#include "Localization/Facade.hpp"
#include "UI/AppShell/ContentComponent.hpp"
#include "UI/AppShell/ScreenRenderer.hpp"
#include "UI/Session/PhotoSession.hpp"
#include "UI/View/ScreenText.hpp"

#include <algorithm>
#include <functional>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace shuba::ui {
namespace {
using Message = localization::MessageId;
using Action  = ChipGridComponent::Action;

[[nodiscard]] juce::String count_label(juce::String label, std::size_t count) {
	return label + " (" + juce::String(static_cast<juce::int64>(count)) + ")";
}
}	 // namespace

void ScreenRenderer::add_photo_management_deck(
	std::optional<domain::PhotoOwner> owner,
	std::span<const PendingPhotoSource> pending, ManagedPhotoDeckState& deck,
	std::function<void()> add, std::function<void()> clear,
	std::function<void(std::size_t)> remove,
	std::function<void(std::size_t)> choose_main) {
	const auto text = [this](Message label) {
		return juce_text(localization.text(label));
	};
	const bool enabled = !shell_operation_state.active();
	const auto button  = [&](Message label, Icon icon,
							 std::function<void()> click) {
		 auto& control = content->add_button(text(label), 50, icon);
		 control.setEnabled(enabled && static_cast<bool>(click));
		 control.onClick = std::move(click);
	};
	const auto* projection =
		owner ? owner_photo_projection(session.repository, *owner) : nullptr;
	const auto saved_count =
		projection ? projection->ordered_photo_ids.size() : 0U;
	const auto new_count = pending.size();
	if (saved_count == 0 && new_count == 0) {
		deck = {};
		add_photo_feedback();
		button(Message::PhotoAdd, Icon::Camera, std::move(add));
		content->mark_last_row(GuideTarget::AddPhotos);
		return;
	}
	if (deck.staged_main_index
		&& (*deck.staged_main_index >= new_count
			|| !pending[*deck.staged_main_index].ready_for_import()))
		deck.staged_main_index.reset();
	if (new_count == 0 || saved_count == 0)
		deck.staged_selected = new_count != 0;
	const bool staged = deck.staged_selected;
	const auto count  = staged ? new_count : saved_count;
	const auto index  = deck.selected_index =
		std::min(deck.selected_index, count - 1);
	const auto saved_id =
		staged ? std::nullopt
			   : std::optional{projection->ordered_photo_ids[index]};
	const bool deleting =
		saved_id && photo_display.pending_delete_photo_id == saved_id;
	const bool clearing	  = staged && deck.confirming_clear;
	const bool confirming = deleting || clearing;

	content->add_heading(
		{.title = text(Message::DeckHeading),
		 .count =
			 juce::String(static_cast<juce::int64>(saved_count + new_count)),
		 .action  = confirming ? juce::String{} : text(Message::NavigationAdd),
		 .icon	  = Icon::Add,
		 .handler = enabled && !confirming ? std::move(add) : nullptr});
	if (!confirming)
		content->mark_last_row(GuideTarget::AddPhotos);

	if (!confirming)
		add_photo_feedback();

	const auto select = [this, &deck](bool use_staged, std::size_t position) {
		if (shell_operation_state.active())
			return;
		deck.staged_selected  = use_staged;
		deck.selected_index	  = position;
		deck.confirming_clear = false;
		photo_display.pending_delete_photo_id.reset();
		refresh_content();
	};
	const auto choices = [this](std::vector<Action> actions) {
		const auto count = static_cast<int>(actions.size());
		const auto height =
			ChipGridComponent::preferred_height(count, count, false);
		content->add_chip_grid({}, std::move(actions), count, height);
	};
	if (new_count && saved_count && !confirming) {
		choices({{.label = count_label(text(Message::DeckSaved), saved_count),
				  .selected = !staged,
				  .enabled	= enabled,
				  .handler =
					  [select, staged] {
			if (staged)
				select(false, 0);
		}},
				 {.label	= count_label(text(Message::DeckAdded), new_count),
				  .selected = staged,
				  .enabled	= enabled,
				  .handler	= [select, staged] {
			 if (!staged)
				 select(true, 0);
		}}});
	}

	// Only the visible entry needs pixels. Avoid copying other sources,
	// resolving all of their metadata or scheduling a decode for every image.
	PhotoCarouselSlide slide{.index = confirming ? 0 : index,
							 .count = confirming ? 1 : count};
	const auto append = [&slide](const juce::String& value) {
		if (value.isEmpty())
			return;
		if (slide.caption.isNotEmpty())
			slide.caption += juce_text(" · ");
		slide.caption += value;
	};
	bool main		= false;
	bool selectable = false;
	if (staged) {
		const auto& source = pending[index];
		const auto preview = load_staged_preview_image(
			source, detail_preview_size, ImagePreviewRequestPriority::High);
		slide.image = preview.image;
		slide.state = preview.state;
		main		= deck.staged_main_index == index;
		selectable =
			source.ready_for_import() && (new_count > 1 || saved_count > 0);
		append(text(main ? Message::DeckNewMain : Message::DeckAdded));
		if (source.byte_count)
			append(localized_file_size(*source.byte_count, localization));
		if (!source.ready_for_import())
			slide.placeholder = text(Message::DeckImportFailed);
		if (!source.display_name.empty())
			slide.description = juce_text(source.display_name);
	} else {
		const auto* photo =
			catalog::find_photo_envelope(session.repository, *saved_id);
		main = photo && photo->record.is_main;
		const bool usable =
			photo
			&& std::ranges::find(projection->usable_photo_ids, *saved_id)
				   != projection->usable_photo_ids.end();
		if (usable) {
			const auto preview =
				load_internal_preview_image(*saved_id, detail_preview_size,
											ImagePreviewRequestPriority::High);
			slide.image = preview.image;
			slide.state = preview.state;
		} else
			slide.state = PreviewImageVisualState::Broken;
		selectable = usable && (!main || projection->has_multiple_main_photos);
		append(text(main ? Message::DeckMain : Message::DeckSaved));
		if (photo && photo->record.width && photo->record.height)
			append(juce::String(*photo->record.width) + juce_text(" × ")
				   + juce::String(*photo->record.height));
		if (photo && photo->record.encoded_bytes)
			append(localized_file_size(*photo->record.encoded_bytes,
									   localization));
	}
	if (slide.state == PreviewImageVisualState::Broken) {
		if (slide.placeholder.isEmpty())
			slide.placeholder = text(Message::DeckBroken);
		selectable = false;
	}
	const auto image_height =
		confirming ? 120
				   : std::clamp(content->viewport_height_hint() / 3, 132, 196);
	const auto height = image_height + 46 + (slide.count > 1 ? 54 : 0);
	auto& carousel	  = content->add_photo_carousel(
		   std::move(slide), localization, [select, staged](auto position) {
		   select(staged, position);
	   }, {}, height);
	carousel.setEnabled(enabled);
	if (staged)
		mark_guide_target(carousel, GuideTarget::Pending);

	if (clearing) {
		content->add_label(text(Message::DeckClearWarning), 52,
						   warning_panel_colour(), true);
		button(Message::DeckKeepAll, Icon::Back, [this, &deck] {
			deck.confirming_clear = false;
			refresh_all();
		});
		content->mark_last_row(GuideTarget::KeepPending);
		button(Message::DeckClearAll, Icon::Delete,
			   [&deck, clear = std::move(clear)] {
			deck.confirming_clear = false;
			if (clear)
				clear();
		});
		return;
	}
	if (deleting) {
		content->add_label(text(Message::DeckDeleteWarning), 52,
						   warning_panel_colour(), true);
		button(Message::ViewerKeep, Icon::Back,
			   [this] { cancel_delete_photo(); });
		content->mark_last_row(GuideTarget::KeepPhoto);
		button(Message::ConfirmDelete, Icon::Delete,
			   [this, id = *saved_id] { confirm_delete_photo(id); });
		content->mark_last_row(GuideTarget::ConfirmDelete);
		return;
	}
	if (staged) {
		const auto& source = pending[index];
		if (!source.ready_for_import() && !source.display_name.empty())
			content->add_label(juce_text(source.display_name), 44,
							   warning_panel_colour(), true);
		if (source.ready_for_import() && !source.source_md5.empty()) {
			const auto matches_pending = [&](const PendingPhotoSource& other) {
				return &other != &source && other.ready_for_import()
					   && source.source_md5 == other.source_md5;
			};
			const auto matches_saved = [&](const auto& id) {
				const auto* photo =
					catalog::find_photo_envelope(session.repository, id);
				return photo && photo->record.source_md5 == source.source_md5;
			};
			if (projection
				&& std::ranges::any_of(projection->ordered_photo_ids,
									   matches_saved))
				content->add_label(text(Message::PhotosDuplicateSaved), 54,
								   warning_panel_colour());
			else if (std::ranges::any_of(pending, matches_pending))
				content->add_label(text(Message::PhotosDuplicatePending), 54,
								   warning_panel_colour());
		}
		std::vector<Action> actions;
		if (main)
			actions.push_back({.label	= text(Message::DeckCancelMain),
							   .enabled = enabled,
							   .handler = [this, &deck] {
				deck.staged_main_index.reset();
				feedback.clear_photo();
				refresh_content();
			}});
		else if (selectable)
			actions.push_back(
				{.label	  = text(Message::DeckChangeMain),
				 .enabled = enabled,
				 .handler =
					 [this, index, &deck, choose = std::move(choose_main)] {
				deck.staged_main_index = index;
				if (choose)
					choose(index);
				else
					refresh_content();
			},
				 .guide_target = GuideTarget::DraftMain});
		actions.push_back({.label	= text(Message::DeckRemove),
						   .enabled = enabled,
						   .handler =
							   [index, remove = std::move(remove)] {
			if (remove)
				remove(index);
		},
						   .guide_target = GuideTarget::DraftRemove});
		choices(std::move(actions));
		if (new_count > 1) {
			button(Message::DeckClearAll, Icon::Delete, [this, &deck] {
				deck.confirming_clear = true;
				refresh_all();
			});
			content->mark_last_row(GuideTarget::DraftClear);
		}
	} else {
		if (selectable)
			button(Message::SetMain, Icon::Star,
				   [this, id = *saved_id] { request_set_main_photo(id); });
		button(Message::PhotoDeleteCurrent, Icon::Delete,
			   [this, id = *saved_id] { request_delete_photo(id); });
	}
}
}	 // namespace shuba::ui
