#include "Localization/Facade.hpp"
#include "UI/AppShell/ContentComponent.hpp"
#include "UI/AppShell/ScreenRenderer.hpp"
#include "UI/Session/PhotoSession.hpp"
#include "UI/View/ScreenText.hpp"

#include <algorithm>
#include <functional>
#include <utility>
#include <vector>

namespace shuba::ui {
namespace {
using Message = localization::MessageId;

void add_metadata(ContentComponent& content, const domain::PhotoRecord& photo,
				  const catalog::CatalogRepositoryState& repository,
				  const localization::Localization& localization) {
	const auto text = [&](Message message) {
		return juce_text(localization.text(message));
	};
	std::vector<Property> rows;
	if (photo.owner_type == domain::PhotoOwnerType::Item) {
		if (const auto* item =
				catalog::find_item_envelope(repository, photo.owner_id))
			rows.push_back({text(Message::ViewerItem),
							juce_text(item->record.display_name)});
	} else if (const auto* storage =
				   catalog::find_storage_envelope(repository, photo.owner_id)) {
		rows.push_back({text(Message::ViewerStorage),
						juce_text(storage->record.display_name)});
	}
	if (photo.width && photo.height && *photo.width > 0 && *photo.height > 0)
		rows.push_back({text(Message::ViewerDimensions),
						juce::String(*photo.width) + juce_text(" × ")
							+ juce::String(*photo.height)});
	if (photo.encoded_bytes)
		rows.push_back({text(Message::ViewerSize),
						photo_file_size(*photo.encoded_bytes, localization)});
	if (!photo.source_mime_type.empty())
		rows.push_back(
			{text(Message::ViewerSource), juce_text(photo.source_mime_type)});
	content.add_properties(std::move(rows));
	content.add_label(text(Message::ViewerRotationHint), 48);
}
}	 // namespace

void ScreenRenderer::build_photo_viewer_content() {
	const bool enabled = !shell_operation_state.active();
	const auto text	   = [this](Message message) {
		   return juce_text(localization.text(message));
	};
	const auto button = [&](Message label, Icon icon,
							std::function<void()> handler,
							std::optional<GuideTarget> target = std::nullopt) {
		auto& control = content->add_button(text(label), 52, icon);
		control.setEnabled(enabled);
		control.onClick = std::move(handler);
		if (target)
			mark_guide_target(control, *target);
	};
	const auto feedback_message = [&] {
		if (!feedback.photo_message.empty())
			content->add_label(juce_text(feedback.photo_message), 46,
							   feedback.photo_diagnostics.empty()
								   ? selected_colour()
								   : warning_panel_colour(),
							   true);
	};

	if (!route.selected_photo_owner) {
		content->add_label(text(Message::FormsPhotoOwnerNone), 54,
						   warning_panel_colour(), true);
		return;
	}
	const auto owner	   = *route.selected_photo_owner;
	const auto* projection = owner_photo_projection(session.repository, owner);
	const auto selected	   = selected_photo_id_for_owner(owner);
	if (!projection || !selected) {
		feedback_message();
		content->add_empty_state(Icon::Photo,
								 text(Message::PreviewPlaceholderEmpty),
								 text(Message::ViewerEmptyHint));
		button(Message::PhotoAdd, Icon::Camera,
			   [this, owner] { request_add_photos(owner); });
		return;
	}
	const auto* photo =
		catalog::find_photo_envelope(session.repository, *selected);
	if (!photo || domain::owner_of(photo->record) != owner) {
		content->add_label(text(Message::FormsPhotoMissing), 54,
						   warning_panel_colour(), true);
		return;
	}
	const auto& id			= photo->record.id;
	route.selected_photo_id = id;
	if (photo_display.viewer_transform_photo_id != id) {
		photo_display.viewer_transform_photo_id		= id;
		photo_display.viewer_rotation_quarter_turns = 0;
		photo_display.viewer_zoom					= 1.0f;
		photo_display.viewer_pan_x = photo_display.viewer_pan_y = 0.0f;
	}
	const auto total = projection->ordered_photo_ids.size();
	const auto position =
		find_photo_index_in_order(projection->ordered_photo_ids, id).value_or(0)
		+ 1;
	const bool confirming = photo_display.pending_delete_photo_id == id;
	const bool loaded	  = photo_display.displayed_photo_id == id;
	if (!loaded && photo_display.requested_display_photo_id != id
		&& request_photo_display_handler)
		request_photo_display_handler(id);

	PhotoViewerImageModel viewer;
	if (total > 1)
		viewer.title = juce::String(static_cast<juce::int64>(position)) + " / "
					   + juce::String(static_cast<juce::int64>(total));
	if (photo->record.is_main) {
		if (viewer.title.isNotEmpty())
			viewer.title += juce_text(" · ");
		viewer.title += text(Message::ViewerMain);
	}
	if (loaded && photo_display.result.succeeded()
		&& photo_display.result.pixels) {
		viewer.image = juce_image_from_pixels(*photo_display.result.pixels);
	} else if (!loaded) {
		// Reuse a detail preview while the dedicated display job runs.
		// Never enqueue a second decode of the same full-resolution image.
		if (const auto* pixels = preview_cache.find(
				make_internal_photo_preview_identity(id, detail_preview_size)))
			viewer.image = juce_image_from_pixels(*pixels);
	}
	const auto broken = loaded && !viewer.image.isValid();
	const auto ready  = loaded && viewer.image.isValid();
	viewer.state	  = broken	? PreviewImageVisualState::Broken
						: ready ? PreviewImageVisualState::Loaded
								: PreviewImageVisualState::Loading;
	if (!ready)
		viewer.placeholder = text(broken ? Message::ViewerUnavailable
										 : Message::DetailsLoadingPhoto);
	viewer.multiple_photos		  = total > 1;
	viewer.confirming_delete	  = confirming;
	viewer.rotation_quarter_turns = photo_display.viewer_rotation_quarter_turns;
	viewer.initial_zoom			  = photo_display.viewer_zoom;
	viewer.initial_pan			  = {photo_display.viewer_pan_x,
									 photo_display.viewer_pan_y};

	const auto step = [this, owner, id](int direction) {
		if (route.selected_photo_id != id
			|| photo_display.pending_delete_photo_id
			|| shell_operation_state.active())
			return;
		const auto adjacent =
			adjacent_photo_id(session.repository, owner, id, direction);
		if (!adjacent || adjacent == id)
			return;
		route.selected_photo_id = adjacent;
		feedback.clear_photo();
		photo_display.reset();
		refresh_content();
	};
	PhotoViewerImageHandlers handlers{
		.select_previous   = [step] { step(-1); },
		.select_next	   = [step] { step(1); },
		.transform_changed = [this, id](int rotation, float zoom,
										juce::Point<float> pan) {
		if (photo_display.viewer_transform_photo_id != id)
			return;
		photo_display.viewer_rotation_quarter_turns = rotation;
		photo_display.viewer_zoom					= zoom;
		photo_display.viewer_pan_x					= pan.x;
		photo_display.viewer_pan_y					= pan.y;
	}};
	const auto available	= content->viewport_height_hint();
	const auto image_height = confirming ? std::clamp(available / 4, 132, 232)
							  : broken
								  ? 155
								  : std::clamp(available * 62 / 100, 142, 760);
	content
		->add_photo_viewer_image(std::move(viewer), std::move(handlers),
								 localization, image_height)
		.setEnabled(enabled);
	if (confirming) {
		content->add_label(text(Message::ViewerDeleteWarning), 64,
						   warning_panel_colour(), true);
		button(Message::ViewerKeep, Icon::Back,
			   [this] { cancel_delete_photo(); }, GuideTarget::KeepPhoto);
		button(Message::ConfirmDelete, Icon::Delete,
			   [this, id] { confirm_delete_photo(id); });
		return;
	}
	feedback_message();
	if (broken)
		button(Message::ViewerRetry, Icon::Retry, [this] {
			feedback.clear_photo();
			photo_display.reset();
			refresh_content();
		});
	if (ready) {
		if (!photo->record.is_main)
			button(Message::SetMain, Icon::Star, [this, id] {
				auto result = set_main_photo_in_session(
					EntityEditRequest{.current_session = session,
									  .identifiers	   = edit_identifiers,
									  .clock		   = edit_clock},
					id);
				apply_photo_edit_result(std::move(result), id);
			}, GuideTarget::SetMain);
		button(Message::DetailsExportPhoto, Icon::Export, [this, id] {
			request_export_photo(id);
		}, GuideTarget::PhotoExport);
	}
	button(Message::PhotoAddMore, Icon::Camera,
		   [this, owner] { request_add_photos(owner); });
	button(Message::ViewerMetadata,
		   photo_display.metadata_expanded ? Icon::Up : Icon::Down, [this] {
		photo_display.metadata_expanded = !photo_display.metadata_expanded;
		refresh_content();
	}, GuideTarget::PhotoInfo);
	if (photo_display.metadata_expanded)
		add_metadata(*content, photo->record, session.repository, localization);
	button(Message::PhotoDeleteCurrent, Icon::Delete,
		   [this, id] { request_delete_photo(id); }, GuideTarget::PhotoDelete);
}

}	 // namespace shuba::ui
