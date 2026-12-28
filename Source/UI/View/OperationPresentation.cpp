#include "UI/View/OperationPresentation.hpp"

#include "Localization/Facade.hpp"
#include "UI/AppShell/OperationRunner.hpp"
#include "UI/View/Primitives/Palette.hpp"
#include "UI/View/ScreenText.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>

namespace shuba::ui {
namespace {
using Job	  = ShellOperationJobType;
using Message = localization::MessageId;
using Phase	  = platform::ProgressMessageId;

Message heading_for(Job job) {
	switch (job) {
		case Job::PendingItemStaging:
		case Job::PendingStorageStaging:
			return Message::ProgressPhotosReady;
		case Job::DirectImport:
			return Message::ProgressPhotosAdd;
		case Job::PhotoSetMain:
			return Message::ProgressCover;
		case Job::PhotoDelete:
			return Message::ProgressRemovePhoto;
		case Job::ItemSaveWithPendingPhotos:
			return Message::ProgressItem;
		case Job::StorageSaveWithPendingPhotos:
			return Message::ProgressStorage;
		case Job::JpegExport:
			return Message::ProgressJpeg;
		case Job::BackupExport:
			return Message::ProgressBackup;
		case Job::DiagnosticArchiveExport:
			return Message::ProgressDiagnostic;
		case Job::BackupImportStaging:
			return Message::ProgressReview;
		case Job::BackupImportReplacement:
			return Message::ProgressReplace;
		case Job::DiscardBackupReview:
			return Message::ProgressDiscard;
		case Job::FindLocalCopies:
			return Message::ProgressFind;
		case Job::ReviewLocalCopy:
			return Message::ProgressLocal;
		case Job::SaveSettings:
			return Message::SettingsProgress;
	}
	return Message::ShellOperationHeading;
}

Message step_for(Phase phase) {
	switch (phase) {
		case Phase::CopyStarted:
		case Phase::Copying:
		case Phase::CopyCompleted:
		case Phase::BackupCopying:
		case Phase::JpegExportCopying:
		case Phase::ReviewLocalCopy:
			return Message::ProgressCopy;
		case Phase::SourceFingerprintStarted:
		case Phase::SourceFingerprintCompleted:
			return Message::ProgressDuplicate;
		case Phase::PhotoImportSourceStarted:
		case Phase::PendingPhotoSourceStarted:
		case Phase::SourceDecodeStarted:
		case Phase::SourceDecodeCompleted:
		case Phase::SyntheticSourceDecodeStarted:
		case Phase::SyntheticSourceDecodeCompleted:
		case Phase::InternalPhotoDecodeStarted:
		case Phase::InternalPhotoDecodeCompleted:
		case Phase::JpegXlDecodeStarted:
		case Phase::JpegXlDecodeCompleted:
		case Phase::JpegExportDecoding:
			return Message::ProgressReadPhoto;
		case Phase::JpegXlEncodeStarted:
		case Phase::JpegXlEncodeCompleted:
		case Phase::JpegWriteStarted:
		case Phase::JpegWriteCompleted:
		case Phase::JpegExportWritingTemporary:
			return Message::ProgressCompress;
		case Phase::ZipBuildStarted:
		case Phase::ZipBuildWriting:
			return Message::ProgressPacking;
		case Phase::ZipBuildValidating:
		case Phase::ZipInspecting:
		case Phase::BackupImportStaging:
		case Phase::CatalogReplacementValidating:
			return Message::ProgressVerify;
		case Phase::ZipExtracting:
			return Message::ProgressUnpack;
		case Phase::MediaWriteStarted:
		case Phase::MediaWriteCompleted:
			return Message::ProgressWritePhoto;
		case Phase::PhotoImportCommitting:
		case Phase::CatalogReplacementParkingActive:
		case Phase::CatalogReplacementMovingStaged:
			return Message::ProgressCatalog;
		case Phase::CatalogReplacementRollbackCopy:
			return Message::ProgressPrevious;
		case Phase::CatalogReplacementLoading:
			return Message::ProgressOpen;
		case Phase::FindLocalCopies:
			return Message::ProgressFolder;
		case Phase::CatalogReplacementCompleted:
		case Phase::BackupImportValidated:
		case Phase::ZipExtractCompleted:
		case Phase::JpegExportCompleted:
		case Phase::DiagnosticCompleted:
		case Phase::BackupCompleted:
		case Phase::PhotoImportCompleted:
		case Phase::PendingPhotoStagingCompleted:
			return Message::ProgressFinish;
		case Phase::PhotoImportStarted:
		case Phase::PendingPhotoStagingStarted:
		case Phase::JpegExportStarted:
		case Phase::BackupPreparing:
		case Phase::DiagnosticPreparing:
		case Phase::Count:
			return Message::ProgressPreparing;
	}
	return Message::ProgressPreparing;
}

void add_units(ShellOperationProgressModel& model,
			   const OperationProgress& progress,
			   const localization::Localization& localization) {
	const auto& event	 = progress.event;
	const auto separator = juce_text("  ·  ");
	if (progress.photo && progress.photo->total > 1
		&& progress.photo->current > 0
		&& progress.photo->current <= progress.photo->total) {
		// The source number is one-based and indicates work in progress,
		// not a successfully saved photo. Avoid showing 100% on the last one.
		const auto& photo = *progress.photo;
		model.summary += separator + juce_text(std::to_string(photo.current))
						 + " / " + juce_text(std::to_string(photo.total));
		if (photo.current > 1)
			model.fraction = static_cast<double>(photo.current - 1)
							 / static_cast<double>(photo.total);
		return;
	}
	// Only phases with comparable, continuously reported units get a bar.
	// An image codec can report input bytes on start and output bytes on exit.
	if (!event.current_units)
		return;
	const bool copy = event.message_id == Phase::Copying
					  || event.message_id == Phase::CopyStarted
					  || event.message_id == Phase::CopyCompleted;
	const bool archive = event.message_id == Phase::ZipBuildWriting
						 || event.message_id == Phase::ZipInspecting
						 || event.message_id == Phase::ZipExtracting;
	if (!copy && !archive)
		return;
	const auto current = *event.current_units;
	const auto total   = event.total_units.value_or(0);
	if (total == 0 || current > total) {
		if (copy && current > 0)
			model.summary +=
				separator + localized_file_size(current, localization);
		return;
	}
	model.fraction = static_cast<double>(current) / static_cast<double>(total);
	const auto percentage =
		current == total
			? 100
			: std::min(99,
					   static_cast<int>(std::lround(*model.fraction * 100.0)));
	model.summary += separator + juce::String(percentage) + "%";
}
}	 // namespace

ShellOperationProgressModel operation_progress_model(
	const OperationState& operation,
	const localization::Localization& localization) {
	if (!operation.active())
		return {};
	const auto text = [&](Message id) {
		return juce_text(localization.text(id));
	};
	if (operation.state == ShellOperationState::CancellationRequested)
		return {.heading = text(Message::ProgressStopping),
				.summary = text(Message::ProgressWaiting),
				.active	 = true};
	const auto& progress = operation.latest_progress;
	const auto heading	 = operation.job_type ? heading_for(*operation.job_type)
											  : Message::ShellOperationHeading;
	const bool applying	 = operation.state == ShellOperationState::Applying;
	const auto step =
		applying   ? Message::ProgressFinish
		: progress ? step_for(progress->event.message_id.value_or(Phase::Count))
				   : Message::ProgressPreparing;
	ShellOperationProgressModel model{
		.heading				= text(heading),
		.summary				= text(step),
		.cancel_label			= text(Message::Cancel),
		.cancel_description		= text(Message::ShellOperationCancel),
		.active					= true,
		.cancellation_available = operation.can_cancel()};
	if (progress && !applying)
		add_units(model, *progress, localization);
	return model;
}
}	 // namespace shuba::ui
