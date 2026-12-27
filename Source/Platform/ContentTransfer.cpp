#include "Platform/ContentTransfer.hpp"

#include "Core/Identifier.hpp"

#include <array>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <utility>

namespace shuba::platform {
namespace {
namespace fs   = std::filesystem;
using Category = core::OperationResultCategory;
using Severity = core::DiagnosticSeverity;

core::Diagnostic source_error() {
	return {.severity = Severity::WriteBlockingError,
			.code	  = "source-read-failed",
			.message  = "Source content could not be read completely."};
}

core::Diagnostic write_error(Category category) {
	return {.severity = Severity::WriteBlockingError,
			.code	  = category == Category::TemporaryStorageFailure
							? "staging-write-failed"
							: "destination-write-failed",
			.message  = "Destination file could not be saved."};
}

bool prepare_directory(const fs::path& directory) {
	if (directory.empty())
		return false;
	std::error_code error;
	fs::create_directories(directory, error);
	return !error && fs::is_directory(fs::symlink_status(directory, error))
		   && !error;
}

// Keep the new path exclusively owned until the final flush and close. A
// cancelled or failed transfer must never remove another operation's file.
class NewFile final {
public:
	explicit NewFile(fs::path path)
		: name(std::move(path))
		, file(name, std::ios::binary | std::ios::noreplace)
		, owned(file.is_open()) {}
	NewFile(const NewFile&)			   = delete;
	NewFile& operator=(const NewFile&) = delete;
	NewFile(NewFile&&)				   = delete;
	NewFile& operator=(NewFile&&)	   = delete;
	~NewFile() {
		if (!owned)
			return;
		if (file.is_open())
			file.close();
		std::error_code ignored;
		fs::remove(name, ignored);
	}
	[[nodiscard]] bool opened() const { return owned; }

	ContentTransfer::Output output(fs::path publish_as = {}) {
		return {.write = [this](std::span<const char> bytes) {
			file.write(bytes.data(),
					   static_cast<std::streamsize>(bytes.size()));
			return file.good();
		}, .finish = [this, destination = std::move(publish_as)] {
			file.close();
			if (!file)
				return false;
			if (!destination.empty()) {
				std::error_code error;
				fs::rename(name, destination, error);
				if (error)
					return false;
			}
			owned = false;
			return true;
		}};
	}

private:
	fs::path name;
	std::ofstream file;
	bool owned;
};

ContentTransfer::Input local_input(const fs::path& path, std::ifstream& file) {
	std::error_code error;
	if (!fs::is_regular_file(path, error))
		return {};
	const auto size = fs::file_size(path, error);
	if (error)
		return {};
	file.open(path, std::ios::binary);
	if (!file)
		return {};
	return {
		.size = size,
		.read = [&file](std::span<char> buffer) -> std::optional<std::size_t> {
		file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
		if (file.bad() || (file.fail() && !file.eof()))
			return std::nullopt;
		return static_cast<std::size_t>(file.gcount());
	}};
}
}	 // namespace

PlatformValueResult<std::uint64_t> ContentTransfer::copy(
	const Input& input, const Output& output, Category failure) const {
	if (cancellation.cancellation_requested())
		return platform_value_user_cancelled<std::uint64_t>();
	const auto unavailable = [] {
		return platform_value_failure<std::uint64_t>(
			Category::SourceUnavailable, source_error());
	};
	if (!input.read)
		return unavailable();
	if (!output.write || !output.finish)
		return platform_value_failure<std::uint64_t>(failure,
													 write_error(failure));
	std::uint64_t copied{};
	const auto report = [&](std::string phase, ProgressMessageId id,
							std::string message) {
		progress.publish_progress(
			{.operation_id	 = context.operation_id,
			 .operation_type = context.operation_type,
			 .phase			 = std::move(phase),
			 .message_id	 = id,
			 .current_units	 = copied,
			 .total_units	 = input.size,
			 .message		 = std::move(message),
			 .cancellable	 = id != ProgressMessageId::CopyCompleted});
	};
	report("copy-started", ProgressMessageId::CopyStarted, "Copy started.");
	std::array<char, 32768> buffer{};
	for (;;) {
		if (cancellation.cancellation_requested())
			return platform_value_user_cancelled<std::uint64_t>();
		const auto read = input.read(buffer);
		if (cancellation.cancellation_requested())
			return platform_value_user_cancelled<std::uint64_t>();
		if (!read || *read > buffer.size())
			return unavailable();
		if (*read == 0)
			break;
		if (input.size && *input.size > 0 && *read > *input.size - copied)
			return unavailable();
		if (!output.write({buffer.data(), *read}))
			return platform_value_failure<std::uint64_t>(failure,
														 write_error(failure));
		copied += *read;
		report("copying", ProgressMessageId::Copying, "Copying content.");
	}
	if (cancellation.cancellation_requested())
		return platform_value_user_cancelled<std::uint64_t>();
	// Some providers report 0 for an unknown length. A positive advertised
	// length must be satisfied even when a provider reports early EOF.
	if (copied == 0 || (input.size && *input.size > 0 && *input.size != copied))
		return unavailable();
	if (!output.finish())
		return platform_value_failure<std::uint64_t>(failure,
													 write_error(failure));
	report("copy-completed", ProgressMessageId::CopyCompleted,
		   "Copy completed.");
	return platform_value_success(copied);
}

PlatformValueResult<StagedContent> ContentTransfer::stage_local(
	const ContentStagingRequest& request) const {
	if (cancellation.cancellation_requested())
		return platform_value_user_cancelled<StagedContent>();
	std::ifstream file;
	auto input = local_input(request.source.local_path, file);
	if (request.source.byte_count && *request.source.byte_count > 0
		&& input.size != request.source.byte_count)
		return platform_value_failure<StagedContent>(
			Category::SourceUnavailable, source_error());
	return stage(request, input, request.source.display_name);
}

PlatformValueResult<StagedContent> ContentTransfer::stage(
	const ContentStagingRequest& request, const Input& input,
	std::string display_name) const {
	if (cancellation.cancellation_requested())
		return platform_value_user_cancelled<StagedContent>();
	if (!input.read)
		return platform_value_failure<StagedContent>(
			Category::SourceUnavailable, source_error());
	const auto& name = request.target_file_name;
	if (request.target_directory.empty()
		|| name != sanitize_platform_file_name(name, "staged-content"))
		return platform_value_failure<StagedContent>(
			Category::ValidationFailure,
			{.severity = Severity::ActionValidationError,
			 .code	   = "invalid-staging-path",
			 .message =
				 "A staging directory and safe file name are required."});
	const auto path		   = request.target_directory / name;
	constexpr auto failure = Category::TemporaryStorageFailure;
	if (!prepare_directory(request.target_directory))
		return platform_value_failure<StagedContent>(failure,
													 write_error(failure));
	NewFile output(path);
	if (!output.opened())
		return platform_value_failure<StagedContent>(failure,
													 write_error(failure));
	auto result = copy(input, output.output(), failure);
	if (!result.succeeded())
		return {.category	 = result.category,
				.diagnostics = std::move(result.diagnostics)};
	return platform_value_success(
		StagedContent{.staged_path	= path,
					  .display_name = std::move(display_name),
					  .byte_count	= result.value});
}

core::OperationResult ContentTransfer::export_local(
	const DocumentCopyRequest& request) const {
	if (cancellation.cancellation_requested())
		return core::OperationResult::user_cancelled();
	std::ifstream file;
	const auto input = local_input(request.temp_source_path, file);
	if (!input.read)
		return core::OperationResult::failure(Category::SourceUnavailable,
											  source_error());
	const auto& destination = request.destination.local_path;
	const auto failure		= [] {
		 constexpr auto category = Category::DestinationUnavailable;
		 return core::OperationResult::failure(category, write_error(category));
	};
	const auto directory = destination.parent_path();
	if (destination.filename().empty() || !prepare_directory(directory))
		return failure();
	std::error_code error;
	const auto status = fs::symlink_status(destination, error);
	if (status.type() != fs::file_type::not_found
		&& (!fs::is_regular_file(status)
			|| fs::equivalent(request.temp_source_path, destination, error)
			|| error))
		return failure();
	// Only plain local paths support a sibling and atomic rename. Provider
	// grants are limited to the single user-selected document.
	core::RandomIdentifierSource ids;
	NewFile output(
		directory
		/ (".shuba-export-" + ids.next_operation_identifier().value()));
	if (!output.opened())
		return failure();
	return export_document(input, output.output(destination));
}

core::OperationResult ContentTransfer::export_document(
	const Input& input, const Output& output) const {
	auto result = copy(input, output, Category::DestinationUnavailable);
	if (result.succeeded())
		return core::OperationResult::success();
	if (result.was_user_cancelled())
		return core::OperationResult::user_cancelled();
	return core::OperationResult::failure(
		result.category, std::move(result.diagnostics.front()));
}
}	 // namespace shuba::platform
