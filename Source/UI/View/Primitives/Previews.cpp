#include "UI/View/Primitives/Previews.hpp"

#include "UI/View/GuideTarget.hpp"

#include "Localization/Facade.hpp"
#include "UI/View/Primitives/Palette.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <utility>

namespace shuba::ui {
namespace {
[[nodiscard]] juce::String preview_state_badge_text(
	PreviewImageVisualState state,
	const localization::Localization& localization) {
	switch (state) {
		case PreviewImageVisualState::Empty:
			return juce_text(
				localization.text(localization::MessageId::PreviewStateEmpty));
		case PreviewImageVisualState::Loading:
			return juce_text(localization.text(
				localization::MessageId::PreviewStateLoading));
		case PreviewImageVisualState::Loaded:
			return juce_text(
				localization.text(localization::MessageId::PreviewStateLoaded));
		case PreviewImageVisualState::Broken:
			return juce_text(
				localization.text(localization::MessageId::PreviewStateBroken));
		case PreviewImageVisualState::Staged:
			return juce_text(
				localization.text(localization::MessageId::PreviewStateStaged));
	}

	return juce_text(
		localization.text(localization::MessageId::PreviewStateLoaded));
}

[[nodiscard]] juce::String preview_placeholder_text(
	const juce::String& placeholder, PreviewImageVisualState state,
	const localization::Localization& localization) {
	if (!placeholder.isEmpty())
		return placeholder;

	switch (state) {
		case PreviewImageVisualState::Empty:
			return juce_text(localization.text(
				localization::MessageId::PreviewPlaceholderEmpty));
		case PreviewImageVisualState::Loading:
			return juce_text(localization.text(
				localization::MessageId::PreviewPlaceholderLoading));
		case PreviewImageVisualState::Loaded:
			return juce_text(localization.text(
				localization::MessageId::PreviewPlaceholderLoaded));
		case PreviewImageVisualState::Broken:
			return juce_text(localization.text(
				localization::MessageId::PreviewPlaceholderBroken));
		case PreviewImageVisualState::Staged:
			return juce_text(localization.text(
				localization::MessageId::PreviewPlaceholderStaged));
	}

	return juce_text(
		localization.text(localization::MessageId::PreviewPlaceholderBroken));
}

[[nodiscard]] juce::Colour preview_state_colour(PreviewImageVisualState state) {
	switch (state) {
		case PreviewImageVisualState::Empty:
			return muted_text_colour();
		case PreviewImageVisualState::Loading:
			return accent_colour();
		case PreviewImageVisualState::Loaded:
			return outline_colour();
		case PreviewImageVisualState::Broken:
			return warning_panel_colour().brighter(0.24f);
		case PreviewImageVisualState::Staged:
			return accent_colour().brighter(0.18f);
	}

	return outline_colour();
}

int calculate_preview_badge_width(const juce::String& text,
								  int container_width) {
	const juce::FontOptions font_options{11.5f, juce::Font::bold};
	const int text_width =
		static_cast<int>(std::ceil(shaped_text_width(text, font_options)));
	const int available_width = std::max(1, container_width - 12);
	return std::min(std::max(68, text_width + 18), available_width);
}

void draw_preview_badge(juce::Graphics& graphics, juce::Rectangle<int> bounds,
						PreviewImageVisualState state,
						const localization::Localization& localization) {
	if (state == PreviewImageVisualState::Loaded)
		return;

	juce::String text = preview_state_badge_text(state, localization);
	const int badge_width =
		calculate_preview_badge_width(text, bounds.getWidth());
	juce::Rectangle<int> badge =
		bounds.removeFromTop(25).removeFromRight(badge_width).reduced(4, 3);
	graphics.setColour(preview_state_colour(state).withAlpha(0.86f));
	graphics.fillRoundedRectangle(badge.toFloat(), 8.0f);
	graphics.setColour(text_colour());
	graphics.setFont(juce::FontOptions(11.5f, juce::Font::bold));
	graphics.drawFittedText(text, badge.reduced(6, 0),
							juce::Justification::centred, 1, 0.90f);
}

void draw_image_within_full_opacity(juce::Graphics& graphics,
									const juce::Image& image,
									juce::Rectangle<int> image_area) {
	juce::Graphics::ScopedSaveState saved_state{graphics};
	graphics.setOpacity(1.0f);
	graphics.drawImageWithin(image, image_area.getX(), image_area.getY(),
							 image_area.getWidth(), image_area.getHeight(),
							 juce::RectanglePlacement::centred
								 | juce::RectanglePlacement::onlyReduceInSize,
							 false);
}

void draw_carousel_indicator(juce::Graphics& graphics,
							 juce::Rectangle<int> bounds, std::size_t count,
							 std::size_t selected_index) {
	if (count == 0U)
		return;

	if (count <= 7U && static_cast<int>(count) * 14 <= bounds.getWidth()) {
		const int dot_count = static_cast<int>(count);
		const int dot_size	= 7;
		const int dot_gap	= 7;
		const int total_width =
			dot_count * dot_size + (dot_count - 1) * dot_gap;
		int x		= bounds.getCentreX() - total_width / 2;
		const int y = bounds.getCentreY() - dot_size / 2;
		for (std::size_t index = 0; index < count; ++index) {
			graphics.setColour(index == selected_index
								   ? accent_colour()
								   : muted_text_colour().withAlpha(0.48f));
			graphics.fillEllipse(static_cast<float>(x), static_cast<float>(y),
								 static_cast<float>(dot_size),
								 static_cast<float>(dot_size));
			x += dot_size + dot_gap;
		}
		return;
	}

	graphics.setColour(muted_text_colour());
	graphics.setFont(juce::FontOptions(13.0f, juce::Font::plain));
	graphics.drawFittedText(juce::String(static_cast<int>(selected_index + 1U))
								+ " / " + juce::String(static_cast<int>(count)),
							bounds, juce::Justification::centred, 1, 0.90f);
}

[[nodiscard]] int normalised_quarter_turns(int quarter_turns) noexcept {
	int value = quarter_turns % 4;
	if (value < 0)
		value += 4;
	return value;
}

[[nodiscard]] float viewer_rotation_radians(int quarter_turns) noexcept {
	return static_cast<float>(normalised_quarter_turns(quarter_turns))
		   * juce::MathConstants<float>::halfPi;
}

struct ViewerImageMetrics final {
	float fit_scale{1.0f};
	float drawn_width{};
	float drawn_height{};
};

[[nodiscard]] ViewerImageMetrics calculate_viewer_image_metrics(
	const juce::Image& image, juce::Rectangle<int> slot, int quarter_turns,
	float zoom_scale) noexcept {
	ViewerImageMetrics metrics;
	if (!image.isValid() || slot.isEmpty())
		return metrics;

	const int normalised_turns = normalised_quarter_turns(quarter_turns);
	const float image_width	   = static_cast<float>(image.getWidth());
	const float image_height   = static_cast<float>(image.getHeight());
	const float rotated_width =
		normalised_turns % 2 == 0 ? image_width : image_height;
	const float rotated_height =
		normalised_turns % 2 == 0 ? image_height : image_width;
	metrics.fit_scale = std::min(
		static_cast<float>(slot.getWidth()) / std::max(1.0f, rotated_width),
		static_cast<float>(slot.getHeight()) / std::max(1.0f, rotated_height));
	const float safe_zoom = std::max(1.0f, zoom_scale);
	metrics.drawn_width	  = rotated_width * metrics.fit_scale * safe_zoom;
	metrics.drawn_height  = rotated_height * metrics.fit_scale * safe_zoom;
	return metrics;
}

void draw_viewer_image_transformed(juce::Graphics& graphics,
								   const juce::Image& image,
								   juce::Rectangle<int> slot, int quarter_turns,
								   float zoom_scale,
								   juce::Point<float> pan_offset) {
	if (!image.isValid() || slot.isEmpty())
		return;

	const ViewerImageMetrics metrics =
		calculate_viewer_image_metrics(image, slot, quarter_turns, zoom_scale);
	if (metrics.fit_scale <= 0.0f)
		return;
	const float draw_scale = metrics.fit_scale * std::max(1.0f, zoom_scale);
	const float centre_x = static_cast<float>(slot.getCentreX()) + pan_offset.x;
	const float centre_y = static_cast<float>(slot.getCentreY()) + pan_offset.y;
	const float image_width	 = static_cast<float>(image.getWidth());
	const float image_height = static_cast<float>(image.getHeight());
	juce::AffineTransform transform =
		juce::AffineTransform::translation(-image_width * 0.5f,
										   -image_height * 0.5f)
			.rotated(viewer_rotation_radians(quarter_turns))
			.scaled(draw_scale)
			.translated(centre_x, centre_y);

	juce::Graphics::ScopedSaveState saved_state{graphics};
	graphics.reduceClipRegion(slot);
	graphics.setOpacity(1.0f);
	graphics.drawImageTransformed(image, transform, false);
}
}	 // namespace

int preview_badge_width(const juce::String& text, int container_width) {
	return calculate_preview_badge_width(text, container_width);
}

void draw_preview_image_slot(juce::Graphics& graphics,
							 juce::Rectangle<int> bounds,
							 const juce::Image& image,
							 const juce::String& placeholder,
							 PreviewImageVisualState state, bool compact,
							 const localization::Localization& localization) {
	juce::Rectangle<int> slot = bounds.reduced(compact ? 3 : 6);
	graphics.setColour(juce::Colours::black.withAlpha(0.24f));
	graphics.fillRoundedRectangle(slot.toFloat(), compact ? 8.0f : 12.0f);
	graphics.setColour(outline_colour().withAlpha(0.46f));
	graphics.drawRoundedRectangle(slot.toFloat(), compact ? 8.0f : 12.0f, 1.0f);

	if (image.isValid()) {
		juce::Rectangle<int> image_area = slot.reduced(compact ? 3 : 6);
		draw_image_within_full_opacity(graphics, image, image_area);
	} else {
		graphics.setColour(panel_colour());
		graphics.fillRoundedRectangle(slot.reduced(4).toFloat(),
									  compact ? 6.0f : 10.0f);
		graphics.setColour(muted_text_colour());
		graphics.setFont(
			juce::FontOptions(compact ? 11.5f : 16.0f, juce::Font::plain));
		graphics.drawFittedText(
			preview_placeholder_text(placeholder, state, localization),
			slot.reduced(compact ? 6 : 12), juce::Justification::centred,
			compact ? 3 : 4, 0.90f);
	}

	if (!image.isValid())
		draw_preview_badge(graphics, slot, state, localization);
}

ImagePanelComponent::ImagePanelComponent(juce::Image image_value,
										 juce::String caption_value,
										 juce::String placeholder_value)
	: image(std::move(image_value))
	, caption(std::move(caption_value))
	, placeholder(std::move(placeholder_value)) {
	setOpaque(true);
	setBufferedToImage(true);
}

void ImagePanelComponent::paint(juce::Graphics& graphics) {
	graphics.fillAll(background_colour());
	draw_card_background(graphics, getLocalBounds(), surface_colour(), false);
	juce::Rectangle<int> area		  = getLocalBounds().reduced(12, 10);
	juce::Rectangle<int> caption_area = area.removeFromBottom(34);
	if (image.isValid()) {
		draw_image_within_full_opacity(graphics, image, area);
	} else {
		graphics.setColour(panel_colour());
		graphics.fillRoundedRectangle(area.toFloat(), 10.0f);
		graphics.setColour(muted_text_colour());
		graphics.setFont(juce::FontOptions(16.0f, juce::Font::plain));
		graphics.drawFittedText(placeholder, area.reduced(10),
								juce::Justification::centred, 3, 0.92f);
	}

	graphics.setColour(text_colour());
	graphics.setFont(juce::FontOptions(15.5f, juce::Font::bold));
	graphics.drawFittedText(caption, caption_area,
							juce::Justification::centredLeft, 2, 0.92f);
}

PhotoCarouselComponent::PhotoCarouselComponent(
	PhotoCarouselSlide slide_value,
	localization::Localization& localization_value,
	std::function<void(std::size_t)> select_handler,
	std::function<void()> activate_handler)
	: juce::Button(juce_text(localization_value.text(
		  localization::MessageId::PhotoActionOpenViewer)))
	, slide(std::move(slide_value))
	, localization(localization_value)
	, on_select(std::move(select_handler)) {
	setOpaque(true);
	setTitle(getButtonText());
	setDescription(juce_text(localization.photo_count(slide.count)));
	onClick = std::move(activate_handler);
	if (slide.count > 1) {
		style_text_button(previous_button);
		style_text_button(next_button);
		previous_button.setButtonText(
			juce_text(localization.text(localization::MessageId::Previous)));
		next_button.setButtonText(
			juce_text(localization.text(localization::MessageId::Next)));
		previous_button.onClick = [this] { move_selection(-1); };
		next_button.onClick		= [this] { move_selection(1); };
		addAndMakeVisible(previous_button);
		addAndMakeVisible(next_button);
	}
}

void PhotoCarouselComponent::resized() {
	if (slide.count <= 1)
		return;
	auto controls	= getLocalBounds().reduced(8).removeFromBottom(46);
	const auto side = std::min(124, controls.getWidth() * 32 / 100);
	previous_button.setBounds(controls.removeFromLeft(side));
	next_button.setBounds(controls.removeFromRight(side));
	page_indicator = controls;
}

void PhotoCarouselComponent::paintButton(juce::Graphics& graphics,
										 bool highlighted, bool down) {
	using localization::MessageId;
	graphics.fillAll(background_colour());
	draw_card_background(graphics, getLocalBounds(), panel_colour(),
						 highlighted || down || hasKeyboardFocus(false));
	auto area = getLocalBounds().reduced(8);
	if (slide.count > 1) {
		area.removeFromBottom(54);
		draw_carousel_indicator(graphics, page_indicator, slide.count,
								slide.index);
	}
	if (slide.image.isValid()) {
		graphics.setColour(background_colour().withAlpha(0.65f));
		graphics.fillRoundedRectangle(area.toFloat(), 10.0f);
		draw_image_within_full_opacity(graphics, slide.image, area);
		const auto zoom =
			area.removeFromRight(40).removeFromBottom(40).reduced(3).toFloat();
		graphics.setColour(background_colour().withAlpha(0.84f));
		graphics.fillEllipse(zoom);
		draw_icon(graphics, Icon::ZoomIn, zoom.reduced(7), text_colour());
	} else {
		const auto broken = slide.state == PreviewImageVisualState::Broken;
		const auto colour = broken ? warning_colour() : muted_text_colour();
		auto line		  = area.reduced(6, 0).withSizeKeepingCentre(
			std::min(area.getWidth() - 12, 340), 66);
		draw_icon(graphics, broken ? Icon::BrokenPhoto : Icon::Photo,
				  line.removeFromLeft(33).toFloat(), colour);
		draw_icon(graphics, Icon::Forward, line.removeFromRight(18).toFloat(),
				  muted_text_colour());
		graphics.setColour(colour);
		graphics.setFont(juce::FontOptions(15.5f, juce::Font::bold));
		graphics.drawFittedText(
			juce_text(localization.text(broken
											? MessageId::DetailsBrokenPhoto
											: MessageId::DetailsLoadingPhoto)),
			line.reduced(10, 0), juce::Justification::centredLeft, 3);
	}
}

void PhotoCarouselComponent::mouseDown(const juce::MouseEvent&) {
	tracking_pointer   = true;
	horizontal_gesture = false;
	vertical_gesture   = false;
}

void PhotoCarouselComponent::mouseDrag(const juce::MouseEvent& event) {
	if (!tracking_pointer || horizontal_gesture || vertical_gesture)
		return;

	const int distance_x = std::abs(event.getDistanceFromDragStartX());
	const int distance_y = std::abs(event.getDistanceFromDragStartY());
	if (distance_x < gesture_axis_threshold_pixels
		&& distance_y < gesture_axis_threshold_pixels) {
		return;
	}

	if (distance_x > distance_y * 2)
		horizontal_gesture = true;
	else if (distance_y >= distance_x)
		vertical_gesture = true;
}

void PhotoCarouselComponent::mouseUp(const juce::MouseEvent& event) {
	if (!tracking_pointer || !isEnabled())
		return;

	tracking_pointer	 = false;
	const int distance_x = event.getDistanceFromDragStartX();
	const int distance_y = event.getDistanceFromDragStartY();
	if (horizontal_gesture && std::abs(distance_x) >= swipe_threshold_pixels
		&& std::abs(distance_x) > std::abs(distance_y)) {
		move_selection(distance_x < 0 ? 1 : -1);
		return;
	}

	if (!vertical_gesture && std::abs(distance_x) <= tap_tolerance_pixels
		&& std::abs(distance_y) <= tap_tolerance_pixels && onClick) {
		std::function<void()> handler = onClick;
		handler();
	}
}

void PhotoCarouselComponent::move_selection(int direction) {
	if (slide.count <= 1 || !on_select)
		return;
	const auto next =
		direction < 0 ? (slide.index == 0 ? slide.count - 1 : slide.index - 1)
					  : (slide.index + 1) % slide.count;
	// The callback can synchronously replace this component.
	auto select = on_select;
	select(next);
}

void PhotoToolButton::paintButton(juce::Graphics& graphics, bool highlighted,
								  bool down) {
	auto plate = getLocalBounds().toFloat().reduced(1.0f);
	graphics.setColour(down ? selected_colour()
					   : (highlighted && isEnabled()) || hasKeyboardFocus(false)
						   ? elevated_surface_colour()
						   : surface_colour());
	graphics.fillRoundedRectangle(plate, 11.0f);
	draw_icon(
		graphics, icon, plate.withSizeKeepingCentre(22, 22),
		isEnabled() ? text_colour() : muted_text_colour().withAlpha(0.45f));
}

PhotoViewerImageComponent::PhotoViewerImageComponent(
	PhotoViewerImageModel model_value, PhotoViewerImageHandlers handlers_value,
	localization::Localization& localization_value)
	: model(std::move(model_value))
	, handlers(std::move(handlers_value))
	, zoom_scale(std::clamp(model.initial_zoom, minimum_zoom_scale,
							maximum_zoom_scale))
	, pan_offset(model.initial_pan) {
	using Message = localization::MessageId;
	setOpaque(true);
	setTitle(model.title);
	setDescription(model.placeholder);
	const auto setup = [&](PhotoButton& button, Message label,
						   std::function<void()> handler) {
		const auto text = juce_text(localization_value.text(label));
		button.setTitle(text);
		button.setName(text);
		button.setButtonText(text);
		button.setTooltip(text);
		button.onClick = std::move(handler);
		addAndMakeVisible(button);
	};
	if (model.multiple_photos && !model.confirming_delete) {
		setup(previous, Message::Previous, handlers.select_previous);
		setup(next, Message::Next, handlers.select_next);
	}
	if (has_tools()) {
		mark_guide_target(zoom_in, GuideTarget::Zoom);
		mark_guide_target(rotate_right, GuideTarget::Rotate);
		setup(rotate_left, Message::PreviewViewerRotateLeft,
			  [this] { rotate(-1); });
		setup(rotate_right, Message::PreviewViewerRotateRight,
			  [this] { rotate(1); });
		setup(zoom_out, Message::ViewerZoomOut,
			  [this] { zoom(0.5f, image_slot.toFloat().getCentre()); });
		setup(zoom_in, Message::ViewerZoomIn,
			  [this] { zoom(2.0f, image_slot.toFloat().getCentre()); });
		setup(fit, Message::ViewerFit, [this] { reset_zoom(); });
	}
	update_controls();
	refresh_viewport_drag_policy();
}

bool PhotoViewerImageComponent::has_tools() const noexcept {
	return model.image.isValid() && !model.confirming_delete;
}

int PhotoViewerImageComponent::tool_height(int width) const noexcept {
	if (!has_tools())
		return 0;
	return width >= 5 * 46 ? 54 : 104;
}

int PhotoViewerImageComponent::preferred_height(
	int width, int image_height) const noexcept {
	return image_height + tool_height(width)
		   + (model.title.isNotEmpty() ? 52 : 0);
}

void PhotoViewerImageComponent::resized() {
	auto area = getLocalBounds();
	if (model.title.isNotEmpty()) {
		caption = area.removeFromTop(46);
		if (previous.isVisible()) {
			previous.setBounds(caption.removeFromLeft(50));
			next.setBounds(caption.removeFromRight(50));
		}
		area.removeFromTop(6);
	}
	if (has_tools()) {
		auto tools		 = area.removeFromBottom(tool_height(getWidth()));
		const auto place = [](juce::Rectangle<int> row,
							  std::initializer_list<PhotoButton*> buttons) {
			const int count = static_cast<int>(buttons.size());
			const int width = std::min(70, row.getWidth() / count);
			row				= row.withSizeKeepingCentre(width * count, 46);
			for (auto* button : buttons)
				button->setBounds(row.removeFromLeft(width));
		};
		if (tools.getHeight() > 54) {
			place(tools.removeFromBottom(46), {&rotate_left, &rotate_right});
			place(tools.removeFromBottom(50), {&zoom_out, &fit, &zoom_in});
		} else {
			place(tools.removeFromBottom(46),
				  {&rotate_left, &zoom_out, &fit, &zoom_in, &rotate_right});
		}
	}
	image_slot = area.reduced(2);
	clamp_pan();
}

void PhotoViewerImageComponent::update_controls() {
	zoom_in.setEnabled(zoom_scale < maximum_zoom_scale - 0.01f);
	zoom_out.setEnabled(zoomed());
	fit.setEnabled(zoomed());
}

void PhotoViewerImageComponent::transform_changed() {
	update_controls();
	refresh_viewport_drag_policy();
	if (handlers.transform_changed)
		handlers.transform_changed(model.rotation_quarter_turns, zoom_scale,
								   pan_offset);
	repaint();
}

void PhotoViewerImageComponent::rotate(int direction) {
	model.rotation_quarter_turns =
		normalised_quarter_turns(model.rotation_quarter_turns + direction);
	reset_zoom();
}

void PhotoViewerImageComponent::zoom(float factor, juce::Point<float> anchor) {
	apply_pinch_update({.scale_factor = factor, .midpoint = anchor});
}

juce::Rectangle<float> PhotoViewerImageComponent::image_gesture_bounds() const {
	return image_slot.toFloat();
}

bool PhotoViewerImageComponent::zoomed() const noexcept {
	return zoom_scale > minimum_zoom_scale + 0.01f;
}

void PhotoViewerImageComponent::apply_pinch_update(
	const PhotoViewerPinchUpdate& update) {
	if (!model.image.isValid() || !std::isfinite(update.scale_factor)
		|| update.scale_factor <= 0.0f) {
		return;
	}

	const juce::Rectangle<float> slot		  = image_gesture_bounds();
	const ViewerImageMetrics unzoomed_metrics = calculate_viewer_image_metrics(
		model.image, slot.toNearestInt(), model.rotation_quarter_turns,
		minimum_zoom_scale);
	const PhotoViewerPinchTransform transform = apply_photo_viewer_pinch_update(
		PhotoViewerPinchTransform{.zoom_scale = zoom_scale,
								  .pan_offset = pan_offset},
		update,
		PhotoViewerPinchGeometry{
			.slot_centre	= slot.getCentre(),
			.slot			= slot,
			.unzoomed_image = {0.0f, 0.0f, unzoomed_metrics.drawn_width,
							   unzoomed_metrics.drawn_height}},
		minimum_zoom_scale, maximum_zoom_scale);
	zoom_scale = transform.zoom_scale;
	pan_offset = transform.pan_offset;
	clamp_pan();
	transform_changed();
}

void PhotoViewerImageComponent::clamp_pan() {
	if (!model.image.isValid() || !zoomed()) {
		pan_offset = {};
		return;
	}

	const auto slot					 = image_slot;
	const ViewerImageMetrics metrics = calculate_viewer_image_metrics(
		model.image, slot, model.rotation_quarter_turns, zoom_scale);
	const float maximum_x = std::max(
		0.0f,
		(metrics.drawn_width - static_cast<float>(slot.getWidth())) * 0.5f);
	const float maximum_y = std::max(
		0.0f,
		(metrics.drawn_height - static_cast<float>(slot.getHeight())) * 0.5f);
	pan_offset.x = std::clamp(pan_offset.x, -maximum_x, maximum_x);
	pan_offset.y = std::clamp(pan_offset.y, -maximum_y, maximum_y);
}

void PhotoViewerImageComponent::reset_zoom() {
	zoom_scale = minimum_zoom_scale;
	pan_offset = {};
	pinch_gesture.reset();
	tracking_pointer	 = false;
	single_pointer_index = -1;
	transform_changed();
}

void PhotoViewerImageComponent::refresh_viewport_drag_policy() {
	setViewportIgnoreDragFlag(photo_viewer_blocks_viewport_drag(
		zoomed(), tracking_pointer, pinch_gesture.active()));
}

void PhotoViewerImageComponent::paint(juce::Graphics& graphics) {
	graphics.fillAll(background_colour());
	if (model.title.isNotEmpty()) {
		graphics.setColour(text_colour());
		graphics.setFont(juce::FontOptions(16.0f, juce::Font::bold));
		graphics.drawFittedText(model.title, caption.reduced(4, 0),
								juce::Justification::centred, 2, 0.94f);
	}
	const auto slot = image_slot.toFloat();
	graphics.setColour(panel_colour());
	graphics.fillRoundedRectangle(slot, 13.0f);
	if (model.image.isValid()) {
		const juce::Graphics::ScopedSaveState saved(graphics);
		juce::Path clip;
		clip.addRoundedRectangle(slot, 13);
		graphics.reduceClipRegion(clip);
		graphics.fillAll(juce::Colours::black.withAlpha(0.52f));
		draw_viewer_image_transformed(graphics, model.image, image_slot,
									  model.rotation_quarter_turns, zoom_scale,
									  pan_offset);
		if (zoomed()) {
			auto plate =
				image_slot.reduced(10).removeFromTop(28).removeFromRight(62);
			graphics.setColour(background_colour().withAlpha(0.86f));
			graphics.fillRoundedRectangle(plate.toFloat(), 9);
			graphics.setColour(text_colour());
			graphics.setFont(juce::FontOptions(14.5f, juce::Font::bold));
			graphics.drawText(
				juce::String(juce::roundToInt(zoom_scale * 100)) + "%", plate,
				juce::Justification::centred);
		}
	} else {
		const bool broken = model.state == PreviewImageVisualState::Broken;
		const auto colour = broken ? warning_colour() : muted_text_colour();
		auto info		  = image_slot.withSizeKeepingCentre(
			std::max(1, image_slot.getWidth() - 28),
			std::min(106, image_slot.getHeight() - 12));
		draw_icon(
			graphics, broken ? Icon::BrokenPhoto : Icon::Photo,
			info.removeFromTop(42).toFloat().withSizeKeepingCentre(36, 36),
			colour);
		info.removeFromTop(6);
		graphics.setColour(colour);
		graphics.setFont(juce::FontOptions(16));
		graphics.drawFittedText(model.placeholder, info,
								juce::Justification::centredTop, 3, 0.94f);
	}
}

void PhotoViewerImageComponent::mouseDown(const juce::MouseEvent& event) {
	if (!isEnabled() || model.confirming_delete
		|| !photo_viewer_gesture_starts_in_image_slot(image_gesture_bounds(),
													  event.position)) {
		refresh_viewport_drag_policy();
		return;
	}

	if (event.source.isTouch()) {
		pinch_gesture.begin_touch(event.source.getIndex(), event.position);
		if (pinch_gesture.active()) {
			tracking_pointer	 = false;
			single_pointer_index = -1;
			horizontal_gesture	 = false;
			vertical_gesture	 = false;
			refresh_viewport_drag_policy();
			return;
		}
	}

	tracking_pointer			  = true;
	single_pointer_index		  = event.source.getIndex();
	single_pointer_start_position = event.position;
	horizontal_gesture			  = false;
	vertical_gesture			  = false;
	drag_start_pan				  = pan_offset;
	refresh_viewport_drag_policy();
}

void PhotoViewerImageComponent::mouseDrag(const juce::MouseEvent& event) {
	if (pinch_gesture.active()) {
		const std::optional<PhotoViewerPinchUpdate> update =
			pinch_gesture.update_touch(event.source.getIndex(), event.position);
		if (update.has_value())
			apply_pinch_update(*update);
		return;
	}

	if (!tracking_pointer)
		return;
	if (event.source.getIndex() != single_pointer_index)
		return;

	if (zoomed()) {
		pan_offset =
			drag_start_pan + event.position - single_pointer_start_position;
		clamp_pan();
		transform_changed();
		return;
	}

	if (horizontal_gesture || vertical_gesture)
		return;

	const int distance_x = std::abs(event.getDistanceFromDragStartX());
	const int distance_y = std::abs(event.getDistanceFromDragStartY());
	if (distance_x < gesture_axis_threshold_pixels
		&& distance_y < gesture_axis_threshold_pixels) {
		return;
	}
	if (distance_x > distance_y * 2)
		horizontal_gesture = true;
	else if (distance_y >= distance_x)
		vertical_gesture = true;
}

void PhotoViewerImageComponent::mouseUp(const juce::MouseEvent& event) {
	const int touch_index = event.source.getIndex();
	if (pinch_gesture.active()) {
		if (!pinch_gesture.tracks_touch(touch_index))
			return;

		pinch_gesture.end_touch(touch_index);
		const std::optional<PhotoViewerPinchTouch> remaining_touch =
			pinch_gesture.single_touch();
		tracking_pointer = remaining_touch.has_value();
		if (remaining_touch.has_value()) {
			single_pointer_index		  = remaining_touch->index;
			single_pointer_start_position = remaining_touch->position;
			drag_start_pan				  = pan_offset;
		} else {
			single_pointer_index = -1;
		}
		horizontal_gesture = false;
		vertical_gesture   = false;
		refresh_viewport_drag_policy();
		return;
	}
	if (event.source.isTouch())
		pinch_gesture.end_touch(touch_index);

	if (!tracking_pointer)
		return;
	if (touch_index != single_pointer_index)
		return;

	tracking_pointer	 = false;
	single_pointer_index = -1;
	refresh_viewport_drag_policy();
	if (zoomed() || !model.multiple_photos || model.confirming_delete
		|| !isEnabled())
		return;

	const int distance_x = event.getDistanceFromDragStartX();
	const int distance_y = event.getDistanceFromDragStartY();
	if (!horizontal_gesture || std::abs(distance_x) < swipe_threshold_pixels
		|| std::abs(distance_x) <= std::abs(distance_y)) {
		return;
	}
	auto action =
		distance_x < 0 ? handlers.select_next : handlers.select_previous;
	if (action)
		action();
}

void PhotoViewerImageComponent::mouseDoubleClick(
	const juce::MouseEvent& event) {
	if (!isEnabled() || !has_tools() || pinch_gesture.active()
		|| !photo_viewer_gesture_starts_in_image_slot(image_gesture_bounds(),
													  event.position))
		return;
	if (zoomed())
		reset_zoom();
	else
		zoom(2.0f, event.position);
}

namespace {
void draw_list_thumbnail(juce::Graphics& graphics, juce::Rectangle<int> area,
						 const juce::Image& image, Icon icon,
						 PreviewImageVisualState state, bool warning) {
	const auto bounds = area.toFloat();
	const bool broken = state == PreviewImageVisualState::Broken;
	if (image.isValid()) {
		const juce::Graphics::ScopedSaveState saved(graphics);
		juce::Path clip;
		clip.addRoundedRectangle(bounds, 11);
		graphics.reduceClipRegion(clip);
		graphics.setOpacity(1.0f);
		graphics.drawImage(image, bounds,
						   juce::RectanglePlacement::fillDestination);
	} else {
		graphics.setColour(broken ? warning_panel_colour() : surface_colour());
		graphics.fillRoundedRectangle(bounds, 11);
		const auto glyph = broken ? Icon::BrokenPhoto
						   : state == PreviewImageVisualState::Loading
							   ? Icon::Photo
							   : icon;
		const float side = std::min(32.0f, bounds.getWidth() * 0.6f);
		draw_icon(graphics, glyph, bounds.withSizeKeepingCentre(side, side),
				  broken				  ? warning_colour()
				  : icon == Icon::Storage ? accent_colour()
										  : muted_text_colour());
	}
	if (warning && !broken) {
		const auto badge = area.removeFromTop(22).removeFromRight(22).toFloat();
		graphics.setColour(warning_panel_colour());
		graphics.fillEllipse(badge);
		draw_icon(graphics, Icon::Warning, badge.reduced(3), warning_colour());
	}
}
}	 // namespace

PreviewCardButtonComponent::PreviewCardButtonComponent(
	PreviewCardContent content_value, juce::Colour background_value,
	localization::Localization& localization_value)
	: juce::Button(content_value.title)
	, content(std::move(content_value))
	, background(background_value) {
	setDescription(juce::StringArray{
		content.subtitle, content.metadata, content.extra,
		preview_state_badge_text(content.state, localization_value)}
					   .joinIntoString(", "));
	setOpaque(true);
	setBufferedToImage(true);
}

void PreviewCardButtonComponent::paintButton(juce::Graphics& graphics,
											 bool highlighted, bool down) {
	graphics.fillAll(background_colour());
	draw_card_background(graphics, getLocalBounds(),
						 down ? background.brighter(0.13f) : background,
						 highlighted || hasKeyboardFocus(false));
	auto area = getLocalBounds().reduced(10, 9);
	const int side =
		std::min({72, area.getHeight(), std::max(40, area.getWidth() / 4)});
	const auto thumbnail =
		area.removeFromLeft(side).withSizeKeepingCentre(side, side);
	draw_list_thumbnail(graphics, thumbnail, content.image, content.icon,
						content.state, content.media_warning);
	area.removeFromLeft(12);
	auto badge_line = area.removeFromBottom(24);
	const auto title_area =
		area.removeFromTop(content.subtitle.isEmpty() ? area.getHeight() : 23);
	graphics.setColour(isEnabled() ? text_colour() : muted_text_colour());
	graphics.setFont(juce::FontOptions(17.0f, juce::Font::bold));
	graphics.drawFittedText(content.title, title_area,
							juce::Justification::centredLeft,
							content.subtitle.isEmpty() ? 2 : 1, 0.93f);
	if (content.subtitle.isNotEmpty()) {
		const auto colour =
			content.location_warning ? warning_colour() : muted_text_colour();
		draw_icon(graphics,
				  content.location_warning ? Icon::Warning : Icon::Location,
				  area.removeFromLeft(15).toFloat(), colour);
		area.removeFromLeft(4);
		graphics.setColour(colour);
		graphics.setFont(juce::FontOptions(14.5f));
		graphics.drawFittedText(content.subtitle, area,
								juce::Justification::centredLeft, 1, 0.94f);
	}
	if (content.metadata.isNotEmpty()) {
		const auto font = juce::FontOptions(13.5f, juce::Font::bold);
		const auto badge =
			badge_line
				.removeFromLeft(
					juce::roundToInt(shaped_text_width(content.metadata, font))
					+ 18)
				.reduced(0, 1);
		graphics.setColour(content.badge_colour.withAlpha(0.13f));
		graphics.fillRoundedRectangle(badge.toFloat(), 8);
		graphics.setColour(content.badge_colour);
		graphics.setFont(font);
		graphics.drawFittedText(content.metadata, badge.reduced(3, 0),
								juce::Justification::centred, 1);
		badge_line.removeFromLeft(8);
	}
	graphics.setColour(muted_text_colour());
	graphics.setFont(juce::FontOptions(14.5f, juce::Font::bold));
	graphics.drawFittedText(content.extra, badge_line,
							juce::Justification::centredRight, 1, 0.93f);
}

void PreviewCardButtonComponent::mouseDown(const juce::MouseEvent& event) {
	touch_activation_guard.begin(event);
	juce::Button::mouseDown(event);
}

void PreviewCardButtonComponent::mouseDrag(const juce::MouseEvent& event) {
	touch_activation_guard.update(event);
	juce::Button::mouseDrag(event);
}

void PreviewCardButtonComponent::mouseUp(const juce::MouseEvent& event) {
	if (touch_activation_guard.consume_suppressed_release(event)) {
		setState(juce::Button::buttonNormal);
		return;
	}

	juce::Button::mouseUp(event);
}

CompactStorageCardButtonComponent::CompactStorageCardButtonComponent(
	CompactStorageCardContent content_value, juce::Colour background_value,
	localization::Localization& localization_value)
	: juce::Button(content_value.name)
	, content(std::move(content_value))
	, background(background_value) {
	setDescription(
		content.item_count + ", "
		+ preview_state_badge_text(content.state, localization_value));
	setOpaque(true);
	setBufferedToImage(true);
	setEnabled(content.enabled);
	onClick = [this] {
		if (content.on_activate)
			content.on_activate();
	};
}

void CompactStorageCardButtonComponent::paintButton(juce::Graphics& graphics,
													bool highlighted,
													bool down) {
	graphics.fillAll(background_colour());
	draw_card_background(graphics, getLocalBounds(),
						 down ? background.brighter(0.13f) : background,
						 highlighted || hasKeyboardFocus(false));
	auto area  = getLocalBounds().reduced(10, 8);
	auto count = area.removeFromTop(40);
	draw_list_thumbnail(graphics, count.removeFromLeft(40), content.image,
						Icon::Storage, content.state, content.warning);
	count.removeFromLeft(5);
	graphics.setColour(muted_text_colour());
	graphics.setFont(juce::FontOptions(14.0f));
	graphics.drawFittedText(content.item_count, count,
							juce::Justification::centredRight, 2, 0.93f);
	area.removeFromTop(5);
	graphics.setColour(isEnabled() ? text_colour() : muted_text_colour());
	graphics.setFont(juce::FontOptions(15.8f, juce::Font::bold));
	graphics.drawFittedText(content.name, area,
							juce::Justification::centredLeft, 2, 0.93f);
}

void CompactStorageCardButtonComponent::mouseDown(
	const juce::MouseEvent& event) {
	touch_activation_guard.begin(event);
	juce::Button::mouseDown(event);
}

void CompactStorageCardButtonComponent::mouseDrag(
	const juce::MouseEvent& event) {
	touch_activation_guard.update(event);
	juce::Button::mouseDrag(event);
}

void CompactStorageCardButtonComponent::mouseUp(const juce::MouseEvent& event) {
	if (touch_activation_guard.consume_suppressed_release(event)) {
		setState(juce::Button::buttonNormal);
		return;
	}

	juce::Button::mouseUp(event);
}

CompactStorageStripComponent::CompactStorageStripComponent(
	std::vector<CompactStorageCardContent> cards_value,
	localization::Localization& localization_value)
	: card_row(std::make_unique<juce::Component>())
	, localization(localization_value) {
	setOpaque(true);
	setBufferedToImage(true);
	viewport.setViewedComponent(card_row.get(), false);
	viewport.setScrollBarsShown(false, true, false, true);
	viewport.setScrollBarThickness(5);
	viewport.setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::nonHover);
	addAndMakeVisible(viewport);
	cards.reserve(cards_value.size());
	for (CompactStorageCardContent& card_content : cards_value) {
		std::unique_ptr<CompactStorageCardButtonComponent> card =
			std::make_unique<CompactStorageCardButtonComponent>(
				std::move(card_content), panel_colour(), localization);
		card_row->addAndMakeVisible(*card);
		cards.push_back(std::move(card));
	}
}

int CompactStorageStripComponent::preferred_height() noexcept {
	return 108;
}

void CompactStorageStripComponent::resized() {
	viewport.setBounds(getLocalBounds());
	const int card_count	= static_cast<int>(cards.size());
	const int natural_width = horizontal_padding * 2 + card_count * card_width
							  + std::max(0, card_count - 1) * card_gap;
	card_row->setSize(std::max(viewport.getWidth(), natural_width),
					  std::max(1, getHeight()));

	int x				  = horizontal_padding;
	const int card_height = std::max(1, getHeight() - vertical_padding * 2 - 4);
	for (std::unique_ptr<CompactStorageCardButtonComponent>& card : cards) {
		card->setBounds(x, vertical_padding, card_width, card_height);
		x += card_width + card_gap;
	}
}

void CompactStorageStripComponent::paint(juce::Graphics& graphics) {
	graphics.fillAll(background_colour());
}
}	 // namespace shuba::ui
