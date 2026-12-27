#include "Platform/JuceZipArchive.hpp"

#include "Platform/ZipReader.hpp"

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <system_error>
#include <utility>

namespace shuba::platform {
namespace {
constexpr std::uint64_t classic_zip_limit  = 0xffff'ffffULL;

[[nodiscard]] core::Diagnostic make_diagnostic(
	core::DiagnosticSeverity severity, std::string code, std::string message,
	std::string technical_details = {}) {
	return core::Diagnostic{.severity		   = severity,
							.code			   = std::move(code),
							.message		   = std::move(message),
							.technical_details = std::move(technical_details)};
}

template<class Value>
[[nodiscard]] PlatformValueResult<Value> zip_failure(
	core::OperationResultCategory category, core::DiagnosticSeverity severity,
	std::string code, std::string message, std::string technical_details = {}) {
	return platform_value_failure<Value>(
		category, make_diagnostic(severity, std::move(code), std::move(message),
								  std::move(technical_details)));
}

[[nodiscard]] juce::File file_from_path(const std::filesystem::path& path) {
	return juce::File::getCurrentWorkingDirectory().getChildFile(
		juce::String{path.string()});
}

namespace fs	 = std::filesystem;
using Inspection = PlatformValueResult<ZipArchiveInspection>;
using zip_detail::TransferResult;

// JUCE takes ownership of all entry streams before writing the first byte.
// Defer opening until the first read so a large catalog uses one descriptor.
class BackupInputStream final : public juce::InputStream {
public:
	BackupInputStream(juce::File path, juce::int64 bytes,
					  CancellationToken& cancellation, ProgressSink& sink,
					  ProgressEvent progress)
		: source(std::move(path))
		, length(bytes)
		, token(cancellation)
		, events(sink)
		, started(std::move(progress)) {}
	juce::int64 getTotalLength() override { return length; }
	juce::int64 getPosition() override {
		return input ? input->getPosition() : 0;
	}
	bool setPosition(juce::int64 pos) override {
		return input ? input->setPosition(pos) : pos == 0;
	}
	bool isExhausted() override {
		return input && input->getPosition() == length;
	}
	int read(void* buffer, int count) override {
		if (!input) {
			events.publish_progress(started);
			input = source.createInputStream();
			if (!input || input->getTotalLength() != length)
				return -1;
		}
		if (token.cancellation_requested())
			return -1;
		if (isExhausted())
			return 0;
		const int actual = input->read(buffer, count);
		if (actual <= 0 || input->getPosition() > length)
			return -1;
		return actual;
	}

private:
	juce::File source;
	juce::int64 length;
	CancellationToken& token;
	ProgressSink& events;
	ProgressEvent started;
	std::unique_ptr<juce::FileInputStream> input;
};

bool real_directory(const fs::path& path) {
	std::error_code error;
	const auto status = fs::symlink_status(path, error);
	if (status.type() != fs::file_type::not_found)
		return !error && fs::is_directory(status);
	return fs::create_directory(path, error) && !error;
}

// The root is chosen by the app. No path component from the archive may
// redirect writes to a link, including a link left by an earlier operation.
TransferResult extract_entry(std::istream& source,
							 const zip_detail::Entry& entry,
							 const ZipArchiveExtractRequest& request,
							 CancellationToken& cancellation) {
	const auto relative = fs::path{entry.info.archive_path};
	auto parent			= request.target_directory;
	for (const auto& part : relative.parent_path()) {
		parent /= part;
		if (!real_directory(parent))
			return TransferResult::WriteFailed;
	}
	if (entry.info.directory)
		return zip_detail::read_entry(source, entry, nullptr, cancellation);
	const auto target = parent / relative.filename();
	std::error_code error;
	const auto status	 = fs::symlink_status(target, error);
	const bool replacing = status.type() != fs::file_type::not_found;
	if (replacing
		&& (error || !request.overwrite_files || !fs::is_regular_file(status)
			|| fs::equivalent(request.archive_path, target, error) || error))
		return TransferResult::WriteFailed;
	// Never truncate an existing file before the replacement has been
	// completely verified and flushed, even with explicit overwrite.
	const auto output =
		replacing
			? parent
				  / (".shuba-extract-" + juce::Uuid{}.toString().toStdString())
			: target;
	std::ofstream out(output, std::ios::binary | std::ios::noreplace);
	if (!out)
		return TransferResult::WriteFailed;
	auto result = zip_detail::read_entry(source, entry, &out, cancellation);
	out.close();
	if (result == TransferResult::Success && !out)
		result = TransferResult::WriteFailed;
	if (result == TransferResult::Success
		&& cancellation.cancellation_requested())
		result = TransferResult::Cancelled;
	if (result == TransferResult::Success && replacing) {
		fs::rename(output, target, error);
		if (error)
			result = TransferResult::WriteFailed;
	}
	if (result != TransferResult::Success)
		fs::remove(output, error);
	return result;
}

Inspection storage_error(std::string code, std::string message,
						 std::string details) {
	return zip_failure<ZipArchiveInspection>(
		core::OperationResultCategory::TemporaryStorageFailure,
		core::DiagnosticSeverity::WriteBlockingError, std::move(code),
		std::move(message), std::move(details));
}

Inspection read_archive(const fs::path& archive,
						const ZipArchiveExtractRequest* extract,
						const PlatformOperationContext& context,
						ProgressSink& progress, CancellationToken& cancel) {
	if (cancel.cancellation_requested())
		return platform_value_user_cancelled<ZipArchiveInspection>();
	std::error_code error;
	if (!fs::is_regular_file(fs::symlink_status(archive, error)) || error)
		return zip_failure<ZipArchiveInspection>(
			core::OperationResultCategory::SourceUnavailable,
			core::DiagnosticSeverity::WriteBlockingError,
			"zip-archive-unavailable", "ZIP archive file is unavailable.",
			archive.string());
	std::ifstream source(archive, std::ios::binary | std::ios::ate);
	const auto size = source.tellg();
	if (!source || size < 0)
		return zip_failure<ZipArchiveInspection>(
			core::OperationResultCategory::SourceUnavailable,
			core::DiagnosticSeverity::WriteBlockingError,
			"zip-archive-unavailable", "ZIP archive could not be opened.",
			archive.string());

	ZipArchiveInspection inspection{.archive_byte_count =
										static_cast<std::uint64_t>(size)};
	auto directory = zip_detail::read_directory(
		source, inspection.archive_byte_count, cancel);
	if (!directory.succeeded())
		return {.category	 = directory.category,
				.diagnostics = std::move(directory.diagnostics)};
	const auto total = directory.value->entries.size();
	if (extract) {
		const auto& root = extract->target_directory;
		if (!root.empty())
			fs::create_directories(root, error);
		if (root.empty() || error || !real_directory(root))
			return storage_error(
				"zip-extract-directory-unavailable",
				"ZIP extraction target directory could not be created.",
				root.string());
		const auto space = fs::space(root, error);
		if (!error && directory.value->total_bytes > space.available)
			return storage_error("zip-extract-space-insufficient",
								 "Not enough free space to unpack this backup.",
								 std::to_string(directory.value->total_bytes));
	}

	auto publish = [&](bool complete) {
		progress.publish_progress(
			{.operation_id	 = context.operation_id,
			 .operation_type = context.operation_type,
			 .phase			 = extract ? (complete ? "zip-extract-completed"
												   : "zip-extracting")
									   : "zip-inspecting",
			 .message_id =
				 extract ? (complete ? ProgressMessageId::ZipExtractCompleted
									 : ProgressMessageId::ZipExtracting)
						 : ProgressMessageId::ZipInspecting,
			 .current_units = inspection.entries.size(),
			 .total_units	= total,
			 .message		= extract
								  ? (complete ? "ZIP archive extraction completed."
											  : "Extracting ZIP archive.")
								  : "Inspecting ZIP archive entries.",
			 .cancellable	= !complete});
	};
	inspection.entries.reserve(total);
	for (auto& entry : directory.value->entries) {
		publish(false);
		if (cancel.cancellation_requested())
			return platform_value_user_cancelled<ZipArchiveInspection>();
		const auto status =
			extract ? extract_entry(source, entry, *extract, cancel)
					: zip_detail::read_entry(source, entry, nullptr, cancel);
		switch (status) {
			case TransferResult::Cancelled:
				return platform_value_user_cancelled<ZipArchiveInspection>();
			case TransferResult::WriteFailed:
				return storage_error("zip-extract-entry-failed",
									 "ZIP entry could not be written safely.",
									 entry.info.archive_path);
			case TransferResult::Damaged:
				return zip_failure<ZipArchiveInspection>(
					core::OperationResultCategory::ValidationFailure,
					core::DiagnosticSeverity::WriteBlockingError,
					"zip-entry-damaged",
					"ZIP entry data does not match the recorded size or "
					"checksum.",
					entry.info.archive_path);
			case TransferResult::Success:
				break;
		}
		inspection.largest_entry_byte_count = std::max(
			inspection.largest_entry_byte_count, entry.info.uncompressed_bytes);
		inspection.entries.push_back(std::move(entry.info));
	}
	inspection.classic_zip64_risk_observed =
		inspection.archive_byte_count >= classic_zip_limit
		|| inspection.largest_entry_byte_count >= classic_zip_limit;
	publish(true);
	return platform_value_success(std::move(inspection));
}
}	 // namespace

PlatformValueResult<ZipArchiveInspection>
JuceZipArchiveService::build_zip_archive(
	const ZipArchiveBuildRequest& request,
	const PlatformOperationContext& context, ProgressSink& progress_sink,
	CancellationToken& cancellation_token) {
	if (cancellation_token.cancellation_requested())
		return platform_value_user_cancelled<ZipArchiveInspection>();
	if (request.output_path.empty()) {
		return zip_failure<ZipArchiveInspection>(
			core::OperationResultCategory::ValidationFailure,
			core::DiagnosticSeverity::ActionValidationError,
			"zip-output-path-empty", "ZIP output path is required.");
	}
	if (request.entries.empty()) {
		return zip_failure<ZipArchiveInspection>(
			core::OperationResultCategory::ValidationFailure,
			core::DiagnosticSeverity::ActionValidationError,
			"zip-entry-list-empty",
			"ZIP archive must contain at least one file entry.");
	}
	if (request.entries.size() > 65535U)
		return zip_failure<ZipArchiveInspection>(
			core::OperationResultCategory::ValidationFailure,
			core::DiagnosticSeverity::ActionValidationError,
			"zip-too-many-entries",
			"Too many entries for a classic ZIP archive.");
	if (request.compression_level < 0 || request.compression_level > 9) {
		return zip_failure<ZipArchiveInspection>(
			core::OperationResultCategory::ValidationFailure,
			core::DiagnosticSeverity::ActionValidationError,
			"zip-compression-level-invalid",
			"ZIP compression level must be in the range 0..9.");
	}

	progress_sink.publish_progress(ProgressEvent{
		.operation_id	= context.operation_id,
		.operation_type = context.operation_type,
		.phase			= "zip-build-started",
		.message_id		= ProgressMessageId::ZipBuildStarted,
		.current_units	= std::uint64_t{0},
		.total_units	= static_cast<std::uint64_t>(request.entries.size()),
		.message		= "ZIP archive build started.",
		.cancellable	= true});

	std::set<std::string> archive_paths;
	juce::ZipFile::Builder builder;
	for (const ZipArchiveEntrySource& entry : request.entries) {
		if (cancellation_token.cancellation_requested())
			return platform_value_user_cancelled<ZipArchiveInspection>();
		if (!zip_archive_path_is_safe(entry.archive_path)
			|| entry.archive_path.ends_with('/')) {
			return zip_failure<ZipArchiveInspection>(
				core::OperationResultCategory::ValidationFailure,
				core::DiagnosticSeverity::ActionValidationError,
				"zip-entry-path-unsafe",
				"ZIP entry path is not safe and relative.", entry.archive_path);
		}
		const std::pair<std::set<std::string>::iterator, bool> inserted =
			archive_paths.insert(entry.archive_path);
		if (!inserted.second) {
			return zip_failure<ZipArchiveInspection>(
				core::OperationResultCategory::ValidationFailure,
				core::DiagnosticSeverity::ActionValidationError,
				"zip-entry-path-duplicate",
				"ZIP archive cannot contain duplicate entry paths.",
				entry.archive_path);
		}

		std::error_code error;
		if (!fs::is_regular_file(fs::symlink_status(entry.source_path, error))
			|| error) {
			return zip_failure<ZipArchiveInspection>(
				core::OperationResultCategory::SourceUnavailable,
				core::DiagnosticSeverity::WriteBlockingError,
				"zip-source-file-unavailable",
				"Source file for ZIP entry is not readable as a regular file.",
				entry.source_path.string());
		}

		const auto size = fs::file_size(entry.source_path, error);
		if (error || size >= classic_zip_limit)
			return zip_failure<ZipArchiveInspection>(
				core::OperationResultCategory::ValidationFailure,
				core::DiagnosticSeverity::WriteBlockingError,
				"zip-entry-size-invalid",
				"Source file size cannot be represented in a classic ZIP "
				"archive.",
				entry.archive_path);
		auto file = file_from_path(entry.source_path);
		ProgressEvent writing{.operation_id	  = context.operation_id,
							  .operation_type = context.operation_type,
							  .phase		  = "zip-build-writing",
							  .message_id = ProgressMessageId::ZipBuildWriting,
							  .current_units = archive_paths.size() - 1,
							  .total_units	 = request.entries.size(),
							  .message		 = "Writing ZIP archive.",
							  .cancellable	 = true};
		builder.addEntry(
			std::make_unique<BackupInputStream>(
				file, static_cast<juce::int64>(size), cancellation_token,
				progress_sink, std::move(writing)),
			request.compression_level, juce::String{entry.archive_path},
			file.getLastModificationTime());
	}

	std::error_code error;
	if (request.output_path.has_parent_path())
		std::filesystem::create_directories(request.output_path.parent_path(),
											error);
	if (error) {
		return zip_failure<ZipArchiveInspection>(
			core::OperationResultCategory::TemporaryStorageFailure,
			core::DiagnosticSeverity::WriteBlockingError,
			"zip-output-directory-unavailable",
			"ZIP output directory could not be created.", error.message());
	}

	if (!std::ofstream{request.output_path,
					   std::ios::binary | std::ios::noreplace})
		return storage_error("zip-output-unavailable",
							 "A new ZIP output file could not be created.",
							 request.output_path.string());
	bool keep = false;
	juce::ScopeGuard remove_incomplete{[&] {
		if (!keep)
			fs::remove(request.output_path, error);
	}};
	juce::File output_file = file_from_path(request.output_path);
	std::unique_ptr<juce::FileOutputStream> output =
		output_file.createOutputStream();
	if (output == nullptr || output->failedToOpen()) {
		return zip_failure<ZipArchiveInspection>(
			core::OperationResultCategory::TemporaryStorageFailure,
			core::DiagnosticSeverity::WriteBlockingError,
			"zip-output-unavailable", "ZIP output file could not be opened.",
			request.output_path.string());
	}
	if (!builder.writeToStream(*output, nullptr)) {
		if (cancellation_token.cancellation_requested())
			return platform_value_user_cancelled<ZipArchiveInspection>();
		return zip_failure<ZipArchiveInspection>(
			core::OperationResultCategory::TemporaryStorageFailure,
			core::DiagnosticSeverity::WriteBlockingError, "zip-write-failed",
			"JUCE ZIP builder failed to write the archive.",
			request.output_path.string());
	}
	output->flush();
	if (output->getStatus().failed()) {
		const std::string details =
			output->getStatus().getErrorMessage().toStdString();
		return zip_failure<ZipArchiveInspection>(
			core::OperationResultCategory::TemporaryStorageFailure,
			core::DiagnosticSeverity::WriteBlockingError, "zip-flush-failed",
			"ZIP output file could not be flushed.", details);
	}
	output.reset();

	progress_sink.publish_progress(
		ProgressEvent{.operation_id	  = context.operation_id,
					  .operation_type = context.operation_type,
					  .phase		  = "zip-build-validating",
					  .message_id	  = ProgressMessageId::ZipBuildValidating,
					  .message		  = "Validating ZIP archive.",
					  .cancellable	  = true});
	auto inspected = inspect_zip_archive(request.output_path, context,
										 progress_sink, cancellation_token);
	keep		   = inspected.succeeded();
	return inspected;
}

PlatformValueResult<ZipArchiveInspection>
JuceZipArchiveService::inspect_zip_archive(
	const std::filesystem::path& archive_path,
	const PlatformOperationContext& context, ProgressSink& progress_sink,
	CancellationToken& cancellation_token) {
	return read_archive(archive_path, nullptr, context, progress_sink,
						cancellation_token);
}

PlatformValueResult<ZipArchiveInspection>
JuceZipArchiveService::validate_zip_archive(
	const ZipArchiveValidationRequest& request,
	const PlatformOperationContext& context, ProgressSink& progress_sink,
	CancellationToken& cancellation_token) {
	PlatformValueResult<ZipArchiveInspection> inspected = inspect_zip_archive(
		request.archive_path, context, progress_sink, cancellation_token);
	if (!inspected.succeeded())
		return inspected;

	std::set<std::string> entries;
	for (const ZipArchiveEntryInfo& entry : inspected.value->entries)
		entries.insert(entry.archive_path);

	for (const std::string& required_entry : request.required_entries) {
		if (request.reject_unsafe_paths
			&& !zip_archive_path_is_safe(required_entry)) {
			return zip_failure<ZipArchiveInspection>(
				core::OperationResultCategory::ValidationFailure,
				core::DiagnosticSeverity::ActionValidationError,
				"zip-required-entry-path-unsafe",
				"Required ZIP entry path is unsafe.", required_entry);
		}
		if (!entries.contains(required_entry)) {
			return zip_failure<ZipArchiveInspection>(
				core::OperationResultCategory::ValidationFailure,
				core::DiagnosticSeverity::WriteBlockingError,
				"zip-required-entry-missing",
				"ZIP archive does not contain a required catalog entry.",
				required_entry);
		}
	}

	return inspected;
}

PlatformValueResult<ZipArchiveInspection>
JuceZipArchiveService::extract_zip_archive(
	const ZipArchiveExtractRequest& request,
	const PlatformOperationContext& context, ProgressSink& progress_sink,
	CancellationToken& cancellation_token) {
	return read_archive(request.archive_path, &request, context, progress_sink,
						cancellation_token);
}
}	 // namespace shuba::platform
