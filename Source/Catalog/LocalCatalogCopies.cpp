#include "Catalog/LocalCatalogCopies.hpp"

#include "Catalog/BackupWorkspace.hpp"
#include "Persistence/CatalogStorage.hpp"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <system_error>
#include <utility>

namespace shuba::catalog {
namespace {
namespace fs   = std::filesystem;
using Kind	   = LocalCatalogKind;
using Category = core::OperationResultCategory;
using Paths	   = platform::AppPrivatePaths;

core::Diagnostic issue(std::string code, std::string message,
					   const fs::path& path) {
	return {.severity		   = core::DiagnosticSeverity::RecoverableWarning,
			.code			   = std::move(code),
			.message		   = std::move(message),
			.technical_details = path.string()};
}

fs::file_type type_of(const fs::path& path) {
	std::error_code error;
	return fs::symlink_status(path, error).type();
}

bool valid_layout(const Paths& paths) {
	const auto layout =
		persistence::make_catalog_container_layout(paths.app_private_root);
	return !paths.app_private_root.empty()
		   && type_of(paths.app_private_root) == fs::file_type::directory
		   && paths.active_catalog_root == layout.active_catalog_root
		   && paths.operation_tmp_root == layout.operation_tmp_root
		   && type_of(paths.operation_tmp_root) == fs::file_type::directory;
}

fs::path parent_of(const Paths& paths, Kind kind) {
	if (kind == Kind::BeforeReplacement)
		return paths.app_private_root
			   / persistence::catalog_rollbacks_directory_name;
	return paths.operation_tmp_root
		   / persistence::replacement_work_directory_name;
}

std::optional<fs::path> source_path(const Paths& paths,
									const LocalCatalogCopy& copy) {
	const auto parent = parent_of(paths, copy.kind);
	if (type_of(parent) != fs::file_type::directory)
		return std::nullopt;
	const auto group = parent / copy.group;
	fs::path source;
	switch (copy.kind) {
		case Kind::BeforeReplacement:
			if (!copy.saved_at
				|| persistence::previous_copy_time(copy.group) != copy.saved_at)
				return std::nullopt;
			source = group;
			break;
		case Kind::Interrupted:
			if (copy.saved_at
				|| !core::validate_file_safe_identifier_text(copy.group)
				|| type_of(group) != fs::file_type::directory)
				return std::nullopt;
			source = group / persistence::parked_catalog_directory_name;
			break;
	}
	if (source.empty() || type_of(source) != fs::file_type::directory
		|| type_of(source / persistence::manifest_file_path)
			   != fs::file_type::regular)
		return std::nullopt;
	return source;
}

auto start(core::IdentifierSource& ids, core::OperationGate& gate,
		   platform::ProgressSink& progress,
		   platform::CancellationToken& cancellation) {
	return platform::try_start_platform_operation(
		gate,
		{.operation_kind = core::OperationKind::BackupImport,
		 .operation_id	 = ids.next_operation_identifier(),
		 .operation_type = platform::ProgressOperationType::BackupImport},
		progress, cancellation);
}

Category copy_file_for_review(
	const fs::path& source, const fs::path& destination,
	const platform::ScopedPlatformOperation& operation) {
	std::error_code error;
	const auto expected = fs::file_size(source, error);
	if (error || type_of(source) != fs::file_type::regular)
		return Category::SourceUnavailable;
	std::ifstream input(source, std::ios::binary);
	if (!input)
		return Category::SourceUnavailable;
	fs::create_directories(destination.parent_path(), error);
	if (error)
		return Category::TemporaryStorageFailure;
	std::ofstream output(destination, std::ios::binary | std::ios::noreplace);
	if (!output)
		return Category::TemporaryStorageFailure;
	std::array<char, 32768> buffer{};
	std::uintmax_t copied{};
	while (copied < expected) {
		if (operation.cancellation_requested())
			return Category::UserCancelled;
		const auto amount = static_cast<std::streamsize>(
			std::min<std::uintmax_t>(buffer.size(), expected - copied));
		if (!input.read(buffer.data(), amount))
			return Category::SourceUnavailable;
		if (!output.write(buffer.data(), amount))
			return Category::TemporaryStorageFailure;
		copied += static_cast<std::uintmax_t>(amount);
	}
	if (input.peek() != std::char_traits<char>::eof() || input.bad())
		return Category::SourceUnavailable;
	output.close();
	return output ? Category::Success : Category::TemporaryStorageFailure;
}

// Re-use the user's catalog data, never a previous process's startup marker,
// diagnostics or scratch space. Preserve unknown catalog files and orphan
// media.
Category copy_for_review(const fs::path& source, const fs::path& destination,
						 const platform::ScopedPlatformOperation& operation) {
	std::error_code error;
	std::uint64_t count = 0;
	for (fs::recursive_directory_iterator it{source, error}, end;
		 !error && it != end; it.increment(error)) {
		if (operation.cancellation_requested())
			return Category::UserCancelled;
		const auto relative = it->path().lexically_relative(source);
		if (relative.empty() || relative.is_absolute()
			|| *relative.begin() == "..")
			return Category::SourceUnavailable;
		if (relative == persistence::recovery_directory_path
			|| relative == persistence::active_catalog_tmp_directory_path
			|| relative == persistence::backup_directory_path
			|| relative == "diagnostic") {
			it.disable_recursion_pending();
			continue;
		}
		const auto type = type_of(it->path());
		if (type == fs::file_type::directory)
			continue;
		if (type != fs::file_type::regular)
			return Category::SourceUnavailable;
		const auto result =
			copy_file_for_review(it->path(), destination / relative, operation);
		if (result != Category::Success)
			return result;
		operation.publish_progress(
			"review-local-copy", platform::ProgressMessageId::ReviewLocalCopy,
			++count, std::nullopt, "Preparing a local catalog for review.",
			true);
	}
	return error ? Category::SourceUnavailable : Category::Success;
}
}	 // namespace

LocalCatalogList find_local_catalogs(
	const Paths& paths, core::IdentifierSource& identifiers,
	core::OperationGate& gate, platform::ProgressSink& progress,
	platform::CancellationToken& cancellation) {
	auto started = start(identifiers, gate, progress, cancellation);
	if (!started.succeeded())
		return {.category	 = started.category,
				.diagnostics = std::move(started.diagnostics)};
	const auto& operation = *started.operation;
	operation.publish_progress(
		"find-local-copies", platform::ProgressMessageId::FindLocalCopies, 0,
		std::nullopt, "Looking for earlier catalogs on this device.", true);
	if (!valid_layout(paths))
		return platform::platform_value_failure<std::vector<LocalCatalogCopy>>(
			Category::SourceUnavailable,
			issue("local-catalog-paths-invalid",
				  "Catalog folders are unavailable.", paths.app_private_root));
	auto result =
		platform::platform_value_success(std::vector<LocalCatalogCopy>{});
	auto& copies = *result.value;
	for (const auto kind : {Kind::BeforeReplacement, Kind::Interrupted}) {
		if (operation.cancellation_requested())
			return platform::platform_value_user_cancelled<
				std::vector<LocalCatalogCopy>>();
		const auto parent = parent_of(paths, kind);
		const auto type	  = type_of(parent);
		if (type == fs::file_type::not_found)
			continue;
		const auto unreadable = [&] {
			result.add_diagnostic(issue(
				"local-catalog-folder-unavailable",
				"One of the catalog copy folders could not be read.", parent));
		};
		if (type != fs::file_type::directory) {
			unreadable();
			continue;
		}
		std::error_code error;
		for (fs::directory_iterator it{parent, error}, end; !error && it != end;
			 it.increment(error)) {
			if (operation.cancellation_requested())
				return platform::platform_value_user_cancelled<
					std::vector<LocalCatalogCopy>>();
			LocalCatalogCopy copy{kind, it->path().filename().string()};
			if (kind == Kind::BeforeReplacement)
				copy.saved_at = persistence::previous_copy_time(copy.group);
			if (source_path(paths, copy))
				copies.push_back(std::move(copy));
		}
		if (error)
			unreadable();
	}
	std::ranges::sort(copies, [](const auto& a, const auto& b) {
		if (a.saved_at != b.saved_at)
			return a.saved_at > b.saved_at;
		return a.group < b.group;
	});
	return result;
}

BackupImportStagingResult review_local_catalog(
	const Paths& paths, const LocalCatalogCopy& copy,
	core::IdentifierSource& identifiers, const core::Clock& clock,
	core::OperationGate& gate, platform::ProgressSink& progress,
	platform::CancellationToken& cancellation) {
	auto started = start(identifiers, gate, progress, cancellation);
	if (!started.succeeded())
		return {.category	 = started.category,
				.diagnostics = std::move(started.diagnostics)};
	const auto& operation = *started.operation;
	operation.publish_progress(
		"review-local-copy", platform::ProgressMessageId::ReviewLocalCopy, 0,
		std::nullopt, "Preparing a local catalog for review.", true);
	if (operation.cancellation_requested())
		return {.category = Category::UserCancelled};
	// Resolve again after selection. A previous scan is not permission to
	// follow a changed directory, and the original is never used as staging.
	const auto source =
		valid_layout(paths) ? source_path(paths, copy) : std::nullopt;
	if (!source)
		return {.category	 = Category::SourceUnavailable,
				.diagnostics = {
					issue("local-catalog-unavailable",
						  "The previous catalog is no longer available.", {})}};
	BackupImportStagingResult result;
	backup_detail::BackupWorkspace review;
	if (!review.create(paths, backup_detail::BackupArea::Review,
					   operation.context().operation_id, result.diagnostics)) {
		result.category = Category::TemporaryStorageFailure;
		return result;
	}
	result.extracted_catalog_cleanup_attempted = true;
	result.category = copy_for_review(*source, review.path(), operation);
	if (operation.cancellation_requested())
		result.category = Category::UserCancelled;
	if (result.category != Category::Success) {
		if (!result.was_user_cancelled())
			result.diagnostics.push_back(issue(
				"local-catalog-copy-failed",
				"A local catalog could not be copied for review.", *source));
		return result;
	}
	result.validation  = validate_staged_catalog(review.path(), clock.now());
	result.diagnostics = result.validation.diagnostics;
	if (operation.cancellation_requested())
		result.category = Category::UserCancelled;
	else if (!result.validation.import_allowed())
		result.category = Category::ValidationFailure;
	else {
		result.staging_catalog_root				   = review.path();
		result.extracted_catalog_cleanup_attempted = false;
		review.retain();
	}
	return result;
}
}	 // namespace shuba::catalog
