#include "Platform/JpegXlPhotoCodec.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace {
class TemporaryDirectory final {
public:
	explicit TemporaryDirectory(std::string leaf_prefix)
		: path_value(std::filesystem::temp_directory_path()
					 / (std::move(leaf_prefix) + "-"
						+ std::to_string(std::chrono::steady_clock::now()
											 .time_since_epoch()
											 .count()))) {
		std::error_code ignored;
		std::filesystem::remove_all(path_value, ignored);
		std::filesystem::create_directories(path_value);
	}

	TemporaryDirectory(const TemporaryDirectory&)				 = delete;
	TemporaryDirectory& operator=(const TemporaryDirectory&)	 = delete;
	TemporaryDirectory(TemporaryDirectory&&) noexcept			 = delete;
	TemporaryDirectory& operator=(TemporaryDirectory&&) noexcept = delete;

	~TemporaryDirectory() {
		std::error_code ignored;
		std::filesystem::remove_all(path_value, ignored);
	}

	[[nodiscard]] const std::filesystem::path& path() const noexcept {
		return path_value;
	}

private:
	std::filesystem::path path_value;
};

[[nodiscard]] shuba::core::OperationIdentifier operation_id(std::string value) {
	std::optional<shuba::core::OperationIdentifier> identifier =
		shuba::core::OperationIdentifier::try_create_file_safe(
			std::move(value));
	REQUIRE(identifier.has_value());
	return *identifier;
}

[[nodiscard]] shuba::platform::ImagePixels test_pixels() {
	return shuba::platform::ImagePixels{
		.width	= 3,
		.height = 2,
		.format = shuba::platform::PixelFormat::Rgba8,
		.bytes	= {255, 0,	 0, 255, 0, 255, 0,	  255, 0,	0, 255, 255,
				   255, 255, 0, 255, 0, 255, 255, 255, 255, 0, 255, 255},
		.source_description = "R05 synthetic RGBA8 source"};
}

[[nodiscard]] bool has_progress_message(
	const shuba::platform::ProgressCollector& progress,
	shuba::platform::ProgressMessageId message_id) {
	for (const shuba::platform::ProgressEvent& event : progress.events())
		if (event.message_id == message_id)
			return true;
	return false;
}
}	 // namespace

TEST_CASE("R05 libjxl 0.13 codec encodes and decodes the application contract",
		  "[r05][jpeg-xl][round-trip]") {
	TemporaryDirectory temporary{"shuba-r05-jpeg-xl"};
	const std::filesystem::path output_path =
		temporary.path() / "round-trip.jxl";
	shuba::platform::JpegXlInternalPhotoCodec codec;
	shuba::platform::ProgressCollector progress;
	shuba::platform::NeverCancelledToken cancellation;
	const shuba::platform::ImagePixels source = test_pixels();
	const shuba::platform::PlatformOperationContext encode_context{
		.operation_id	= operation_id("operation-r05-encode"),
		.operation_type = shuba::platform::ProgressOperationType::PhotoImport};

	shuba::platform::PlatformValueResult<shuba::platform::MediaWriteResult>
		encoded = codec.encode_internal_photo(
			shuba::platform::InternalPhotoEncodeRequest{
				.pixels		 = source,
				.output_path = output_path,
				.settings =
					shuba::platform::default_internal_photo_encode_settings()},
			encode_context, progress, cancellation);

	REQUIRE(encoded.succeeded());
	REQUIRE(encoded.value->file_path == output_path);
	REQUIRE(encoded.value->bytes_written > std::uint64_t{0});
	REQUIRE(encoded.value->width == source.width);
	REQUIRE(encoded.value->height == source.height);
	REQUIRE(std::filesystem::file_size(output_path)
			== encoded.value->bytes_written);
	REQUIRE(has_progress_message(
		progress, shuba::platform::ProgressMessageId::JpegXlEncodeStarted));
	REQUIRE(has_progress_message(
		progress, shuba::platform::ProgressMessageId::JpegXlEncodeCompleted));

	progress.clear();
	const shuba::platform::PlatformOperationContext decode_context{
		.operation_id	= operation_id("operation-r05-decode"),
		.operation_type = shuba::platform::ProgressOperationType::ImagePreview};
	shuba::platform::PlatformValueResult<shuba::platform::ImagePixels> decoded =
		codec.decode_internal_photo(
			shuba::platform::InternalPhotoDecodeRequest{.input_path =
															output_path},
			decode_context, progress, cancellation);

	REQUIRE(decoded.succeeded());
	REQUIRE(decoded.value->width == source.width);
	REQUIRE(decoded.value->height == source.height);
	REQUIRE(decoded.value->format == shuba::platform::PixelFormat::Rgba8);
	REQUIRE(decoded.value->bytes.size() == source.bytes.size());
	REQUIRE(shuba::platform::validate_image_pixels(*decoded.value).valid());
	REQUIRE(has_progress_message(
		progress, shuba::platform::ProgressMessageId::JpegXlDecodeStarted));
	REQUIRE(has_progress_message(
		progress, shuba::platform::ProgressMessageId::JpegXlDecodeCompleted));
}

TEST_CASE("R05 older JPEG XL media remains readable after a codec upgrade",
		  "[r05][jpeg-xl][compatibility]") {
	// A lossless 2x2 RGBA red/green/blue/white image encoded by libjxl 0.11.
	// Keep the bytes fixed so an encoder change cannot mask a decoder change.
	constexpr std::array<std::uint8_t, 46> encoded{
		0xff, 0x0a, 0x08, 0x10, 0xb0, 0x12, 0x08, 0x10, 0x10, 0x00, 0x88, 0x00,
		0x4b, 0x18, 0x8b, 0x15, 0x0a, 0x25, 0x01, 0xe7, 0x4d, 0x3f, 0x80, 0x57,
		0xbf, 0x80, 0x10, 0x00, 0xe4, 0x5f, 0xff, 0xaf, 0xb8, 0xb5, 0x11, 0x1c,
		0x1f, 0x54, 0xbf, 0xdf, 0xa0, 0x08, 0xef, 0x28, 0xa4, 0x59};
	TemporaryDirectory temporary{"shuba-r05-legacy"};
	const auto path = temporary.path() / "legacy.jxl";
	std::ofstream output{path, std::ios::binary};
	output.write(reinterpret_cast<const char*>(encoded.data()), encoded.size());
	output.close();
	REQUIRE(output.good());

	shuba::platform::JpegXlInternalPhotoCodec codec;
	shuba::platform::ProgressCollector progress;
	shuba::platform::NeverCancelledToken cancellation;
	const shuba::platform::PlatformOperationContext context{
		.operation_id	= operation_id("operation-r05-legacy"),
		.operation_type = shuba::platform::ProgressOperationType::ImagePreview};
	SECTION("complete image") {
		const auto decoded = codec.decode_internal_photo(
			{.input_path = path}, context, progress, cancellation);
		REQUIRE(decoded.succeeded());
		REQUIRE(decoded.value->width == 2);
		REQUIRE(decoded.value->height == 2);
		const std::vector<std::uint8_t> expected{
			255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255, 255, 255, 255, 255};
		REQUIRE(decoded.value->bytes == expected);
	}
	SECTION("truncated image") {
		std::filesystem::resize_file(path, encoded.size() / 2);
		const auto decoded = codec.decode_internal_photo(
			{.input_path = path}, context, progress, cancellation);
		REQUIRE_FALSE(decoded.succeeded());
		REQUIRE_FALSE(decoded.value.has_value());
		REQUIRE_FALSE(has_progress_message(
			progress,
			shuba::platform::ProgressMessageId::JpegXlDecodeCompleted));
	}
}

TEST_CASE("R05 real JPEG XL codec preserves cancellation before work",
		  "[r05][jpeg-xl][cancellation]") {
	TemporaryDirectory temporary{"shuba-r05-jpeg-xl-cancel"};
	const std::filesystem::path output_path =
		temporary.path() / "cancelled.jxl";
	shuba::platform::JpegXlInternalPhotoCodec codec;
	shuba::platform::ProgressCollector progress;
	shuba::platform::ManualCancellationToken cancellation;
	cancellation.request_cancellation();
	const shuba::platform::PlatformOperationContext context{
		.operation_id	= operation_id("operation-r05-cancel"),
		.operation_type = shuba::platform::ProgressOperationType::PhotoImport};

	shuba::platform::PlatformValueResult<shuba::platform::MediaWriteResult>
		encoded = codec.encode_internal_photo(
			shuba::platform::InternalPhotoEncodeRequest{
				.pixels		 = test_pixels(),
				.output_path = output_path,
				.settings =
					shuba::platform::default_internal_photo_encode_settings()},
			context, progress, cancellation);

	REQUIRE(encoded.was_user_cancelled());
	REQUIRE_FALSE(std::filesystem::exists(output_path));
	REQUIRE(progress.events().empty());
}

TEST_CASE(
	"R05 a JPEG XL encode cannot truncate a different photo at its destination",
	"[r05][jpeg-xl][collision]") {
	using namespace shuba::platform;
	TemporaryDirectory temporary{"shuba-r05-exclusive-create"};
	const auto output = temporary.path() / "existing.jxl";
	std::ofstream{output, std::ios::binary} << "original";
	JpegXlInternalPhotoCodec codec;
	ProgressCollector progress;
	NeverCancelledToken cancellation;
	const PlatformOperationContext context{
		.operation_id	= operation_id("operation-exclusive"),
		.operation_type = ProgressOperationType::PhotoImport};
	const auto result = codec.encode_internal_photo(
		{.pixels	  = test_pixels(),
		 .output_path = output,
		 .settings	  = default_internal_photo_encode_settings()},
		context, progress, cancellation);
	CHECK(result.failed());
	std::string contents;
	std::ifstream{output, std::ios::binary} >> contents;
	CHECK(contents == "original");
}
