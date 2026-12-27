#pragma once

#include <cstdint>

namespace shuba::localization {
struct PhotoImportCompletion final {
	std::uint64_t imported_count{};
	std::uint64_t failed_count{};
	bool stopped_early{};
};

struct PendingPhotoStagingCompletion final {
	std::uint64_t staged_count{};
	std::uint64_t failed_count{};
	bool stopped_early{};
};

enum class PendingSavePhotoOwner : std::uint8_t {
	Item,
	Storage,
};

enum class PendingSavePhotoImportState : std::uint8_t {
	Completed,
	Cancelled,
	Failed,
	NoReadySources,
};

enum class PendingSaveCleanupState : std::uint8_t {
	Clear,
	NeedsAttention,
	NotApplicable,
};

enum class PendingSaveMainPhotoState : std::uint8_t {
	NotSelected,
	Applied,
	NotApplied,
	NotApplicable,
};

struct PendingSavePhotoOutcome final {
	PendingSavePhotoOwner owner{PendingSavePhotoOwner::Item};
	PendingSavePhotoImportState import_state{
		PendingSavePhotoImportState::NoReadySources};
	std::uint64_t imported_count{};
	std::uint64_t failed_count{};
	bool stopped_early{};
	PendingSaveCleanupState cleanup_state{
		PendingSaveCleanupState::NotApplicable};
	PendingSaveMainPhotoState main_photo_state{
		PendingSaveMainPhotoState::NotApplicable};
};

enum class PhotoDeletionState : std::uint8_t {
	Deleted,
	NoChanges,
};

struct PhotoDeletionOutcome final {
	PhotoDeletionState state{PhotoDeletionState::NoChanges};
	bool media_cleanup_needs_attention{};
};

}	 // namespace shuba::localization
