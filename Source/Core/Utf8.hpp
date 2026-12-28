#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace shuba::core {
[[nodiscard]] constexpr bool is_valid_utf8(std::string_view value) noexcept {
	std::size_t index{};
	while (index < value.size()) {
		const std::uint8_t first = static_cast<std::uint8_t>(value[index]);
		if (first <= 0x7FU) {
			++index;
			continue;
		}

		std::size_t continuation_count{};
		std::uint32_t code_point{};
		if (first >= 0xC2U && first <= 0xDFU) {
			continuation_count = 1U;
			code_point		   = first & 0x1FU;
		} else if (first >= 0xE0U && first <= 0xEFU) {
			continuation_count = 2U;
			code_point		   = first & 0x0FU;
		} else if (first >= 0xF0U && first <= 0xF4U) {
			continuation_count = 3U;
			code_point		   = first & 0x07U;
		} else {
			return false;
		}

		if (index + continuation_count >= value.size())
			return false;
		for (std::size_t offset = 1U; offset <= continuation_count; ++offset) {
			const std::uint8_t continuation =
				static_cast<std::uint8_t>(value[index + offset]);
			if ((continuation & 0xC0U) != 0x80U)
				return false;
			code_point = (code_point << 6U) | (continuation & 0x3FU);
		}

		if ((continuation_count == 2U && code_point < 0x800U)
			|| (continuation_count == 3U && code_point < 0x10000U)
			|| (code_point >= 0xD800U && code_point <= 0xDFFFU)
			|| code_point > 0x10FFFFU)
			return false;
		index += continuation_count + 1U;
	}
	return true;
}
}	 // namespace shuba::core
