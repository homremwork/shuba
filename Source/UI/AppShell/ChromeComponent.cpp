#include "UI/AppShell/ChromeComponent.hpp"

#include "Localization/Facade.hpp"
#include "UI/View/GuideTarget.hpp"
#include "UI/View/Primitives/Palette.hpp"

#include <algorithm>
#include <array>
#include <utility>

namespace shuba::ui {
namespace {
using Destination = RootDestination;
using Message	  = localization::MessageId;

[[nodiscard]] bool is_form(Destination destination) {
	return destination == Destination::ItemForm
		   || destination == Destination::StorageForm
		   || destination == Destination::Settings;
}

[[nodiscard]] bool is_detail(Destination destination) {
	return destination == Destination::ItemDetail
		   || destination == Destination::StorageDetail
		   || destination == Destination::PhotoViewer
		   || destination == Destination::BackupRecovery;
}

void set_label(juce::TextButton& button, const juce::String& label) {
	button.setButtonText(label);
	button.setTitle(label);
	button.setName(label);
}

void style_primary(juce::TextButton& button) {
	button.setColour(juce::TextButton::buttonColourId, accent_colour());
	button.setColour(juce::TextButton::textColourOffId, background_colour());
}
}	 // namespace

ChromeComponent::SymbolButton::SymbolButton(Icon icon_value,
											ButtonStyle style_value)
	: icon(icon_value), style(style_value) {}

void ChromeComponent::SymbolButton::paintButton(juce::Graphics& graphics,
												bool highlighted, bool down) {
	const bool selected = getToggleState();
	const auto area		= getLocalBounds().toFloat();
	const auto foreground =
		(selected ? accent_colour() : muted_text_colour())
			.withMultipliedAlpha(isEnabled() ? 1.0f : 0.45f);
	const bool hovered = highlighted && isEnabled();
	if (style == ButtonStyle::Navigation) {
		const float height = getHeight() < 54 ? 26.0f : 31.0f;
		const auto plate =
			area.withSizeKeepingCentre(juce::jmin(58.0f, area.getWidth() - 6),
									   height)
				.withY(3);
		if (selected || hovered || down) {
			graphics.setColour(down		  ? elevated_surface_colour()
							   : selected ? selected_colour()
										  : surface_colour());
			graphics.fillRoundedRectangle(plate, height * 0.5f);
		}
		draw_icon(graphics, icon, plate.withSizeKeepingCentre(22, 22),
				  foreground);
		graphics.setFont(juce::FontOptions(
			14.0f, selected ? juce::Font::bold : juce::Font::plain));
		graphics.setColour(foreground);
		graphics.drawFittedText(getButtonText(),
								getLocalBounds().withTrimmedTop(
									juce::roundToInt(plate.getBottom()) + 1),
								juce::Justification::centred, 1, 0.88f);
	} else {
		const bool filter = style == ButtonStyle::Filter;
		const auto plate  = area.reduced(filter ? 0.5f : 3.0f);
		if (filter || hovered || down) {
			graphics.setColour(down		  ? elevated_surface_colour()
							   : selected ? selected_colour()
										  : surface_colour());
			graphics.fillRoundedRectangle(plate, 14.0f);
		}
		const auto ink	 = filter && selected ? accent_colour()
						   : isEnabled()	  ? text_colour()
										 : muted_text_colour().withAlpha(0.55f);
		const float side = icon == Icon::Close ? 18.0f : 23.0f;
		auto symbol		 = area.withSizeKeepingCentre(side, side);
		if (filter && getWidth() > 68) {
			symbol.setX(12);
			graphics.setFont(juce::FontOptions(15.0f, juce::Font::bold));
			graphics.setColour(ink);
			graphics.drawFittedText(
				getButtonText(),
				getLocalBounds().withTrimmedLeft(41).withTrimmedRight(10),
				juce::Justification::centredLeft, 1, 0.92f);
		}
		draw_icon(graphics, icon, symbol, ink);
		if (filter && selected) {
			graphics.setColour(warning_colour());
			graphics.fillEllipse(area.getRight() - 11, 6, 6, 6);
		}
	}
	if (hasKeyboardFocus(false) && isEnabled()) {
		graphics.setColour(accent_colour());
		graphics.drawRoundedRectangle(area.reduced(1), 13, 1.5f);
	}
}

ChromeComponent::ChromeComponent(Callbacks callbacks_value,
								 localization::Localization& localization_value)
	: callbacks(std::move(callbacks_value)), localization(localization_value) {
	setOpaque(false);
	const auto text = [this](Message id) {
		return juce_text(localization.text(id));
	};
	title_label.setJustificationType(juce::Justification::centredLeft);
	title_label.setColour(juce::Label::textColourId, text_colour());
	title_label.setBorderSize({});
	title_label.setMinimumHorizontalScale(0.9f);
	addAndMakeVisible(title_label);
	demo_label = text(Message::DemoBadge);
	catalog_draft_count_label.setJustificationType(
		juce::Justification::centredRight);
	catalog_draft_count_label.setColour(juce::Label::textColourId,
										accent_colour());
	catalog_draft_count_label.setMinimumHorizontalScale(0.9f);
	catalog_draft_count_label.setFont(
		juce::FontOptions(16.0f, juce::Font::bold));
	addChildComponent(catalog_draft_count_label);

	update_search(catalog_search_editor, text(Message::SearchCatalog),
				  callbacks.catalog_search_changed);
	update_search(storage_search_editor, text(Message::SearchStorages),
				  callbacks.storage_search_changed);
	const auto add = [this, &text](juce::TextButton& button, Message label,
								   std::function<void()> action) {
		set_label(button, text(label));
		button.onClick = std::move(action);
		style_text_button(button);
		addChildComponent(button);
	};
	add(back_button, Message::Back, [this] {
		if (supports_filters(current_model.destination)
			&& current_model.catalog_filter_panel_visible) {
			if (callbacks.catalog_close_filters)
				callbacks.catalog_close_filters();
		} else if (callbacks.back) {
			callbacks.back();
		}
	});
	add(catalog_clear_button, Message::Clear, callbacks.catalog_clear);
	add(storage_clear_button, Message::StorageClear, callbacks.storage_clear);
	add(catalog_filter_button, Message::Filters, callbacks.catalog_filter);
	add(catalog_apply_filters_button, Message::ApplyFilters,
		callbacks.catalog_apply_filters);
	add(catalog_clear_filters_button, Message::ClearFilters,
		callbacks.catalog_clear_filters);
	add(form_cancel_button, Message::Cancel, callbacks.form_cancel);
	add(form_save_button, Message::Save, callbacks.form_save);
	add(catalog_nav_button, Message::NavigationCatalog,
		callbacks.select_catalog);
	add(storages_nav_button, Message::NavigationStorages,
		callbacks.select_storages);
	add(add_nav_button, Message::NavigationAdd, callbacks.select_add);
	add(more_nav_button, Message::NavigationMore, callbacks.select_more);
	add(guide_button, Message::GuideOpen, callbacks.guide);
	mark_guide_target(guide_button, GuideTarget::Help);
	mark_guide_target(add_nav_button, GuideTarget::Add);
	mark_guide_target(more_nav_button, GuideTarget::More);
	mark_guide_target(storages_nav_button, GuideTarget::Storages);
	mark_guide_target(catalog_search_editor, GuideTarget::Search);
	mark_guide_target(storage_search_editor, GuideTarget::Search);
	mark_guide_target(catalog_filter_button, GuideTarget::Filters);
	mark_guide_target(catalog_apply_filters_button, GuideTarget::Apply);
	mark_guide_target(catalog_clear_filters_button, GuideTarget::ClearFilters);
	mark_guide_target(form_cancel_button, GuideTarget::Cancel);
	mark_guide_target(form_save_button, GuideTarget::Save);
	style_primary(catalog_apply_filters_button);
	style_primary(form_save_button);
}

void ChromeComponent::update_search(juce::TextEditor& editor,
									const juce::String& placeholder,
									std::function<void()> changed) {
	style_text_editor(editor);
	editor.setTitle(placeholder);
	editor.setName(placeholder);
	editor.setTextToShowWhenEmpty(placeholder, muted_text_colour());
	editor.setBorder({0, 40, 0, 9});
	editor.setIndents(0, 0);
	editor.setScrollbarsShown(false);
	editor.setColour(juce::TextEditor::backgroundColourId,
					 juce::Colours::transparentBlack);
	editor.setColour(juce::TextEditor::outlineColourId,
					 juce::Colours::transparentBlack);
	editor.setColour(juce::TextEditor::focusedOutlineColourId,
					 juce::Colours::transparentBlack);
	editor.onTextChange = [this, changed = std::move(changed)] {
		layout_search();
		if (changed)
			changed();
	};
	editor.onReturnKey =
		editor.onEscapeKey = [&editor] { editor.giveAwayKeyboardFocus(); };
	addChildComponent(editor);
}

void ChromeComponent::update_model(const Model& model) {
	current_model		   = model;
	const auto destination = model.destination;
	const bool filtering =
		supports_filters(destination) && model.catalog_filter_panel_visible;
	title_label.setText(filtering
							? juce_text(localization.text(Message::Filters))
							: model.title,
						juce::dontSendNotification);
	catalog_draft_count_label.setText(model.catalog_draft_result_count,
									  juce::dontSendNotification);
	catalog_draft_count_label.setTitle(model.catalog_draft_result_count);
	set_label(back_button, juce_text(localization.text(
							   filtering ? Message::Close : Message::Back)));
	const auto save =
		destination == Destination::Settings   ? Message::SettingsSave
		: model.save_warning				   ? Message::FormsSaveAnyway
		: destination == Destination::ItemForm ? Message::SaveItem
											   : Message::SaveStorage;
	set_label(form_save_button, juce_text(localization.text(save)));

	for (auto* child : getChildren())
		child->setEnabled(!model.shell_operation_active);
	title_label.setEnabled(true);
	if (model.form_confirmation)
		form_save_button.setEnabled(false);
	catalog_nav_button.setToggleState(
		destination == Destination::Catalog
			|| destination == Destination::ItemDetail,
		juce::dontSendNotification);
	storages_nav_button.setToggleState(
		destination == Destination::Storages
			|| destination == Destination::StorageDetail,
		juce::dontSendNotification);
	add_nav_button.setToggleState(destination == Destination::Add,
								  juce::dontSendNotification);
	more_nav_button.setToggleState(
		destination == Destination::More
			|| destination == Destination::BackupRecovery,
		juce::dontSendNotification);
	catalog_filter_button.setToggleState(model.catalog_filters_active,
										 juce::dontSendNotification);
	repaint();
}

juce::Rectangle<int> ChromeComponent::layout_shell(
	juce::Rectangle<int> bounds) {
	const auto destination = current_model.destination;
	const bool form		   = is_form(destination);
	const bool catalog	   = destination == Destination::Catalog;
	const bool storages	   = destination == Destination::Storages;
	const bool filtering   = supports_filters(destination)
						   && current_model.catalog_filter_panel_visible;
	const bool nav =
		!form && !filtering && destination != Destination::PhotoViewer
		&& !current_model.reviewing_backup && !current_model.session_fatal;
	const bool compact = bounds.getHeight() < 420;
	const bool confirm = form && current_model.reviewing_discard;
	const bool back	   = current_model.reviewing_backup
					  || (!current_model.session_fatal
						  && (filtering || is_detail(destination) || confirm));
	const bool demo = current_model.demo_catalog_active && !back && !form
					  && !current_model.session_fatal;
	navigation_bounds = {};
	search_bounds	  = {};
	demo_bounds		  = {};

	auto header = bounds.removeFromTop(compact ? 44 : 52).reduced(5, 0);
	guide_button.setVisible(true);
	guide_button.setBounds(header.removeFromRight(44));
	header.removeFromRight(3);
	back_button.setVisible(back);
	if (back) {
		back_button.setBounds(header.removeFromLeft(44));
		header.removeFromLeft(3);
	}
	catalog_draft_count_label.setVisible(filtering);
	if (filtering)
		catalog_draft_count_label.setBounds(
			header.removeFromRight(header.getWidth() / 2));
	if (demo)
		demo_bounds = header.removeFromRight(66).withSizeKeepingCentre(62, 26);
	const float font_size =
		back || form || current_model.session_fatal ? 22.0f : 29.0f;
	const float width = shaped_text_width(
		title_label.getText(), juce::FontOptions(font_size, juce::Font::bold));
	const float scale = juce::jlimit(
		0.70f, 1.0f,
		static_cast<float>(header.getWidth()) / juce::jmax(1.0f, width));
	title_label.setFont(juce::FontOptions(font_size * scale, juce::Font::bold));
	title_label.setBounds(header);

	const std::array<SymbolButton*, 4> tabs{&catalog_nav_button,
											&storages_nav_button,
											&add_nav_button, &more_nav_button};
	for (auto* tab : tabs)
		tab->setVisible(nav);
	form_cancel_button.setVisible(form && !confirm);
	form_save_button.setVisible(form && !confirm);
	catalog_apply_filters_button.setVisible(filtering);
	catalog_clear_filters_button.setVisible(filtering);
	if ((form && !confirm) || filtering) {
		navigation_bounds = bounds.removeFromBottom(compact ? 54 : 62);
		auto actions	  = navigation_bounds.reduced(4, compact ? 3 : 7);
		auto left		  = actions.removeFromLeft(actions.getWidth()
												   * (filtering ? 48 : 38) / 100);
		actions.removeFromLeft(8);
		(form ? form_cancel_button : catalog_clear_filters_button)
			.setBounds(left);
		(form ? form_save_button : catalog_apply_filters_button)
			.setBounds(actions);
	} else if (nav) {
		navigation_bounds = bounds.removeFromBottom(compact ? 52 : 62);
		auto area		  = navigation_bounds.withTrimmedTop(2);
		int remaining	  = static_cast<int>(tabs.size());
		for (auto* tab : tabs) {
			tab->setBounds(area.removeFromLeft(area.getWidth() / remaining));
			--remaining;
		}
	}

	const bool search = supports_filters(destination) && !filtering;
	catalog_search_editor.setVisible(catalog && search);
	storage_search_editor.setVisible(storages && search);
	catalog_filter_button.setVisible(search);
	if (search) {
		search_bounds =
			bounds.removeFromTop(compact ? 48 : 54).reduced(5, compact ? 1 : 4);
		const auto text_width =
			shaped_text_width(catalog_filter_button.getButtonText(),
							  juce::FontOptions(15.0f, juce::Font::bold));
		const int wide = 54 + juce::roundToInt(text_width);
		const int filter_width =
			search_bounds.getWidth() - wide >= 226 ? wide : 48;
		catalog_filter_button.setBounds(
			search_bounds.removeFromRight(filter_width));
		search_bounds.removeFromRight(8);
	}
	layout_search();
	bounds.removeFromTop(3);
	repaint();
	return bounds;
}

void ChromeComponent::layout_search() {
	catalog_clear_button.setVisible(catalog_search_editor.isVisible()
									&& !catalog_search_editor.isEmpty());
	storage_clear_button.setVisible(storage_search_editor.isVisible()
									&& !storage_search_editor.isEmpty());
	if (search_bounds.isEmpty())
		return;
	auto area = search_bounds;
	if (catalog_clear_button.isVisible())
		catalog_clear_button.setBounds(area.removeFromRight(44));
	if (storage_clear_button.isVisible())
		storage_clear_button.setBounds(area.removeFromRight(44));
	if (catalog_search_editor.isVisible())
		catalog_search_editor.setBounds(area);
	else if (storage_search_editor.isVisible())
		storage_search_editor.setBounds(area);
}

std::string ChromeComponent::catalog_query() const {
	return catalog_search_editor.getText().toStdString();
}

std::string ChromeComponent::storage_query() const {
	return storage_search_editor.getText().toStdString();
}

void ChromeComponent::clear_catalog_query_without_notification() {
	catalog_search_editor.setText({}, juce::dontSendNotification);
	layout_search();
}

void ChromeComponent::clear_storage_query_without_notification() {
	storage_search_editor.setText({}, juce::dontSendNotification);
	layout_search();
}

void ChromeComponent::use_catalog_query_for_storages() {
	storage_search_editor.setText(catalog_search_editor.getText(),
								  juce::dontSendNotification);
	layout_search();
}

bool ChromeComponent::release_search_focus() {
	for (auto* editor : {&catalog_search_editor, &storage_search_editor}) {
		if (!editor->hasKeyboardFocus(true))
			continue;
		editor->giveAwayKeyboardFocus();
		return true;
	}
	return false;
}

void ChromeComponent::focusOfChildComponentChanged(FocusChangeType) {
	repaint();
}

void ChromeComponent::paint(juce::Graphics& graphics) {
	if (!navigation_bounds.isEmpty()) {
		const auto top = navigation_bounds.getY();
		graphics.setColour(panel_colour());
		graphics.fillRect(0, top, getWidth(), getHeight() - top);
		graphics.setColour(outline_colour().withAlpha(0.48f));
		graphics.drawHorizontalLine(top, 0, static_cast<float>(getWidth()));
	}
	if (!search_bounds.isEmpty()) {
		const bool focused = catalog_search_editor.hasKeyboardFocus(true)
							 || storage_search_editor.hasKeyboardFocus(true);
		auto area = search_bounds.toFloat().reduced(0.7f);
		graphics.setColour(panel_colour());
		graphics.fillRoundedRectangle(area, 14.0f);
		graphics.setColour(focused ? accent_colour()
								   : outline_colour().withAlpha(0.75f));
		graphics.drawRoundedRectangle(area, 14.0f, focused ? 1.5f : 1.0f);
		draw_icon(graphics, Icon::Search,
				  area.removeFromLeft(40.0f).withSizeKeepingCentre(21, 21),
				  focused ? accent_colour() : muted_text_colour());
	}
	if (!demo_bounds.isEmpty()) {
		graphics.setColour(warning_panel_colour());
		graphics.fillRoundedRectangle(demo_bounds.toFloat(), 13);
		graphics.setColour(warning_colour());
		graphics.setFont(juce::FontOptions(14.5f, juce::Font::bold));
		graphics.drawFittedText(demo_label, demo_bounds,
								juce::Justification::centred, 1, 0.95f);
	}
}
}	 // namespace shuba::ui
