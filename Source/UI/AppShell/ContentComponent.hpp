#pragma once

#include "Domain/Domain.hpp"
#include "UI/View/GuideTarget.hpp"

#include "UI/View/Primitives/ChoiceList.hpp"
#include "UI/View/Primitives/Field.hpp"
#include "UI/View/Primitives/Forms.hpp"
#include "UI/View/Primitives/Palette.hpp"
#include "UI/View/Primitives/Previews.hpp"
#include "UI/View/Primitives/Rows.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cstddef>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace shuba::ui {
class ContentComponent final : public juce::Component {
public:
	ContentComponent();

	void clear_rows();
	void moved() override;
	void refresh_thumbnails();
	void release_thumbnails();
	void mark_last_row(GuideTarget target);
	void begin_rebuild() noexcept;
	void end_rebuild();

	void add_field(FieldModel field);
	TextRowComponent& add_label(juce::String text, int height,
								juce::Colour colour = panel_colour(),
								bool bold			= false);
	void add_heading(SectionHeading heading);
	void add_detail_heading(DetailHeading heading);
	void add_catalog_counts(CatalogCounts counts);
	void add_properties(const std::vector<Property>& properties);
	void add_empty_state(Icon icon, juce::String title, juce::String hint);
	juce::Button& add_button(const juce::String& text, int height,
							 Icon icon				  = Icon::None,
							 const juce::String& hint = {});
	PhotoCarouselComponent& add_photo_carousel(
		PhotoCarouselSlide slide, localization::Localization& localization,
		std::function<void(std::size_t)> select_handler,
		std::function<void()> activate_handler, int height);
	PhotoViewerImageComponent& add_photo_viewer_image(
		PhotoViewerImageModel model, PhotoViewerImageHandlers handlers,
		localization::Localization& localization, int height);
	PreviewCardButtonComponent& add_preview_card(
		PreviewCardContent content, localization::Localization& localization,
		int height);
	CompactStorageStripComponent& add_compact_storage_strip(
		std::vector<CompactStorageCardContent> cards,
		localization::Localization& localization, int height);
	void add_choices(ChoiceState& position,
					 localization::Localization& localization,
					 juce::String title,
					 std::vector<ChipGridComponent::Action> options,
					 int columns);
	void add_active_filters(std::vector<ActiveFilter> filters,
							const juce::String& summary);
	ChipGridComponent& add_chip_grid(
		juce::String title, std::vector<ChipGridComponent::Action> actions,
		int column_count, int height);
	TagRowEditorComponent& add_tag_editor_row(
		std::size_t row_index, const domain::TagRow& tag,
		localization::Localization& localization,
		std::function<void(std::size_t, domain::TagRow)> change_handler,
		std::function<void(std::size_t)> remove_handler, int height,
		bool enabled = true);
	juce::ToggleButton& add_toggle(const juce::String& text, bool state,
								   int height);
	void resized() override;
	void paint(juce::Graphics& graphics) override;
	void set_viewport_height_hint(int height);
	[[nodiscard]] int viewport_height_hint() const noexcept;

private:
	template<typename T>
	T& add_measured_row(std::unique_ptr<T> component, int minimum_height = 0) {
		auto* view = component.get();
		return add_row(std::move(component), minimum_height, [view](int width) {
			return view->preferred_height(width);
		});
	}

	struct Row final {
		std::unique_ptr<juce::Component> component;
		int height{};
		std::function<int(int)> measure;
		std::function<void(bool, bool)> thumbnail;
	};

	template<typename T>
	T& add_row(std::unique_ptr<T>&& component, int height,
			   std::function<int(int)> measure			 = {},
			   std::function<void(bool, bool)> thumbnail = {}) {
		auto* view = component.get();
		append_row({.component = std::move(component),
					.height	   = height,
					.measure   = std::move(measure),
					.thumbnail = std::move(thumbnail)});
		return *view;
	}
	void append_row(Row row);

	void update_visible_thumbnails(bool refresh);
	std::size_t active_begin{};
	std::size_t active_end{};
	std::vector<Row> rows;
	bool rebuilding{};
	int viewport_height_hint_value{620};
};
}	 // namespace shuba::ui
