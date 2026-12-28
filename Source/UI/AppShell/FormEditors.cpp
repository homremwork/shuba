#include "UI/AppShell/FormEditors.hpp"

#include "UI/View/Primitives/Palette.hpp"

namespace shuba::ui {
namespace {
void set_text(juce::TextEditor& editor, const std::string& value) {
	editor.setText(juce_text(value), juce::dontSendNotification);
}
}	 // namespace

MoneyInput MoneyEditors::read() const {
	return {amount.getText().toStdString(), currency.getText().toStdString()};
}

void MoneyEditors::load(const MoneyInput& input) {
	set_text(amount, input.amount);
	set_text(currency, input.currency);
}

void FormEditors::load_item(const ItemDraft& draft) {
	set_text(item_name_editor, draft.display_name);
	set_text(item_category_editor, draft.category);
	set_text(item_notes_editor, draft.notes);
	set_text(item_listing_marketplace_editor, draft.listing.marketplace);
	set_text(item_listing_url_editor, draft.listing.url);
	set_text(item_listing_note_editor, draft.listing.note);
	set_text(item_acquisition_source_editor, draft.acquisition.source);
	const auto fields = item_finance_fields(draft);
	set_text(listed_on, fields.listed_on);
	listing_price.load(fields.listing_price);
	set_text(acquired_on, fields.acquired_on);
	acquisition_cost.load(fields.acquisition_cost);
	original_price.load(fields.original_price);
	sale_price.load(fields.sale_price);
	expenses.load(fields.expenses);
}

void FormEditors::load_storage(const StorageDraft& draft) {
	set_text(storage_name_editor, draft.display_name);
	set_text(storage_type_editor, draft.storage_type);
	set_text(storage_location_editor, draft.location);
	set_text(storage_notes_editor, draft.notes);
}

void FormEditors::load_settings(const persistence::SettingsRecord& settings) {
	const auto fields = catalog_settings_fields(settings);
	set_text(settings_currency, fields.currency);
	set_text(settings_quality, fields.jpeg_quality);
}

CatalogSettingsFields FormEditors::settings_fields() const {
	return {settings_currency.getText().toStdString(),
			settings_quality.getText().toStdString()};
}

ItemFinanceFields FormEditors::finance_fields() const {
	return {
		.listed_on		  = listed_on.getText().toStdString(),
		.listing_price	  = listing_price.read(),
		.acquired_on	  = acquired_on.getText().toStdString(),
		.acquisition_cost = acquisition_cost.read(),
		.original_price	  = original_price.read(),
		.sale_price		  = sale_price.read(),
		.expenses		  = expenses.read(),
	};
}

void FormEditors::read_item_text(ItemDraft& draft) const {
	draft.display_name = item_name_editor.getText().toStdString();
	draft.category	   = item_category_editor.getText().toStdString();
	draft.notes		   = item_notes_editor.getText().toStdString();
	draft.listing.marketplace =
		item_listing_marketplace_editor.getText().toStdString();
	draft.listing.url  = item_listing_url_editor.getText().toStdString();
	draft.listing.note = item_listing_note_editor.getText().toStdString();
	draft.acquisition.source =
		item_acquisition_source_editor.getText().toStdString();
}

void FormEditors::read_storage_text(StorageDraft& draft) const {
	draft.display_name = storage_name_editor.getText().toStdString();
	draft.storage_type = storage_type_editor.getText().toStdString();
	draft.location	   = storage_location_editor.getText().toStdString();
	draft.notes		   = storage_notes_editor.getText().toStdString();
}

void FormEditors::reveal(juce::TextEditor& editor) const {
	auto* viewport = editor.findParentComponentOfClass<juce::Viewport>();
	if (viewport == nullptr || viewport->getViewedComponent() == nullptr)
		return;
	const auto bounds = viewport->getViewedComponent()->getLocalArea(
		&editor, editor.getLocalBounds());
	viewport->setViewPosition(0, juce::jmax(0, bounds.getY() - 48));
	if (editor.isShowing())
		editor.grabKeyboardFocus();
}

juce::TextEditor& FormEditors::editor_for(ItemFinanceError error) {
	const auto target = [error](MoneyEditors& money) -> juce::TextEditor& {
		return error.issue == ItemFinanceIssue::MissingCurrency ? money.currency
																: money.amount;
	};
	switch (error.field) {
		case ItemFinanceField::ListedOn:
			return listed_on;
		case ItemFinanceField::ListingPrice:
			return target(listing_price);
		case ItemFinanceField::AcquiredOn:
			return acquired_on;
		case ItemFinanceField::AcquisitionCost:
			return target(acquisition_cost);
		case ItemFinanceField::OriginalPrice:
			return target(original_price);
		case ItemFinanceField::SalePrice:
			return target(sale_price);
		case ItemFinanceField::Expenses:
			return target(expenses);
	}
	jassertfalse;
	return item_name_editor;
}
}	 // namespace shuba::ui
