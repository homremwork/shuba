#pragma once

#include "Platform/PlatformServices.hpp"

#include <cstdint>
#include <iosfwd>
#include <vector>

namespace shuba::platform::zip_detail {
// ZipFile::ZipEntry does not expose the CRC or compressed size. Retain the
// checked range so extraction can use the same open file and verify both.
struct Entry final {
	ZipArchiveEntryInfo info;
	std::uint64_t offset{};
	std::uint32_t compressed_bytes{};
	std::uint32_t checksum{};
	bool deflated{};
};

struct Directory final {
	std::vector<Entry> entries;
	std::uint64_t total_bytes{};
};

[[nodiscard]] PlatformValueResult<Directory> read_directory(
	std::istream& source, std::uint64_t archive_bytes,
	CancellationToken& cancellation);

enum class TransferResult { Success, Cancelled, Damaged, WriteFailed };

[[nodiscard]] TransferResult read_entry(std::istream& source,
										const Entry& entry,
										std::ostream* destination,
										CancellationToken& cancellation);
}	 // namespace shuba::platform::zip_detail
