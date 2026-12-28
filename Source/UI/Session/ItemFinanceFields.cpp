#include "UI/Session/ItemFinanceFields.hpp"

#include <algorithm>
#include <chrono>
#include <string_view>
#include <utility>

namespace shuba::ui {
namespace {
[[nodiscard]] MoneyInput money_input(
	const std::optional<domain::MoneyAmount>& value) {
	if (!value)
		return {};
	return {domain::canonical_decimal_text(*value), value->currency};
}

[[nodiscard]] bool valid_date(std::string_view text) noexcept {
	if (text.size() != 10 || text[4] != '-' || text[7] != '-')
		return false;

	auto digits = [](std::string_view part) {
		int result{};
		for (char value : part) {
			if (value < '0' || value > '9')
				return 0;
			result = result * 10 + value - '0';
		}
		return result;
	};
	const int year	= digits(text.substr(0, 4));
	const int month = digits(text.substr(5, 2));
	const int day	= digits(text.substr(8, 2));
	return year > 0 && (std::chrono::year{year} / month / day).ok();
}

[[nodiscard]] std::optional<ItemFinanceError> update_date(
	ItemFinanceField field, std::string_view input,
	std::optional<domain::BusinessDate>& date) {
	auto text = domain::trim_ascii_copy(input);
	// Older catalogs checked day and month independently. Editing a different
	// field must not coerce an unchanged historical date or prevent saving it.
	if (date && date->value == text)
		return std::nullopt;
	if (text.empty())
		date.reset();
	else if (valid_date(text))
		date = domain::BusinessDate{std::move(text)};
	else
		return ItemFinanceError{field, ItemFinanceIssue::InvalidDate};
	return std::nullopt;
}

[[nodiscard]] std::optional<ItemFinanceError> update_money(
	ItemFinanceField field, const MoneyInput& input,
	std::optional<domain::MoneyAmount>& value) {
	if (input == money_input(value))
		return std::nullopt;
	auto amount = domain::trim_ascii_copy(input.amount);
	if (amount.empty() && domain::trim_ascii_copy(input.currency).empty()) {
		value.reset();
		return std::nullopt;
	}
	// Accept either decimal key. The domain parser rejects multiple or
	// mixed separators and does the conversion without floating point.
	std::ranges::replace(amount, ',', '.');
	auto parsed = domain::parse_money_amount(amount, input.currency);
	if (parsed) {
		value = std::move(parsed.amount);
		return std::nullopt;
	}
	using Issue = ItemFinanceIssue;
	using Parse = domain::MoneyParseIssue;
	switch (parsed.issue) {
		case Parse::EmptyAmount:
			return ItemFinanceError{field, Issue::MissingAmount};
		case Parse::EmptyCurrency:
			return ItemFinanceError{field, Issue::MissingCurrency};
		case Parse::TooManyFractionDigits:
			return ItemFinanceError{field, Issue::TooManyFractionDigits};
		case Parse::AmountOverflow:
			return ItemFinanceError{field, Issue::AmountOverflow};
		default:
			return ItemFinanceError{field, Issue::InvalidAmount};
	}
}
}	 // namespace

ItemFinanceFields item_finance_fields(const ItemDraft& draft) {
	return {
		.listed_on =
			draft.listing.listed_on ? draft.listing.listed_on->value : "",
		.listing_price	  = money_input(draft.listing.price),
		.acquired_on	  = draft.acquisition.acquired_on
								? draft.acquisition.acquired_on->value
								: "",
		.acquisition_cost = money_input(draft.acquisition.cost),
		.original_price	  = money_input(draft.finance.original_price),
		.sale_price		  = money_input(draft.finance.real_sale_price),
		.expenses		  = money_input(draft.finance.expenses_total),
	};
}

std::optional<ItemFinanceError> apply_item_finance_fields(
	const ItemFinanceFields& fields, ItemDraft& draft) {
	using Field		 = ItemFinanceField;
	auto listing	 = draft.listing;
	auto acquisition = draft.acquisition;
	auto finance	 = draft.finance;

	if (auto error =
			update_date(Field::ListedOn, fields.listed_on, listing.listed_on))
		return error;
	if (auto error = update_money(Field::ListingPrice, fields.listing_price,
								  listing.price))
		return error;
	if (auto error = update_date(Field::AcquiredOn, fields.acquired_on,
								 acquisition.acquired_on))
		return error;
	if (auto error = update_money(Field::AcquisitionCost,
								  fields.acquisition_cost, acquisition.cost))
		return error;
	if (auto error = update_money(Field::OriginalPrice, fields.original_price,
								  finance.original_price))
		return error;
	if (auto error = update_money(Field::SalePrice, fields.sale_price,
								  finance.real_sale_price))
		return error;
	if (auto error = update_money(Field::Expenses, fields.expenses,
								  finance.expenses_total))
		return error;

	draft.listing	  = std::move(listing);
	draft.acquisition = std::move(acquisition);
	draft.finance	  = std::move(finance);
	return std::nullopt;
}
}	 // namespace shuba::ui
