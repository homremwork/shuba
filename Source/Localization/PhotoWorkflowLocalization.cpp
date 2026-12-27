#include "Localization/Facade.hpp"
#include "Localization/MessageCatalog.hpp"

#include <string>

namespace shuba::localization {
namespace {
using Plural = detail::PluralMessageIndex;

// Join complete sentences, each translated with its own count. The language
// rules for the number added need not match the ones for failures or bytes.
void append_sentence(std::string& summary, const std::string& sentence) {
	if (!summary.empty())
		summary += ' ';
	summary += sentence;
}
}	 // namespace

std::string Localization::photo_import_completed(
	const PhotoImportCompletion& completion) const {
	std::string result;
	if (completion.imported_count > 0)
		result = format_plural(detail::plural_message(Plural::AddedPhotos),
							   completion.imported_count);
	if (completion.failed_count > 0)
		append_sentence(
			result, format_plural(detail::plural_message(Plural::FailedPhotos),
								  completion.failed_count));
	if (completion.stopped_early)
		append_sentence(result, text(MessageId::PhotosImportCancelled));
	return result.empty() ? text(MessageId::PhotosNoneAdded) : result;
}

std::string Localization::pending_photo_staging_completed(
	const PendingPhotoStagingCompletion& completion) const {
	std::string result;
	if (completion.staged_count > 0)
		result = format_plural(detail::plural_message(Plural::DraftPhotos),
							   completion.staged_count);
	if (completion.failed_count > 0)
		append_sentence(
			result, format_plural(detail::plural_message(Plural::FailedPhotos),
								  completion.failed_count));
	if (completion.stopped_early)
		append_sentence(result, text(MessageId::PhotosPendingStagingCancelled));
	return result.empty() ? text(MessageId::PhotosNoneAdded) : result;
}

std::string Localization::jpeg_export_completed(
	std::uint64_t bytes_written) const {
	return format_plural(detail::plural_message(Plural::SavedJpeg),
						 bytes_written);
}

std::string Localization::pending_save_photo_outcome(
	const PendingSavePhotoOutcome& outcome) const {
	std::string result = text(outcome.owner == PendingSavePhotoOwner::Item
								  ? MessageId::PhotosItemSaved
								  : MessageId::PhotosStorageSaved);
	switch (outcome.import_state) {
		case PendingSavePhotoImportState::NoReadySources:
		case PendingSavePhotoImportState::Completed:
			append_sentence(result,
							photo_import_completed(
								{.imported_count = outcome.imported_count,
								 .failed_count	 = outcome.failed_count,
								 .stopped_early	 = outcome.stopped_early}));
			break;
		case PendingSavePhotoImportState::Failed:
			append_sentence(result, text(MessageId::PhotosImportFailed));
			break;
		case PendingSavePhotoImportState::Cancelled:
			append_sentence(result, text(MessageId::PhotosImportCancelled));
			break;
	}
	if (outcome.cleanup_state == PendingSaveCleanupState::NeedsAttention)
		append_sentence(result, text(MessageId::PhotosPendingCleanupPartial));
	if (outcome.main_photo_state == PendingSaveMainPhotoState::NotApplied)
		append_sentence(result, text(MessageId::PhotosChoiceSkipped));
	else if (outcome.main_photo_state == PendingSaveMainPhotoState::Applied
			 && outcome.import_state == PendingSavePhotoImportState::Completed
			 && outcome.imported_count > 0)
		append_sentence(result, text(MessageId::PhotosChoiceApplied));
	return result;
}

std::string Localization::photo_deletion_outcome(
	const PhotoDeletionOutcome& outcome) const {
	std::string result = text(outcome.state == PhotoDeletionState::Deleted
								  ? MessageId::PhotosDeleted
								  : MessageId::PhotosUnchanged);
	if (outcome.media_cleanup_needs_attention)
		append_sentence(result, text(MessageId::PhotosUnusedFile));
	return result;
}
}	 // namespace shuba::localization
