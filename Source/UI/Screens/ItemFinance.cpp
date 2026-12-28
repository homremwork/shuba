#include "Localization/Facade.hpp"
#include "UI/AppShell/ContentComponent.hpp"
#include "UI/AppShell/ScreenRenderer.hpp"
#include "UI/View/ScreenText.hpp"

#include <utility>

namespace shuba::ui {
namespace {
using Message = localization::MessageId;

[[nodiscard]] Message issue_message(ItemFinanceIssue issue) {
	switch (issue) {
		case ItemFinanceIssue::InvalidDate:
			return Message::FormsInvalidDate;
		case ItemFinanceIssue::MissingAmount:
			return Message::FormsMissingAmount;
		case ItemFinanceIssue::MissingCurrency:
			return Message::FormsMissingCurrency;
		case ItemFinanceIssue::TooManyFractionDigits:
			return Message::FormsAmountPrecision;
		case ItemFinanceIssue::AmountOverflow:
			return Message::FormsAmountOverflow;
		case ItemFinanceIssue::InvalidAmount:
			return Message::FormsInvalidAmount;
	}
	return Message::FormsInvalidAmount;
}

void update_profit(TextRowComponent& row, const FormEditors& editors,
				   const localization::Localization& localization) {
	// The estimate depends only on these three entries. A partial date or
	// asking price in another section should not hide a valid result.
	const ItemFinanceFields input{
		.acquisition_cost = editors.acquisition_cost.read(),
		.sale_price		  = editors.sale_price.read(),
		.expenses		  = editors.expenses.read(),
	};
	ItemDraft preview;
	if (apply_item_finance_fields(input, preview) || !preview.acquisition.cost
		|| !preview.finance.real_sale_price
		|| !preview.finance.expenses_total) {
		row.set_content(juce_text(localization.text(Message::FormsProfitHint)),
						panel_colour(), false);
		return;
	}
	const auto profit =
		profit_summary(preview.acquisition, preview.finance, localization);
	if (profit.available) {
		row.set_content(
			juce_text(localization.field_value(
				localization.text(Message::FormsProfit), profit.value)),
			accent_colour().withAlpha(0.25f), true);
		return;
	}
	row.set_content(juce_text(profit.value), warning_panel_colour(), false);
}
}	 // namespace

void ScreenRenderer::add_listing_and_finance_fields() {
	using Field		   = ItemFinanceField;
	const bool enabled = !shell_operation_state.active();
	const auto text	   = [this](Message id) {
		   return juce_text(localization.text(id));
	};
	const auto error_for = [this, &text](Field field) {
		if (const auto error = item_form.finance_error;
			error && error->field == field)
			return text(issue_message(error->issue));
		return juce::String{};
	};
	const auto dismiss = [this] { item_form.finance_error.reset(); };
	const auto mark_field = [this](Field field, GuideTarget target) {
		const auto& problem = item_form.finance_error;
		content->mark_last_row(problem && problem->field == field
								   ? GuideTarget::FinanceError
								   : target);
	};
	const auto date = [&](juce::TextEditor& editor, Field field, Message label,
						  GuideTarget target) {
		content->add_field({.editor		   = editor,
							.label		   = text(label),
							.placeholder   = text(Message::FormsDateHint),
							.enabled	   = enabled,
							.error		   = error_for(field),
							.dismiss_error = dismiss});
		mark_field(field, target);
	};
	const auto money = [&](MoneyEditors& pair, Field field, Message label,
						   GuideTarget target) {
		content->add_field(
			{.editor		 = pair.amount,
			 .label			 = text(label),
			 .placeholder	 = text(Message::FormsAmount),
			 .currency		 = &pair.currency,
			 .currency_label = text(Message::FormsCurrency),
			 .suggested_currency =
				 juce_text(session.settings.default_currency).trim(),
			 .shortcut_label = juce_text(localization.currency_shortcut(
				 session.settings.default_currency)),
			 .enabled		 = enabled,
			 .error			 = error_for(field),
			 .dismiss_error	 = dismiss});
		mark_field(field, target);
	};
	const auto add_text = [&](juce::TextEditor& editor, Message label,
							  bool multiline = false) {
		content->add_field({.editor	   = editor,
							.label	   = text(label),
							.multiline = multiline,
							.enabled   = enabled});
	};

	juce::Button& listing = content->add_button(
		text(item_form.listing_expanded ? Message::FormsListingCollapse
										: Message::FormsListingExpand),
		52, item_form.listing_expanded ? Icon::Up : Icon::Down);
	listing.setEnabled(enabled);
	mark_guide_target(listing, GuideTarget::Listing);
	listing.onClick = [this] {
		item_form.listing_expanded = !item_form.listing_expanded;
		refresh_all();
	};
	if (item_form.listing_expanded) {
		add_text(editors.item_listing_marketplace_editor,
				 Message::FormsListingMarketplace);
		editors.item_listing_url_editor.setKeyboardType(
			juce::TextInputTarget::urlKeyboard);
		add_text(editors.item_listing_url_editor, Message::FormsListingUrl);
		content->mark_last_row(GuideTarget::ListingUrl);
		date(editors.listed_on, Field::ListedOn, Message::FormsListedOn,
			 GuideTarget::ListedDate);
		money(editors.listing_price, Field::ListingPrice,
			  Message::FormsListingPrice, GuideTarget::AskingPrice);
		add_text(editors.item_listing_note_editor, Message::FormsListingNote,
				 true);
	}

	juce::Button& finance = content->add_button(
		text(item_form.finance_expanded ? Message::FormsFinanceCollapse
										: Message::FormsFinanceExpand),
		52, item_form.finance_expanded ? Icon::Up : Icon::Down);
	finance.setEnabled(enabled);
	mark_guide_target(finance, GuideTarget::Finance);
	finance.onClick = [this] {
		item_form.finance_expanded = !item_form.finance_expanded;
		refresh_all();
	};
	if (!item_form.finance_expanded)
		return;

	add_text(editors.item_acquisition_source_editor,
			 Message::FormsFinanceAcquisitionSource);
	date(editors.acquired_on, Field::AcquiredOn, Message::FormsAcquiredOn,
		 GuideTarget::AcquiredOn);
	money(editors.acquisition_cost, Field::AcquisitionCost,
		  Message::FormsAcquisitionCost, GuideTarget::AcquisitionCost);
	money(editors.original_price, Field::OriginalPrice,
		  Message::FormsOriginalPrice, GuideTarget::OriginalPrice);
	money(editors.sale_price, Field::SalePrice, Message::FormsSalePrice,
		  GuideTarget::SalePrice);
	money(editors.expenses, Field::Expenses, Message::FormsExpenses,
		  GuideTarget::Expenses);

	auto& profit = content->add_label({}, 52);
	mark_guide_target(profit, GuideTarget::Profit);
	update_profit(profit, editors, localization);
	const auto refresh =
		[this, row = juce::Component::SafePointer<TextRowComponent>{&profit}] {
		if (row != nullptr)
			update_profit(*row, editors, localization);
	};
	for (auto* pair :
		 {&editors.acquisition_cost, &editors.sale_price, &editors.expenses}) {
		pair->amount.onTextChange	= refresh;
		pair->currency.onTextChange = refresh;
	}
}
}	 // namespace shuba::ui
