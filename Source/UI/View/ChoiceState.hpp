#pragma once

#include <cstddef>
#include <string>

namespace shuba::ui {
// Survives a preview refresh and a filter selection. This is only the state
// of the chooser, independent of the catalog query and the selected value.
struct ChoiceState final {
	std::string query;
	std::size_t page{};
};
}	 // namespace shuba::ui
