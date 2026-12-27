#include "Platform/ZipReader.hpp"

#include <juce_core/juce_core.h>
#include <juce_core/zip/juce_zlib.h>

#include <algorithm>
#include <array>
#include <istream>
#include <optional>
#include <ostream>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace shuba::platform::zip_detail {
namespace {
// APPNOTE 4.3.7, 4.3.9, 4.3.12 and 4.3.16. Shuba writes single-volume,
// unencrypted, classic ZIPs. All offsets are widened before arithmetic.
constexpr std::uint32_t local_signature		 = 0x04034b50;
constexpr std::uint32_t central_signature	 = 0x02014b50;
constexpr std::uint32_t descriptor_signature = 0x08074b50;
constexpr std::uint32_t end_signature		 = 0x06054b50;
constexpr std::size_t end_bytes				 = 22;
constexpr std::uint32_t zip64_field			 = 0xffffffffU;

struct View {
	const char* bytes;
	std::uint16_t word(std::size_t at) const {
		return juce::ByteOrder::littleEndianShort(bytes + at);
	}
	std::uint32_t dword(std::size_t at) const {
		return juce::ByteOrder::littleEndianInt(bytes + at);
	}
};

bool read_at(std::istream& input, std::uint64_t offset, char* data,
			 std::size_t size) {
	return static_cast<bool>(
		input.seekg(static_cast<std::streamoff>(offset))
			.read(data, static_cast<std::streamsize>(size)));
}

struct DirectoryLocation {
	std::uint64_t start;
	std::uint64_t end;
	std::size_t count;
};

std::optional<DirectoryLocation> locate(std::istream& source,
										std::uint64_t bytes) {
	if (bytes < end_bytes)
		return std::nullopt;
	const auto size = std::min<std::uint64_t>(bytes, end_bytes + 65535);
	std::vector<char> tail(static_cast<std::size_t>(size));
	if (!read_at(source, bytes - size, tail.data(), tail.size()))
		return std::nullopt;
	for (std::size_t i = tail.size() - end_bytes + 1; i > 0; --i) {
		const auto at = i - 1;
		const View record{tail.data() + at};
		if (record.dword(0) != end_signature
			|| at + end_bytes + record.word(20) != tail.size())
			continue;
		const DirectoryLocation directory{record.dword(16), bytes - size + at,
										  record.word(10)};
		if (record.dword(4) == 0 && record.word(8) == directory.count
			&& directory.count != 0 && directory.start != zip64_field
			&& directory.start + record.dword(12) == directory.end
			&& directory.count * 46U <= record.dword(12))
			return directory;
	}
	return std::nullopt;
}

PlatformValueResult<Directory> invalid(
	std::string code = "zip-entry-metadata-unreadable", std::string path = {}) {
	return platform_value_failure<Directory>(
		core::OperationResultCategory::ValidationFailure,
		{.severity = core::DiagnosticSeverity::WriteBlockingError,
		 .code	   = std::move(code),
		 .message  = "ZIP entry information is inconsistent or unsupported.",
		 .technical_details = std::move(path)});
}

bool sizes_match(View header, std::size_t start, const Entry& entry) {
	return header.dword(start) == entry.checksum
		   && header.dword(start + 4) == entry.compressed_bytes
		   && header.dword(start + 8) == entry.info.uncompressed_bytes;
}

struct Range {
	std::uint64_t start;
	std::uint64_t end;
};

std::optional<Range> verify_local(std::istream& source, std::uint64_t limit,
								  View record, Entry& entry) {
	const std::uint64_t start = record.dword(42);
	std::array<char, 30> bytes{};
	if (start + bytes.size() > limit
		|| !read_at(source, start, bytes.data(), bytes.size()))
		return std::nullopt;
	const View local{bytes.data()};
	const bool descriptor = (record.word(8) & 8U) != 0;
	if (local.dword(0) != local_signature || local.word(6) != record.word(8)
		|| local.word(8) != record.word(10)
		|| local.word(26) != entry.info.archive_path.size()
		|| (!descriptor && !sizes_match(local, 14, entry)))
		return std::nullopt;
	entry.offset = start + bytes.size() + local.word(26) + local.word(28);
	auto end	 = entry.offset + entry.compressed_bytes;
	std::string name(local.word(26), '\0');
	if (end > limit
		|| !read_at(source, start + bytes.size(), name.data(), name.size())
		|| name != entry.info.archive_path)
		return std::nullopt;
	if (descriptor) {
		// Streaming writers append a descriptor, with an optional signature.
		std::array<char, 16> fields{};
		const auto length = std::min<std::uint64_t>(fields.size(), limit - end);
		if (length < 12
			|| !read_at(source, end, fields.data(),
						static_cast<std::size_t>(length)))
			return std::nullopt;
		const View values{fields.data()};
		if (length == 16 && values.dword(0) == descriptor_signature
			&& sizes_match(values, 4, entry))
			end += 16;
		else if (sizes_match(values, 0, entry))
			end += 12;
		else
			return std::nullopt;
	}
	return Range{start, end};
}
}	 // namespace

PlatformValueResult<Directory> read_directory(std::istream& source,
											  std::uint64_t archive_bytes,
											  CancellationToken& cancellation) {
	const auto location = locate(source, archive_bytes);
	if (!location)
		return invalid("zip-empty-or-unreadable");
	Directory directory;
	directory.entries.reserve(location->count);
	std::set<std::string_view> names;
	std::vector<Range> ranges;
	ranges.reserve(location->count);
	auto at = location->start;
	// A full classic archive with 65,535 ordinary catalog paths fits here.
	// Do not retain hundreds of MiB of unusually long path strings on a phone.
	std::size_t remaining_name_bytes = std::size_t{32} * 1024 * 1024;
	for (std::size_t i = 0; i < location->count; ++i) {
		if (cancellation.cancellation_requested())
			return platform_value_user_cancelled<Directory>();
		std::array<char, 46> bytes{};
		if (at + bytes.size() > location->end
			|| !read_at(source, at, bytes.data(), bytes.size()))
			return invalid();
		const View central{bytes.data()};
		const auto method	   = central.word(10);
		const auto name_length = central.word(28);
		if (central.dword(0) != central_signature || central.word(34) != 0
			|| (central.word(8) & ~0x080eU) != 0 || (method != 0 && method != 8)
			|| name_length == 0 || name_length >= 4096
			|| name_length > remaining_name_bytes
			|| central.dword(20) == zip64_field
			|| central.dword(24) == zip64_field)
			return invalid();
		remaining_name_bytes -= name_length;
		at += bytes.size();
		const auto next =
			at + name_length + central.word(30) + central.word(32);
		auto& entry = directory.entries.emplace_back();
		auto& name	= entry.info.archive_path;
		name.resize(name_length);
		if (next > location->end
			|| !read_at(source, at, name.data(), name.size()))
			return invalid();
		at = next;
		if (!zip_archive_path_is_safe(name))
			return invalid("zip-entry-path-unsafe");
		if (!names.insert(name).second)
			return invalid("zip-entry-path-duplicate", name);
		const auto type = central.dword(38) >> 28U;
		if (type == 0xAU)
			return invalid("zip-symbolic-link-entry", name);
		entry.info.directory		  = name.ends_with('/');
		entry.info.uncompressed_bytes = central.dword(24);
		entry.compressed_bytes		  = central.dword(20);
		entry.checksum				  = central.dword(16);
		entry.deflated				  = method == 8;
		if ((entry.info.directory && entry.info.uncompressed_bytes != 0)
			|| (!entry.deflated
				&& entry.compressed_bytes != entry.info.uncompressed_bytes))
			return invalid();
		const auto bounds =
			verify_local(source, location->start, central, entry);
		if (!bounds)
			return invalid();
		ranges.push_back(*bounds);
		directory.total_bytes += entry.info.uncompressed_bytes;
	}
	if (at != location->end)
		return invalid();
	std::ranges::sort(ranges, {}, &Range::start);
	for (std::size_t i = 1; i < ranges.size(); ++i)
		if (ranges[i - 1].end > ranges[i].start)
			return invalid();

	// Reject both file/directory conflicts and files used as parent
	// directories, regardless of their ordering in the central directory.
	for (const auto& entry : directory.entries) {
		if (entry.info.directory)
			continue;
		const auto prefix = entry.info.archive_path + "/";
		const auto child  = names.lower_bound(prefix);
		if (child != names.end() && child->starts_with(prefix))
			return invalid("zip-entry-path-conflict", entry.info.archive_path);
	}
	return platform_value_success(std::move(directory));
}

TransferResult read_entry(std::istream& source, const Entry& entry,
						  std::ostream* destination,
						  CancellationToken& cancellation) {
	if (!source.seekg(static_cast<std::streamoff>(entry.offset)))
		return TransferResult::Damaged;
	// Use the pinned zlib shipped by juce_core. Raw DEFLATE has no embedded
	// checksum, so verify the directory CRC even after a successful inflate.
	z_stream stream{};
	if (entry.deflated && inflateInit2(&stream, -MAX_WBITS) != Z_OK)
		return TransferResult::Damaged;
	juce::ScopeGuard release{[&] {
		if (entry.deflated)
			inflateEnd(&stream);
	}};
	std::array<Bytef, 32768> input{};
	std::array<Bytef, 32768> output{};
	std::uint64_t remaining = entry.compressed_bytes;
	std::uint64_t written	= 0;
	uLong checksum			= 0;
	for (;;) {
		if (cancellation.cancellation_requested())
			return TransferResult::Cancelled;
		if (stream.avail_in == 0 && remaining > 0) {
			const auto n = std::min<std::uint64_t>(remaining, input.size());
			if (!source.read(reinterpret_cast<char*>(input.data()),
							 static_cast<std::streamsize>(n)))
				return TransferResult::Damaged;
			remaining -= n;
			stream.next_in	= input.data();
			stream.avail_in = static_cast<uInt>(n);
		}
		bool done		   = remaining == 0;
		const Bytef* chunk = input.data();
		uInt produced	   = stream.avail_in;
		if (entry.deflated) {
			stream.next_out	 = output.data();
			stream.avail_out = static_cast<uInt>(output.size());
			const int status = inflate(&stream, Z_NO_FLUSH);
			if (status != Z_OK && status != Z_STREAM_END)
				return TransferResult::Damaged;
			done	 = status == Z_STREAM_END;
			chunk	 = output.data();
			produced = static_cast<uInt>(output.size()) - stream.avail_out;
		} else {
			stream.avail_in = 0;
		}
		written += produced;
		if (written > entry.info.uncompressed_bytes)
			return TransferResult::Damaged;
		checksum = crc32(checksum, chunk, produced);
		if (destination
			&& !destination->write(reinterpret_cast<const char*>(chunk),
								   produced))
			return TransferResult::WriteFailed;
		if (done)
			break;
	}
	if (remaining != 0 || stream.avail_in != 0
		|| written != entry.info.uncompressed_bytes
		|| checksum != entry.checksum)
		return TransferResult::Damaged;
	return TransferResult::Success;
}
}	 // namespace shuba::platform::zip_detail
