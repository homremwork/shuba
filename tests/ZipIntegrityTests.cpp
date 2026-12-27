#include "B02TestSupport.hpp"
#include "Platform/JuceZipArchive.hpp"

#include <juce_core/juce_core.h>
#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>

namespace {
namespace fs = std::filesystem;
using namespace shuba;

std::string read_data(const fs::path& path) {
	std::ifstream input(path, std::ios::binary);
	REQUIRE(input);
	return std::string(std::istreambuf_iterator<char>{input}, {});
}

void write_data(const fs::path& path, const std::string& data) {
	std::ofstream out(path, std::ios::binary);
	REQUIRE(out.write(data.data(), static_cast<std::streamsize>(data.size())));
}

struct ArchiveFixture {
	const test_support::b02::FakePathProvider paths =
		test_support::b02::FakePathProvider::create_under_system_temp(
			"shuba-zip-"
			+ std::to_string(
				std::chrono::steady_clock::now().time_since_epoch().count()));
	const fs::path archive = paths.root() / "backup.zip";
	const fs::path output  = paths.root() / "out";
	platform::JuceZipArchiveService zip;
	platform::PlatformOperationContext context{
		.operation_id =
			*core::OperationIdentifier::try_create_file_safe("test-zip"),
		.operation_type = platform::ProgressOperationType::BackupImport};
	platform::ProgressCollector progress;
	platform::NeverCancelledToken token;

	void make(std::string_view content = "photo bytes", int compression = 0,
			  std::string_view name		  = "media/photo.jxl",
			  std::string_view additional = {}) const {
		juce::ZipFile::Builder builder;
		for (const auto path : {name, additional})
			if (!path.empty())
				builder.addEntry(std::make_unique<juce::MemoryInputStream>(
									 content.data(), content.size(), true),
								 compression, juce::String{std::string{path}},
								 juce::Time::getCurrentTime());
		juce::MemoryOutputStream bytes;
		REQUIRE(builder.writeToStream(bytes, nullptr));
		write_data(archive,
				   std::string{static_cast<const char*>(bytes.getData()),
							   bytes.getDataSize()});
	}

	auto inspect() {
		return zip.inspect_zip_archive(archive, context, progress, token);
	}

	auto extract(bool overwrite = false) {
		return zip.extract_zip_archive({.archive_path	  = archive,
										.target_directory = output,
										.overwrite_files  = overwrite},
									   context, progress, token);
	}
};
}	 // namespace

TEST_CASE_METHOD(
	ArchiveFixture,
	"Backups keep exact stored, compressed, empty and Unicode entries",
	"[zip]") {
	std::string data;
	int level = 6;
	SECTION("empty") {}
	SECTION("stored") {
		level = 0;
		data  = std::string("abc\0df", 6);
	}
	SECTION("several output buffers") {
		data = std::string(std::size_t{512} * 1024, 'k');
	}
	make(data, level, "Фото/синяя куртка.jxl");
	const auto inspected = inspect();
	REQUIRE(inspected.succeeded());
	CHECK(inspected.value->largest_entry_byte_count == data.size());
	const auto extracted = extract();
	REQUIRE(extracted.succeeded());
	CHECK(*extracted.value == *inspected.value);
	CHECK(read_data(output / "Фото/синяя куртка.jxl") == data);
}

TEST_CASE_METHOD(ArchiveFixture,
				 "Inconsistent ZIP contents never become a valid review",
				 "[zip][backup]") {
	make();
	auto data		   = read_data(archive);
	const auto local   = data.find("PK\x03\x04");
	const auto central = data.find("PK\x01\x02");
	const auto end	   = data.find("PK\x05\x06");
	REQUIRE(local == 0);
	REQUIRE(central != std::string::npos);
	REQUIRE(end != std::string::npos);
	SECTION("one byte of stored media changed") {
		const auto at = data.find("photo bytes");
		REQUIRE(at != std::string::npos);
		data[at] = 'x';
	}
	SECTION("different local and central checksum") {
		data[central + 16] ^= 1;
	}
	SECTION("damaged checksum on both records") {
		data[local + 14] ^= 1;
		data[central + 16] ^= 1;
	}
	SECTION("bad declared uncompressed length") {
		data[local + 22]++;
		data[central + 24]++;
	}
	SECTION("short stored entry") {
		data[local + 18]--;
		data[central + 20]--;
	}
	SECTION("inconsistent name") {
		data[local + 30] = 'M';
	}
	SECTION("hidden name suffix") {
		data[local + 33] = data[central + 49] = '\0';
	}
	SECTION("unsupported encrypted entry") {
		data[local + 6] |= 1;
		data[central + 8] |= 1;
	}
	SECTION("truncated directory count") {
		data[end + 8]++;
		data[end + 10]++;
	}
	SECTION("truncated end record") {
		data.pop_back();
	}
	write_data(archive, data);
	const auto result = inspect();
	CHECK_FALSE(result.succeeded());
	CHECK(result.category == core::OperationResultCategory::ValidationFailure);
	CHECK_FALSE(extract().succeeded());
	CHECK_FALSE(fs::exists(output / "media/photo.jxl"));
}

TEST_CASE_METHOD(ArchiveFixture,
				 "ZIP inspection checks the entire compressed payload",
				 "[zip]") {
	make(std::string(200000, 'k'), 6);
	auto data		   = read_data(archive);
	const auto central = data.find("PK\x01\x02");
	REQUIRE(central != std::string::npos);
	SECTION("damaged checksum") {
		data[14] ^= 1;
		data[central + 16] ^= 1;
	}
	SECTION("compressed input truncated") {
		data[18]--;
		data[central + 20]--;
	}
	SECTION("output larger than recorded") {
		data[22]--;
		data[central + 24]--;
	}
	SECTION("output shorter than recorded") {
		data[22]++;
		data[central + 24]++;
	}
	write_data(archive, data);
	CHECK_FALSE(inspect().succeeded());
	CHECK_FALSE(extract().succeeded());
	CHECK_FALSE(fs::exists(output / "media/photo.jxl"));
}

TEST_CASE_METHOD(
	ArchiveFixture,
	"ZIP entries cannot alias directories or use control characters", "[zip]") {
	SECTION("file as parent directory") {
		make("ab", 0, "media", "media/photo.jxl");
	}
	SECTION("parent occurs later") {
		make("ab", 0, "media/photo.jxl", "media");
	}
	SECTION("line break") {
		make("ab", 0, "media/\nphoto.jxl");
	}
	SECTION("duplicate") {
		make("ab", 0, "x", "x");
	}
	SECTION("directory containing bytes") {
		make("abc", 0, "media/");
	}
	CHECK_FALSE(inspect().succeeded());
	CHECK_FALSE(extract().succeeded());
}

TEST_CASE_METHOD(
	ArchiveFixture,
	"Extracting into an existing directory preserves unrelated or linked data",
	"[zip]") {
	make();
	fs::create_directories(output / "media");
	const auto path	   = output / "media/photo.jxl";
	const auto outside = paths.root() / "outside";
	write_data(outside, "outside");
	SECTION("no overwrite") {
		write_data(path, "original");
		CHECK_FALSE(extract().succeeded());
		CHECK(read_data(path) == "original");
	}
	SECTION("explicit overwrite") {
		write_data(path, "original");
		CHECK(extract(true).succeeded());
		CHECK(read_data(path) == "photo bytes");
	}
	SECTION("damaged replacement") {
		write_data(path, "original");
		auto data						  = read_data(archive);
		data.at(data.find("photo bytes")) = 'j';
		write_data(archive, data);
		CHECK_FALSE(extract(true).succeeded());
		CHECK(read_data(path) == "original");
	}
	SECTION("linked target") {
		fs::create_symlink(outside, path);
		CHECK_FALSE(extract(true).succeeded());
		CHECK(fs::is_symlink(path));
	}
	SECTION("linked directory") {
		fs::rename(output / "media", paths.root() / "outside-dir");
		fs::create_directory_symlink(paths.root() / "outside-dir",
									 output / "media");
		CHECK_FALSE(extract().succeeded());
		CHECK_FALSE(fs::exists(path));
	}
	CHECK(read_data(outside) == "outside");
}

TEST_CASE_METHOD(
	ArchiveFixture,
	"A cancellation during large ZIP entries cleans up the partial file",
	"[zip]") {
	make(std::string(std::size_t{1024} * 1024, 'b'), 6);
	struct CancelDuringExtraction final
		: platform::ProgressSink
		, platform::CancellationToken {
		bool extracting{};
		mutable int checks{};
		void publish_progress(platform::ProgressEvent event) override {
			extracting =
				event.message_id == platform::ProgressMessageId::ZipExtracting;
		}
		bool cancellation_requested() const noexcept override {
			return extracting && ++checks >= 5;
		}
	} cancel;
	const auto result = zip.extract_zip_archive(
		{.archive_path = archive, .target_directory = output}, context, cancel,
		cancel);
	REQUIRE(result.category == core::OperationResultCategory::UserCancelled);
	CHECK_FALSE(fs::exists(output / "media/photo.jxl"));
}

TEST_CASE_METHOD(ArchiveFixture,
				 "A streaming writer may supply an optional data descriptor "
				 "and archive comment",
				 "[zip]") {
	make("streamed entry", 6);
	auto data		   = read_data(archive);
	const auto central = data.find("PK\x01\x02");
	REQUIRE(central != std::string::npos);
	data[6] |= 8;
	data[central + 8] |= 8;
	std::string descriptor = data.substr(14, 12);
	SECTION("descriptor signature") {
		descriptor.insert(0, "PK\x07\x08");
	}
	SECTION("plain descriptor") {}
	data.replace(14, 12, 12, '\0');
	data.insert(central, descriptor);
	const auto end = data.find("PK\x05\x06");
	REQUIRE(end != std::string::npos);
	data[end + 16] = static_cast<char>(central + descriptor.size());
	data[end + 20] = 7;
	data += "comment";
	write_data(archive, data);
	REQUIRE(extract().succeeded());
	CHECK(read_data(output / "media/photo.jxl") == "streamed entry");
}

TEST_CASE_METHOD(
	ArchiveFixture,
	"A backup writer cannot reuse an existing destination or a linked source",
	"[zip]") {
	const auto source = paths.root() / "input";
	write_data(source, "precious data");
	platform::ZipArchiveBuildRequest request{.output_path = archive,
											 .entries	  = {{source, "item"}}};
	SECTION("existing destination") {
		write_data(archive, "previous");
	}
	SECTION("output is source") {
		request.output_path = source;
	}
	SECTION("linked destination") {
		fs::create_symlink(source, archive);
	}
	SECTION("linked source") {
		request.entries[0].source_path = paths.root() / "linked";
		fs::create_symlink(source, request.entries[0].source_path);
	}
	const auto built = zip.build_zip_archive(request, context, progress, token);
	CHECK_FALSE(built.succeeded());
	CHECK(read_data(source) == "precious data");
	if (fs::is_regular_file(archive) && !fs::is_symlink(archive))
		CHECK(read_data(archive) == "previous");
}

TEST_CASE_METHOD(ArchiveFixture,
				 "A cancellation while writing a large backup removes the "
				 "unfinished archive",
				 "[zip]") {
	const auto source = paths.root() / "input";
	write_data(source, std::string(std::size_t{1024} * 1024, 'z'));
	struct CancelDuringWrite final
		: platform::ProgressSink
		, platform::CancellationToken {
		bool writing{};
		mutable int checks{};
		void publish_progress(platform::ProgressEvent event) override {
			writing = event.message_id
					  == platform::ProgressMessageId::ZipBuildWriting;
		}
		bool cancellation_requested() const noexcept override {
			return writing && ++checks >= 4;
		}
	} cancel;
	const auto result = zip.build_zip_archive(
		{.output_path = archive, .entries = {{source, "a"}}}, context, cancel,
		cancel);
	CHECK(result.category == core::OperationResultCategory::UserCancelled);
	CHECK_FALSE(fs::exists(archive));
	CHECK(fs::file_size(source) == 1024 * 1024);
}
