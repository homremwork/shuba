#pragma once

#include "UI/Session/CatalogSettingsSession.hpp"
#include "UI/Session/ItemFinanceFields.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

namespace shuba::ui {
struct MoneyEditors final {
	juce::TextEditor amount;
	juce::TextEditor currency;

	[[nodiscard]] MoneyInput read() const;
	void load(const MoneyInput& input);
};

// These editors outlive the routed content tree. Collapsing a section,
// changing a photo or rebuilding a row must preserve incomplete input.
struct FormEditors final {
	juce::TextEditor item_name_editor;
	juce::TextEditor item_category_editor;
	juce::TextEditor item_notes_editor;
	juce::TextEditor item_listing_marketplace_editor;
	juce::TextEditor item_listing_url_editor;
	juce::TextEditor item_listing_note_editor;
	juce::TextEditor item_acquisition_source_editor;
	juce::TextEditor listed_on;
	MoneyEditors listing_price;
	juce::TextEditor acquired_on;
	MoneyEditors acquisition_cost;
	MoneyEditors original_price;
	MoneyEditors sale_price;
	MoneyEditors expenses;
	juce::TextEditor storage_name_editor;
	juce::TextEditor storage_type_editor;
	juce::TextEditor storage_location_editor;
	juce::TextEditor storage_notes_editor;
	juce::TextEditor settings_currency;
	juce::TextEditor settings_quality;
	// The tag row is rebuilt with the form. Never retain a dangling editor
	// across a navigation or a preview refresh.
	juce::Component::SafePointer<juce::TextEditor> invalid_tag_key;

	void load_item(const ItemDraft& draft);
	void load_storage(const StorageDraft& draft);
	void load_settings(const persistence::SettingsRecord& settings);
	[[nodiscard]] CatalogSettingsFields settings_fields() const;
	[[nodiscard]] ItemFinanceFields finance_fields() const;
	void read_item_text(ItemDraft& draft) const;
	void read_storage_text(StorageDraft& draft) const;
	void reveal(juce::TextEditor& editor) const;
	[[nodiscard]] juce::TextEditor& editor_for(ItemFinanceError error);
};
}	 // namespace shuba::ui
