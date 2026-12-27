#include "UI/View/Primitives/Previews.hpp"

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

	if (count <= 7U) {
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
	std::vector<PhotoCarouselSlide> slides_value,
	std::size_t selected_index_value,
	localization::Localization& localization_value,
	std::function<void(std::size_t)> select_handler,
	std::function<void()> activate_handler)
	: slides(std::move(slides_value))
	, localization(localization_value)
	, on_select(std::move(select_handler))
	, on_activate(std::move(activate_handler)) {
	setOpaque(true);
	setBufferedToImage(true);
	if (!slides.empty())
		selected_slide_index =
			std::min(selected_index_value, slides.size() - 1U);
	style_text_button(previous_button);
	style_text_button(next_button);
	style_text_button(slide_action_button);
	previous_button.setButtonText(
		juce_text(localization.text(localization::MessageId::Previous)));
	next_button.setButtonText(
		juce_text(localization.text(localization::MessageId::Next)));
	previous_button.onClick		= [this] { move_selection(-1); };
	next_button.onClick			= [this] { move_selection(1); };
	slide_action_button.onClick = [this] {
		const PhotoCarouselSlide* slide = selected_slide();
		if (slide != nullptr && slide->action_handler)
			slide->action_handler();
	};
	addAndMakeVisible(previous_button);
	addAndMakeVisible(next_button);
	addAndMakeVisible(slide_action_button);
	refresh_controls();
}

std::size_t PhotoCarouselComponent::selected_index() const noexcept {
	return selected_slide_index;
}

std::size_t PhotoCarouselComponent::slide_count() const noexcept {
	return slides.size();
}

void PhotoCarouselComponent::resized() {
	juce::Rectangle<int> area	  = getLocalBounds().reduced(12, 10);
	juce::Rectangle<int> controls = area.removeFromBottom(38);
	const int side_width = std::max(1, std::min(112, controls.getWidth() / 3));
	previous_button.setBounds(controls.removeFromLeft(side_width).reduced(2));
	next_button.setBounds(controls.removeFromRight(side_width).reduced(2));
	if (slide_action_button.isVisible()) {
		const int action_width =
			std::max(1, std::min(136, controls.getWidth()));
		slide_action_button.setBounds(
			controls
				.withSizeKeepingCentre(action_width,
									   std::max(1, controls.getHeight()))
				.reduced(2));
	} else {
		slide_action_button.setBounds(0, 0, 0, 0);
	}
}

void PhotoCarouselComponent::paint(juce::Graphics& graphics) {
	graphics.fillAll(background_colour());
	draw_card_background(graphics, getLocalBounds(), surface_colour(), false);

	juce::Rectangle<int> area	  = getLocalBounds().reduced(12, 10);
	juce::Rectangle<int> controls = area.removeFromBottom(38);
	area.removeFromBottom(4);
	juce::Rectangle<int> caption_area = area.removeFromBottom(44);
	juce::Rectangle<int> image_area	  = area;

	const PhotoCarouselSlide* slide = selected_slide();
	if (slide == nullptr) {
		draw_preview_image_slot(graphics, image_area, {}, {},
								PreviewImageVisualState::Empty, false,
								localization);
		graphics.setColour(text_colour());
		graphics.setFont(juce::FontOptions(15.5f, juce::Font::bold));
		graphics.drawFittedText(
			localization.text(localization::MessageId::PreviewStateEmpty),
			caption_area, juce::Justification::centredLeft, 1, 0.90f);
		return;
	}

	draw_preview_image_slot(graphics, image_area, slide->image,
							slide->placeholder, slide->state, false,
							localization);

	juce::Rectangle<int> title_line = caption_area.removeFromTop(22);
	juce::Rectangle<int> count_area = title_line.removeFromRight(82);
	juce::String title = slide->title.isEmpty()
							 ? juce_text(localization.text(
								   localization::MessageId::PreviewViewerTitle))
							 : slide->title;
	graphics.setColour(text_colour());
	graphics.setFont(juce::FontOptions(15.5f, juce::Font::bold));
	graphics.drawFittedText(title, title_line, juce::Justification::centredLeft,
							1, 0.90f);
	graphics.setColour(muted_text_colour());
	graphics.setFont(juce::FontOptions(13.0f, juce::Font::plain));
	graphics.drawFittedText(
		juce::String(static_cast<int>(selected_slide_index + 1U)) + " / "
			+ juce::String(static_cast<int>(slides.size())),
		count_area, juce::Justification::centredRight, 1, 0.90f);
	graphics.drawFittedText(slide->caption, caption_area,
							juce::Justification::centredLeft, 2, 0.88f);

	const int side_width = std::max(1, std::min(112, controls.getWidth() / 3));
	controls.removeFromLeft(side_width);
	controls.removeFromRight(side_width);
	if (!slide_action_button.isVisible())
		draw_carousel_indicator(graphics, controls, slides.size(),
								selected_slide_index);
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
	if (!tracking_pointer)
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
		&& std::abs(distance_y) <= tap_tolerance_pixels && on_activate) {
		std::function<void()> handler = on_activate;
		handler();
	}
}

const PhotoCarouselSlide* PhotoCarouselComponent::selected_slide()
	const noexcept {
	if (slides.empty() || selected_slide_index >= slides.size())
		return nullptr;
	return &slides[selected_slide_index];
}

void PhotoCarouselComponent::move_selection(int direction) {
	if (slides.size() <= 1U)
		return;

	const std::size_t next_index =
		direction < 0 ? (selected_slide_index == 0U ? slides.size() - 1U
													: selected_slide_index - 1U)
					  : (selected_slide_index + 1U) % slides.size();
	select_slide(next_index);
}

void PhotoCarouselComponent::select_slide(std::size_t slide_index) {
	if (slide_index >= slides.size() || slide_index == selected_slide_index)
		return;

	selected_slide_index = slide_index;
	refresh_controls();
	resized();
	repaint();
	std::function<void(std::size_t)> handler = on_select;
	if (handler)
		handler(selected_slide_index);
}

void PhotoCarouselComponent::refresh_controls() {
	const bool multiple_slides = slides.size() > 1U;
	previous_button.setEnabled(multiple_slides);
	next_button.setEnabled(multiple_slides);
	const PhotoCarouselSlide* slide = selected_slide();
	const bool has_action = slide != nullptr && !slide->action_label.isEmpty()
							&& static_cast<bool>(slide->action_handler);
	slide_action_button.setVisible(has_action);
	if (has_action) {
		slide_action_button.setButtonText(slide->action_label);
		slide_action_button.setEnabled(slide->action_enabled);
	}
}

PhotoViewerImageComponent::PhotoViewerImageComponent(
	PhotoViewerImageModel model_value, PhotoViewerImageHandlers handlers_value,
	localization::Localization& localization_value)
	: model(std::move(model_value))
	, handlers(std::move(handlers_value))
	, localization(localization_value) {
	setOpaque(true);
	setBufferedToImage(true);
	refresh_viewport_drag_policy();
}

PhotoViewerImageComponent::Layout PhotoViewerImageComponent::calculate_layout()
	const {
	Layout layout;
	juce::Rectangle<int> area = getLocalBounds().reduced(8, 8);
	layout.caption			  = area.removeFromBottom(58);
	area.removeFromBottom(4);
	layout.image = area;
	return layout;
}

juce::Rectangle<float> PhotoViewerImageComponent::image_gesture_bounds() const {
	return calculate_layout().image.reduced(8).toFloat();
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
	refresh_viewport_drag_policy();
	repaint();
}

void PhotoViewerImageComponent::clamp_pan() {
	if (!model.image.isValid() || !zoomed()) {
		pan_offset = {};
		return;
	}

	const Layout layout				 = calculate_layout();
	const juce::Rectangle<int> slot	 = layout.image.reduced(8);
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
	refresh_viewport_drag_policy();
	repaint();
}

void PhotoViewerImageComponent::refresh_viewport_drag_policy() {
	setViewportIgnoreDragFlag(photo_viewer_blocks_viewport_drag(
		zoomed(), tracking_pointer, pinch_gesture.active()));
}

void PhotoViewerImageComponent::paint(juce::Graphics& graphics) {
	graphics.fillAll(background_colour());
	draw_card_background(graphics, getLocalBounds(), surface_colour(), false);
	const Layout layout		  = calculate_layout();
	juce::Rectangle<int> slot = layout.image.reduced(8);
	graphics.setColour(juce::Colours::black.withAlpha(0.42f));
	graphics.fillRoundedRectangle(slot.toFloat(), 14.0f);
	graphics.setColour(outline_colour().withAlpha(0.62f));
	graphics.drawRoundedRectangle(slot.toFloat(), 14.0f, 1.0f);

	if (model.image.isValid()) {
		draw_viewer_image_transformed(graphics, model.image, slot.reduced(6),
									  model.rotation_quarter_turns, zoom_scale,
									  pan_offset);
	} else {
		graphics.setColour(panel_colour());
		graphics.fillRoundedRectangle(slot.reduced(6).toFloat(), 11.0f);
		graphics.setColour(muted_text_colour());
		graphics.setFont(juce::FontOptions(17.0f, juce::Font::plain));
		graphics.drawFittedText(
			preview_placeholder_text(model.placeholder, model.state,
									 localization),
			slot.reduced(16), juce::Justification::centred, 4, 0.92f);
		draw_preview_badge(graphics, slot, model.state, localization);
	}

	juce::Rectangle<int> caption	= layout.caption.reduced(6, 0);
	juce::Rectangle<int> title_line = caption.removeFromTop(22);
	juce::Rectangle<int> state_line = caption.removeFromBottom(18);
	graphics.setColour(text_colour());
	graphics.setFont(juce::FontOptions(15.5f, juce::Font::bold));
	graphics.drawFittedText(
		model.title.isEmpty()
			? juce_text(localization.text(
				  localization::MessageId::PreviewViewerTitle))
			: model.title,
		title_line, juce::Justification::centredLeft, 1, 0.90f);
	graphics.setColour(muted_text_colour());
	graphics.setFont(juce::FontOptions(12.8f, juce::Font::plain));
	graphics.drawFittedText(model.caption, caption,
							juce::Justification::centredLeft, 2, 0.88f);
	juce::String state_text =
		zoomed() ? juce_text(localization.preview_viewer_zoom_hint(zoom_scale))
				 : juce_text(localization.text(
					   localization::MessageId::PreviewViewerGestureHint));
	graphics.drawFittedText(state_text, state_line,
							juce::Justification::centredLeft, 1, 0.88f);
}

void PhotoViewerImageComponent::mouseDown(const juce::MouseEvent& event) {
	if (!photo_viewer_gesture_starts_in_image_slot(image_gesture_bounds(),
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
		repaint();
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
	if (zoomed())
		return;

	const int distance_x = event.getDistanceFromDragStartX();
	const int distance_y = event.getDistanceFromDragStartY();
	if (!horizontal_gesture || std::abs(distance_x) < swipe_threshold_pixels
		|| std::abs(distance_x) <= std::abs(distance_y)) {
		return;
	}
	if (distance_x < 0) {
		if (handlers.select_next)
			handlers.select_next();
	} else if (handlers.select_previous) {
		handlers.select_previous();
	}
}

void PhotoViewerImageComponent::mouseDoubleClick(const juce::MouseEvent&) {
	if (!model.image.isValid() || pinch_gesture.active())
		return;

	if (zoomed()) {
		reset_zoom();
		return;
	}

	zoom_scale = 2.0f;
	pan_offset = {};
	clamp_pan();
	refresh_viewport_drag_policy();
	repaint();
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
