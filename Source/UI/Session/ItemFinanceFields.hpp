#pragma once

#include "UI/Session/EntityEditTypes.hpp"

#include <cstdint>
#include <optional>
#include <string>

namespace shuba::ui {
// Keep partially typed values out of the domain model. In particular, an
// empty currency next to an amount is an error, not a request to erase it.
struct MoneyInput final {
	std::string amount;
	std::string currency;

	friend bool operator==(const MoneyInput&, const MoneyInput&) = default;
};

struct ItemFinanceFields final {
	std::string listed_on;
	MoneyInput listing_price;
	std::string acquired_on;
	MoneyInput acquisition_cost;
	MoneyInput original_price;
	MoneyInput sale_price;
	MoneyInput expenses;

	friend bool operator==(const ItemFinanceFields&,
						   const ItemFinanceFields&) = default;
};

enum class ItemFinanceField : std::uint8_t {
	ListedOn,
	ListingPrice,
	AcquiredOn,
	AcquisitionCost,
	OriginalPrice,
	SalePrice,
	Expenses,
};

enum class ItemFinanceIssue : std::uint8_t {
	InvalidDate,
	MissingAmount,
	MissingCurrency,
	InvalidAmount,
	TooManyFractionDigits,
	AmountOverflow,
};

struct ItemFinanceError final {
	ItemFinanceField field;
	ItemFinanceIssue issue;

	friend bool operator==(const ItemFinanceError&,
						   const ItemFinanceError&) = default;
};

[[nodiscard]] ItemFinanceFields item_finance_fields(const ItemDraft& draft);

// Commit all seven fields together, or leave the draft unchanged and return
// the first problem in the same order as the form.
[[nodiscard]] std::optional<ItemFinanceError> apply_item_finance_fields(
	const ItemFinanceFields& fields, ItemDraft& draft);
}	 // namespace shuba::ui
