#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "UI/View/Primitives/Icons.hpp"
#include "UI/View/Primitives/PhotoViewerPinchGesture.hpp"
#include "UI/View/Primitives/TouchGuards.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace shuba::localization {
class Localization;
}

namespace shuba::ui {
enum class PreviewImageVisualState : std::uint8_t {
	Empty,
	Loading,
	Loaded,
	Broken,
	Staged,
};

[[nodiscard]] int preview_badge_width(const juce::String& text,
									  int container_width);

class PhotoToolButton : public juce::TextButton {
public:
	explicit PhotoToolButton(Icon icon_value) : icon(icon_value) {}
	void set_action_label(const juce::String& text);
	void paintButton(juce::Graphics& graphics, bool highlighted,
					 bool down) override;

private:
	Icon icon;
};

using PhotoButton = TouchSafeButton<PhotoToolButton>;

struct PhotoCarouselSlide final {
	juce::Image image;
	PreviewImageVisualState state{PreviewImageVisualState::Loading};
	std::size_t index{};
	std::size_t count{};
	juce::String caption;
	juce::String description;
	juce::String placeholder;
};

class PhotoCarouselComponent final : public juce::Button {
public:
	PhotoCarouselComponent(PhotoCarouselSlide slide_value,
						   localization::Localization& localization_value,
						   std::function<void(std::size_t)> select_handler,
						   std::function<void()> activate_handler);

	[[nodiscard]] std::size_t selected_index() const noexcept {
		return slide.index;
	}
	[[nodiscard]] std::size_t slide_count() const noexcept {
		return slide.count;
	}
	void resized() override;
	void paintButton(juce::Graphics& graphics, bool highlighted,
					 bool down) override;

private:
	void mouseDown(const juce::MouseEvent& event) override;
	void mouseDrag(const juce::MouseEvent& event) override;
	void mouseUp(const juce::MouseEvent& event) override;
	void move_selection(int direction);

	static constexpr int gesture_axis_threshold_pixels = 14;
	static constexpr int swipe_threshold_pixels		   = 42;
	static constexpr int tap_tolerance_pixels		   = 8;

	PhotoCarouselSlide slide;
	localization::Localization& localization;
	std::function<void(std::size_t)> on_select;
	PhotoButton previous_button{Icon::Back};
	PhotoButton next_button{Icon::Forward};
	juce::Rectangle<int> page_indicator;
	bool tracking_pointer{};
	bool horizontal_gesture{};
	bool vertical_gesture{};
};

struct PhotoViewerImageModel final {
	juce::Image image;
	juce::String title;
	juce::String placeholder;
	PreviewImageVisualState state{PreviewImageVisualState::Loading};
	int rotation_quarter_turns{};
	float initial_zoom{1.0f};
	juce::Point<float> initial_pan;
	bool multiple_photos{};
	bool confirming_delete{};
};

struct PhotoViewerImageHandlers final {
	std::function<void()> select_previous;
	std::function<void()> select_next;
	std::function<void(int, float, juce::Point<float>)> transform_changed;
};

class PhotoViewerImageComponent final : public juce::Component {
public:
	PhotoViewerImageComponent(PhotoViewerImageModel model_value,
							  PhotoViewerImageHandlers handlers_value,
							  localization::Localization& localization_value);
	[[nodiscard]] int preferred_height(int width,
									   int image_height) const noexcept;
	void resized() override;
	void paint(juce::Graphics& graphics) override;

private:
	void rotate(int direction);
	void zoom(float factor, juce::Point<float> anchor);
	void update_controls();
	void transform_changed();
	[[nodiscard]] bool has_tools() const noexcept;
	[[nodiscard]] int tool_height(int width) const noexcept;
	void mouseDown(const juce::MouseEvent& event) override;
	void mouseDrag(const juce::MouseEvent& event) override;
	void mouseUp(const juce::MouseEvent& event) override;
	void mouseDoubleClick(const juce::MouseEvent& event) override;

	[[nodiscard]] juce::Rectangle<float> image_gesture_bounds() const;
	[[nodiscard]] bool zoomed() const noexcept;
	void apply_pinch_update(const PhotoViewerPinchUpdate& update);
	void clamp_pan();
	void reset_zoom();
	void refresh_viewport_drag_policy();

	static constexpr int gesture_axis_threshold_pixels = 14;
	static constexpr int swipe_threshold_pixels		   = 42;
	static constexpr float minimum_zoom_scale		   = 1.0f;
	static constexpr float maximum_zoom_scale		   = 4.0f;

	PhotoViewerImageModel model;
	PhotoViewerImageHandlers handlers;
	PhotoButton previous{Icon::Back};
	PhotoButton next{Icon::Forward};
	PhotoButton rotate_left{Icon::RotateLeft};
	PhotoButton rotate_right{Icon::RotateRight};
	PhotoButton zoom_in{Icon::ZoomIn};
	PhotoButton zoom_out{Icon::ZoomOut};
	PhotoButton fit{Icon::Fit};
	juce::Rectangle<int> image_slot;
	juce::Rectangle<int> caption;
	float zoom_scale{minimum_zoom_scale};
	juce::Point<float> pan_offset;
	juce::Point<float> drag_start_pan;
	juce::Point<float> single_pointer_start_position;
	PhotoViewerPinchGesture pinch_gesture;
	int single_pointer_index{-1};
	bool tracking_pointer{};
	bool horizontal_gesture{};
	bool vertical_gesture{};
};

struct ImagePreviewRenderState final {
	juce::Image image;
	juce::String placeholder;
	PreviewImageVisualState state{PreviewImageVisualState::Loading};
};

using ThumbnailLoader = std::function<ImagePreviewRenderState()>;

struct PreviewCardContent final {
	juce::Image image;
	juce::String title;
	juce::String subtitle;
	juce::String metadata;
	juce::String extra;
	Icon icon{Icon::Item};
	juce::Colour badge_colour;
	bool location_warning{};
	bool media_warning{};
	juce::String placeholder;
	PreviewImageVisualState state{PreviewImageVisualState::Loading};
	ThumbnailLoader load_thumbnail;
};

class PreviewCardButtonComponent final : public juce::Button {
public:
	PreviewCardButtonComponent(PreviewCardContent content_value,
							   juce::Colour background_value,
							   localization::Localization& localization_value);

	void update_thumbnail(bool visible, bool refresh);
	[[nodiscard]] bool has_thumbnail() const noexcept {
		return content.image.isValid();
	}

	void paintButton(juce::Graphics& graphics, bool highlighted,
					 bool down) override;

private:
	void mouseDown(const juce::MouseEvent& event) override;
	void mouseDrag(const juce::MouseEvent& event) override;
	void mouseUp(const juce::MouseEvent& event) override;

	PreviewCardContent content;
	localization::Localization& localization;
	bool thumbnail_visible{};
	juce::Colour background;
	TouchScrollActivationGuard touch_activation_guard;
};

struct CompactStorageCardContent final {
	juce::Image image;
	juce::String name;
	juce::String item_count;
	bool warning{};
	juce::String placeholder;
	PreviewImageVisualState state{PreviewImageVisualState::Loading};
	std::function<void()> on_activate;
	bool enabled{true};
	ThumbnailLoader load_thumbnail;
};

class CompactStorageCardButtonComponent final : public juce::Button {
public:
	CompactStorageCardButtonComponent(
		CompactStorageCardContent content_value, juce::Colour background_value,
		localization::Localization& localization_value);

	void update_thumbnail(bool visible, bool refresh);
	[[nodiscard]] bool has_thumbnail() const noexcept {
		return content.image.isValid();
	}

	void paintButton(juce::Graphics& graphics, bool highlighted,
					 bool down) override;

private:
	void mouseDown(const juce::MouseEvent& event) override;
	void mouseDrag(const juce::MouseEvent& event) override;
	void mouseUp(const juce::MouseEvent& event) override;

	CompactStorageCardContent content;
	localization::Localization& localization;
	bool thumbnail_visible{};
	juce::Colour background;
	TouchScrollActivationGuard touch_activation_guard;
};

class CompactStorageStripComponent final : public juce::Component {
public:
	explicit CompactStorageStripComponent(
		std::vector<CompactStorageCardContent> cards_value,
		localization::Localization& localization_value);

	[[nodiscard]] static int preferred_height() noexcept;

	void update_thumbnail(bool visible, bool refresh);
	void resized() override;
	void paint(juce::Graphics& graphics) override;

private:
	struct StripViewport final : juce::Viewport {
		using juce::Viewport::Viewport;
		std::function<void()> changed;
		void visibleAreaChanged(const juce::Rectangle<int>&) override {
			if (changed)
				changed();
		}
	};
	void update_visible_cards(bool refresh);
	bool strip_visible{};

	static constexpr int horizontal_padding = 0;
	static constexpr int vertical_padding	= 1;
	static constexpr int card_width			= 150;
	static constexpr int card_gap			= 8;

	std::unique_ptr<juce::Component> card_row;
	std::vector<std::unique_ptr<CompactStorageCardButtonComponent>> cards;
	localization::Localization& localization;
	StripViewport viewport{"storage-strip-viewport"};
};
}	 // namespace shuba::ui
