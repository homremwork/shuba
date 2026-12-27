#include "UI/AppShell/ContentComponent.hpp"

#include <algorithm>

namespace shuba::ui {
ContentComponent::ContentComponent() {
	setOpaque(true);
}

void ContentComponent::clear_rows() {
	active_begin = active_end = 0;
	rows.clear();
	if (!rebuilding)
		setSize(getWidth(), 1);
}

void ContentComponent::begin_rebuild() noexcept {
	rebuilding = true;
}

void ContentComponent::end_rebuild() {
	rebuilding = false;
	resized();
}

void ContentComponent::mark_last_row(GuideTarget target) {
	jassert(!rows.empty());
	if (!rows.empty())
		mark_guide_target(*rows.back().component, target);
}

void ContentComponent::add_field(FieldModel field) {
	auto row		 = std::make_unique<FieldComponent>(std::move(field));
	const int height = row->preferred_height() + 8;
	add_row(std::move(row), height);
}

TextRowComponent& ContentComponent::add_label(juce::String text,
													  int height,
													  juce::Colour colour,
													  bool bold) {
	std::unique_ptr<TextRowComponent> label =
		std::make_unique<TextRowComponent>(std::move(text), colour, bold);
	TextRowComponent& reference = *label;
	label->height_changed		= [this] {
		  if (!rebuilding)
			  resized();
	};
	add_measured_row(std::move(label), height);
	return reference;
}

void ContentComponent::add_detail_heading(DetailHeading heading) {
	add_measured_row(
		std::make_unique<DetailHeadingComponent>(std::move(heading)));
}

void ContentComponent::add_catalog_counts(CatalogCounts counts) {
	add_measured_row(
		std::make_unique<CatalogCountsComponent>(std::move(counts)));
}

void ContentComponent::add_properties(std::vector<Property> properties) {
	if (!properties.empty())
		add_measured_row(
			std::make_unique<PropertyGroupComponent>(std::move(properties)));
}

void ContentComponent::add_heading(SectionHeading heading) {
	const int height = heading.handler ? 48 : 41;
	add_row(std::make_unique<SectionHeadingComponent>(std::move(heading)),
			height);
}

void ContentComponent::add_empty_state(Icon icon, juce::String title,
									   juce::String hint) {
	add_row(std::make_unique<EmptyStateComponent>(icon, std::move(title),
												  std::move(hint)),
			204);
}

juce::Button& ContentComponent::add_button(const juce::String& text, int height,
										   Icon icon,
										   const juce::String& hint) {
	std::unique_ptr<RowButtonComponent> button =
		std::make_unique<RowButtonComponent>(
			text,
			icon == Icon::Warning ? warning_panel_colour() : surface_colour(),
			icon, false, hint);
	RowButtonComponent& reference = *button;
	add_measured_row(std::move(button), std::max(48, height));
	return reference;
}

PhotoCarouselComponent& ContentComponent::add_photo_carousel(
	PhotoCarouselSlide slide, localization::Localization& localization,
	std::function<void(std::size_t)> select_handler,
	std::function<void()> activate_handler, int height) {
	std::unique_ptr<PhotoCarouselComponent> carousel =
		std::make_unique<PhotoCarouselComponent>(std::move(slide), localization,
												 std::move(select_handler),
												 std::move(activate_handler));
	PhotoCarouselComponent& reference = *carousel;
	add_row(std::move(carousel), height);
	return reference;
}

PhotoViewerImageComponent& ContentComponent::add_photo_viewer_image(
	PhotoViewerImageModel model, PhotoViewerImageHandlers handlers,
	localization::Localization& localization, int height) {
	std::unique_ptr<PhotoViewerImageComponent> viewer =
		std::make_unique<PhotoViewerImageComponent>(
			std::move(model), std::move(handlers), localization);
	PhotoViewerImageComponent& reference = *viewer;
	auto* view							 = viewer.get();
	add_row(std::move(viewer), height, [view, height](int width) {
		return view->preferred_height(width, height);
	});
	return reference;
}

PreviewCardButtonComponent& ContentComponent::add_preview_card(
	PreviewCardContent content, localization::Localization& localization,
	int height) {
	std::unique_ptr<PreviewCardButtonComponent> card =
		std::make_unique<PreviewCardButtonComponent>(
			std::move(content), panel_colour(), localization);
	PreviewCardButtonComponent& reference = *card;
	add_row(std::move(card), height, {},
			[view = &reference](bool visible, bool refresh) {
		view->update_thumbnail(visible, refresh);
	});
	return reference;
}

CompactStorageStripComponent&
ContentComponent::add_compact_storage_strip(
	std::vector<CompactStorageCardContent> cards,
	localization::Localization& localization, int height) {
	std::unique_ptr<CompactStorageStripComponent> strip =
		std::make_unique<CompactStorageStripComponent>(std::move(cards),
													   localization);
	CompactStorageStripComponent& reference = *strip;
	add_row(std::move(strip), height, {},
			[view = &reference](bool visible, bool refresh) {
		view->update_thumbnail(visible, refresh);
	});
	return reference;
}

void ContentComponent::add_choices(
	ChoiceState& position, localization::Localization& localization,
	juce::String title, std::vector<ChipGridComponent::Action> options,
	int columns) {
	if (std::ranges::any_of(options, [](const auto& option) {
		return option.label.length() > 16;
	}))
		columns = 1;
	if (options.size() <= 8) {
		const int height = ChipGridComponent::preferred_height(
			static_cast<int>(options.size()), columns, title.isNotEmpty());
		add_chip_grid(std::move(title), std::move(options), columns, height);
		return;
	}
	auto choices = std::make_unique<ChoiceListComponent>(
		position, localization, std::move(title), std::move(options), columns);
	choices->height_changed = [this] {
		if (!rebuilding)
			resized();
	};
	add_measured_row(std::move(choices));
}

void ContentComponent::add_active_filters(std::vector<ActiveFilter> filters,
										  const juce::String& summary) {
	if (filters.empty())
		return;
	add_measured_row(
		std::make_unique<ActiveFiltersComponent>(std::move(filters), summary));
	mark_last_row(GuideTarget::AppliedFilters);
}

ChipGridComponent& ContentComponent::add_chip_grid(
	juce::String title, std::vector<ChipGridComponent::Action> actions,
	int column_count, int height) {
	std::unique_ptr<ChipGridComponent> grid =
		std::make_unique<ChipGridComponent>(std::move(title),
											std::move(actions), column_count);
	ChipGridComponent& reference = *grid;
	add_row(std::move(grid), height);
	return reference;
}

TagRowEditorComponent& ContentComponent::add_tag_editor_row(
	std::size_t row_index, const domain::TagRow& tag,
	localization::Localization& localization,
	std::function<void(std::size_t, domain::TagRow)> change_handler,
	std::function<void(std::size_t)> remove_handler, int height, bool enabled) {
	std::unique_ptr<TagRowEditorComponent> row =
		std::make_unique<TagRowEditorComponent>(
			row_index, tag, localization, std::move(change_handler),
			std::move(remove_handler), enabled);
	TagRowEditorComponent& reference = *row;
	add_row(std::move(row), height);
	return reference;
}

juce::ToggleButton& ContentComponent::add_toggle(
	const juce::String& text, bool state, int height) {
	std::unique_ptr<TouchSafeToggleButton> toggle =
		std::make_unique<TouchSafeToggleButton>(text);
	TouchSafeToggleButton& reference = *toggle;
	toggle->setToggleState(state, juce::dontSendNotification);
	toggle->setColour(juce::ToggleButton::textColourId, text_colour());
	toggle->setColour(juce::ToggleButton::tickColourId, accent_colour());
	add_row(std::move(toggle), height);
	return reference;
}

void ContentComponent::resized() {
	juce::Rectangle<int> bounds = getLocalBounds().reduced(6, 4);
	int y						= bounds.getY();
	const int width				= bounds.getWidth();
	for (Row& row : rows) {
		const auto height = row.measure
								? std::max(row.height, row.measure(width) + 8)
								: row.height;
		row.component->setBounds(bounds.getX(), y, width, height - 4);
		y += height;
	}
	setSize(std::max(1, getWidth()), std::max(1, y + 8));
	update_visible_thumbnails(false);
}

void ContentComponent::moved() {
	update_visible_thumbnails(false);
}

void ContentComponent::refresh_thumbnails() {
	update_visible_thumbnails(true);
}

void ContentComponent::release_thumbnails() {
	for (std::size_t i = active_begin; i < active_end; ++i)
		if (rows[i].thumbnail)
			rows[i].thumbnail(false, false);
	active_begin = active_end = 0;
}

void ContentComponent::update_visible_thumbnails(bool refresh) {
	if (rebuilding)
		return;
	// Keep an extra row on either side of the visible content. The rows are
	// laid out in order, so even a long list needs just two binary searches.
	constexpr int overscan = 120;
	const auto first	   = std::ranges::lower_bound(
		  rows, -getY() - overscan, {},
		  [](const Row& row) { return row.component->getBottom(); });
	const auto last = std::ranges::upper_bound(
		rows, -getY() + viewport_height_hint_value + overscan, {},
		[](const Row& row) { return row.component->getY(); });
	const auto start = static_cast<std::size_t>(first - rows.begin());
	const auto end	 = static_cast<std::size_t>(last - rows.begin());
	if (!refresh && active_begin == start && active_end == end)
		return;
	for (std::size_t i = active_begin; i < active_end; ++i)
		if ((i < start || i >= end) && rows[i].thumbnail)
			rows[i].thumbnail(false, false);
	for (std::size_t i = start; i < end; ++i)
		if ((refresh || i < active_begin || i >= active_end)
			&& rows[i].thumbnail)
			rows[i].thumbnail(true, refresh);
	active_begin = start;
	active_end	 = end;
}

void ContentComponent::paint(juce::Graphics& graphics) {
	graphics.fillAll(background_colour());
}

void ContentComponent::set_viewport_height_hint(int height) {
	const auto next = std::max(1, height);
	if (next == viewport_height_hint_value)
		return;
	viewport_height_hint_value = next;
	// Showing or hiding the keyboard can change only the viewport height,
	// leaving the content's width, height and position untouched.
	update_visible_thumbnails(false);
}

int ContentComponent::viewport_height_hint() const noexcept {
	return viewport_height_hint_value;
}

void ContentComponent::add_row(std::unique_ptr<juce::Component> component,
							   int height, std::function<int(int)> measure,
							   std::function<void(bool, bool)> thumbnail) {
	addAndMakeVisible(*component);
	rows.push_back(Row{.component = std::move(component),
					   .height	  = height,
					   .measure	  = std::move(measure),
					   .thumbnail = std::move(thumbnail)});
	if (!rebuilding)
		resized();
}
}	 // namespace shuba::ui
