#pragma once

#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <system_error>

namespace shuba::test_support {
// Host tests run in independent processes. Reserve the directory atomically
// with owner-only permissions, even when two builds use the same test name.
[[nodiscard]] inline std::filesystem::path reserve_test_directory(
	const std::string& prefix) {
	if (!prefix.starts_with("shuba-") || prefix.find('\0') != std::string::npos
		|| std::filesystem::path(prefix).has_parent_path())
		throw std::invalid_argument(
			"Expected a single shuba- test directory name");
	auto pattern =
		(std::filesystem::temp_directory_path() / (prefix + "-XXXXXX"))
			.string();
	if (::mkdtemp(pattern.data()) == nullptr)
		throw std::system_error(errno, std::generic_category(),
								"Could not reserve a temporary test directory");
	return pattern;
}

class TemporaryDirectory final {
public:
	explicit TemporaryDirectory(const std::string& prefix)
		: root(reserve_test_directory(prefix)) {}

	TemporaryDirectory(const TemporaryDirectory&)			 = delete;
	TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

	~TemporaryDirectory() {
		std::error_code ignored;
		std::filesystem::remove_all(root, ignored);
	}

	[[nodiscard]] const std::filesystem::path& path() const noexcept {
		return root;
	}

	[[nodiscard]] std::filesystem::path app_private_root() const {
		return root / "app-private";
	}

private:
	std::filesystem::path root;
};
}	 // namespace shuba::test_support
