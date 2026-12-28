#include "UI/Session/ItemFinanceFields.hpp"

#include <catch2/catch_test_macros.hpp>

#include <string>

namespace {
using namespace shuba::ui;
using Field = ItemFinanceField;
using Issue = ItemFinanceIssue;

TEST_CASE("Item prices support both decimal keys and keep currency labels") {
	ItemDraft draft;
	draft.listing.note		 = "Local pickup";
	draft.acquisition.source = "Market";
	const ItemFinanceFields input{
		.listed_on		  = " 2024-02-29 ",
		.listing_price	  = {" 150,00 ", " USD "},
		.acquired_on	  = "2000-02-29",
		.acquisition_cost = {"49.995", "€"},
		.original_price	  = {"2500.000000001", "руб."},
		.sale_price		  = {"84,5", "€"},
		.expenses		  = {"3.3", "€"},
	};
	REQUIRE_FALSE(apply_item_finance_fields(input, draft));
	const auto canonical = item_finance_fields(draft);
	CHECK(canonical.listed_on == "2024-02-29");
	CHECK(canonical.acquired_on == "2000-02-29");
	CHECK(canonical.listing_price == MoneyInput{"150", "USD"});
	CHECK(canonical.original_price == input.original_price);
	CHECK(canonical.sale_price == MoneyInput{"84.5", "€"});
	CHECK(draft.listing.note == "Local pickup");
	CHECK(draft.acquisition.source == "Market");
	const auto profit =
		shuba::domain::calculate_profit(draft.acquisition, draft.finance);
	REQUIRE(profit);
	CHECK(shuba::domain::canonical_decimal_text(*profit) == "31.205");
	CHECK(profit->currency == "€");

	ItemDraft another;
	REQUIRE_FALSE(apply_item_finance_fields(canonical, another));
	CHECK(item_finance_fields(another) == canonical);
	auto mixed				= canonical;
	mixed.expenses.currency = "USD";
	REQUIRE_FALSE(apply_item_finance_fields(mixed, another));
	CHECK_FALSE(
		shuba::domain::calculate_profit(another.acquisition, another.finance));
}

TEST_CASE("A bad amount never partially overwrites an existing item") {
	ItemDraft draft;
	const ItemFinanceFields before{
		.listed_on		  = "2024-03-01",
		.listing_price	  = {"15", "RUB"},
		.acquired_on	  = "2024-01-03",
		.acquisition_cost = {"0", "RUB"},
		.original_price	  = {"-1", "RUB"},
		.sale_price		  = {"15", "RUB"},
		.expenses		  = {"1", "RUB"},
	};
	REQUIRE_FALSE(apply_item_finance_fields(before, draft));
	ItemFinanceFields input;
	const auto check = [&](ItemFinanceError expected) {
		CHECK(apply_item_finance_fields(input, draft) == expected);
		CHECK(item_finance_fields(draft) == before);
		input = {};
	};
	input.listing_price = {"", "EUR"};
	check({Field::ListingPrice, Issue::MissingAmount});
	input.acquisition_cost = {"1", "  "};
	check({Field::AcquisitionCost, Issue::MissingCurrency});
	input.original_price = {"4.0000000001", "EUR"};
	check({Field::OriginalPrice, Issue::TooManyFractionDigits});
	input.sale_price = {"9223372036854775808", "EUR"};
	check({Field::SalePrice, Issue::AmountOverflow});
	for (const auto* invalid :
		 {",", "1.2,3", "1,23,4", "1 000", "1e2", "NaN"}) {
		CAPTURE(invalid);
		input.expenses = {invalid, "EUR"};
		check({Field::Expenses, Issue::InvalidAmount});
	}
	input.expenses = {" ", " "};
	REQUIRE_FALSE(apply_item_finance_fields(input, draft));
	CHECK(item_finance_fields(draft) == ItemFinanceFields{});
}

TEST_CASE(
	"New dates must be real ISO calendar days but old dates survive edits") {
	ItemDraft draft;
	for (const auto* invalid :
		 {"0000-01-01", "1900-02-29", "2023-02-29", "2024-04-31", "2024-00-01",
		  "2024-13-01", "2024-03-00", "2024-01-3", "2024/01/03", "2024-1a-03",
		  "2024-01-01X"}) {
		CAPTURE(invalid);
		CHECK(apply_item_finance_fields({.listed_on = invalid}, draft)
			  == ItemFinanceError{Field::ListedOn, Issue::InvalidDate});
		CHECK(apply_item_finance_fields({.acquired_on = invalid}, draft)
			  == ItemFinanceError{Field::AcquiredOn, Issue::InvalidDate});
	}
	draft.listing.listed_on = shuba::domain::BusinessDate{"2023-02-31"};
	auto input				= item_finance_fields(draft);
	input.sale_price		= {"120", "RUB"};
	REQUIRE_FALSE(apply_item_finance_fields(input, draft));
	REQUIRE(draft.listing.listed_on);
	CHECK(draft.listing.listed_on->value == "2023-02-31");
	input.listed_on = "2023-02-30";
	CHECK(apply_item_finance_fields(input, draft)
		  == ItemFinanceError{Field::ListedOn, Issue::InvalidDate});
}
}	 // namespace
