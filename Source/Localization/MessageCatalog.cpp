#include "Localization/MessageCatalog.hpp"

#include "Localization/GuideMessages.hpp"
#include "UI/Session/CatalogSessionState.hpp"
#include "UI/Session/PhotoSessionTypes.hpp"

#include <array>
#include <iterator>

namespace shuba::localization::detail {
namespace {
struct RecoveryActionMessage final {
	ui::RecoveryAction action;
	MessageId message;
};

constexpr std::array recovery_action_messages{
	RecoveryActionMessage{ui::RecoveryAction::ExportNormalBackup,
						  MessageId::RecoveryActionExportNormalBackup},
	RecoveryActionMessage{ui::RecoveryAction::ExportDiagnosticArchive,
						  MessageId::RecoveryActionExportDiagnosticArchive},
	RecoveryActionMessage{ui::RecoveryAction::ImportBackup,
						  MessageId::RecoveryActionImportBackup},
	RecoveryActionMessage{ui::RecoveryAction::ShowTechnicalReport,
						  MessageId::RecoveryActionShowTechnicalReport},
	RecoveryActionMessage{
		ui::RecoveryAction::ContinueUsingAcceptedRecords,
		MessageId::RecoveryActionContinueUsingAcceptedRecords},
	RecoveryActionMessage{ui::RecoveryAction::RetryNormalLaunch,
						  MessageId::RecoveryActionRetryNormalLaunch},
	RecoveryActionMessage{ui::RecoveryAction::Exit,
						  MessageId::RecoveryActionExit},
};

constexpr StaticMessage app_messages[]{
	StaticMessage{MessageId::Save, "common.action.save", "Save"},
	StaticMessage{MessageId::Cancel, "common.action.cancel", "Cancel"},
	StaticMessage{MessageId::Close, "common.action.close", "Close"},
	StaticMessage{MessageId::Filters, "common.action.filters", "Filters"},
	StaticMessage{MessageId::ClearFilters, "catalog.clear_filters",
				  "Clear filters"},
	StaticMessage{MessageId::SearchCatalog, "chrome.search.catalog",
				  "Search catalog"},
	StaticMessage{MessageId::SearchStorages, "chrome.search.storages",
				  "Search storages"},
	StaticMessage{MessageId::Clear, "common.action.clear", "Clear"},
	StaticMessage{MessageId::ApplyFilters, "catalog.filters.apply", "Apply"},
	StaticMessage{MessageId::StorageClear, "storage.action.clear", "Clear"},
	StaticMessage{MessageId::Back, "common.action.back", "Back"},
	StaticMessage{MessageId::NavigationCatalog, "shell.navigation.catalog",
				  "Catalog"},
	StaticMessage{MessageId::NavigationStorages, "shell.navigation.storages",
				  "Storages"},
	StaticMessage{MessageId::NavigationAdd, "shell.navigation.add", "Add"},
	StaticMessage{MessageId::NavigationMore, "shell.navigation.more", "More"},
	StaticMessage{MessageId::TitleItemDetail, "shell.title.item_detail",
				  "Item detail"},
	StaticMessage{MessageId::TitleStorageDetail, "shell.title.storage_detail",
				  "Storage detail"},
	StaticMessage{MessageId::TitleAddItem, "shell.title.add_item", "Add item"},
	StaticMessage{MessageId::TitleEditItem, "shell.title.edit_item",
				  "Edit item"},
	StaticMessage{MessageId::TitleAddStorage, "shell.title.add_storage",
				  "Add storage"},
	StaticMessage{MessageId::TitleEditStorage, "shell.title.edit_storage",
				  "Edit storage"},
	StaticMessage{MessageId::TitlePhotoViewer, "shell.title.photo_viewer",
				  "Photo viewer"},
	StaticMessage{MessageId::TitleFatalRecovery, "shell.title.fatal_recovery",
				  "Catalog recovery"},
	StaticMessage{MessageId::TitleBackupRecovery, "shell.title.backup_recovery",
				  "Backup and restore"},
	StaticMessage{MessageId::RecoverySummaryFatal, "recovery.summary.fatal",
				  "Startup recovery is required. Export diagnostics or import "
				  "a backup before retrying normal browsing."},
	StaticMessage{
		MessageId::RecoverySummaryDegraded, "recovery.summary.degraded",
		"Some records or media could not be loaded. Accepted records remain "
		"available, and backup/export can preserve the raw damaged state."},
	StaticMessage{MessageId::RecoverySummaryNormal, "recovery.summary.normal",
				  "Catalog loaded normally. Backup export and staged import "
				  "are available from maintenance actions."},
	StaticMessage{MessageId::RecoveryActions, "recovery.actions",
				  "Safe recovery actions: {actions}"},
	StaticMessage{MessageId::RecoveryActionExportNormalBackup,
				  "recovery.action.export_normal", "Export normal backup"},
	StaticMessage{MessageId::RecoveryActionExportDiagnosticArchive,
				  "recovery.action.export_diagnostic",
				  "Export diagnostic archive"},
	StaticMessage{MessageId::RecoveryActionImportBackup,
				  "recovery.action.import_backup", "Import backup ZIP"},
	StaticMessage{MessageId::RecoveryActionShowTechnicalReport,
				  "recovery.action.show_technical", "Show technical report"},
	StaticMessage{MessageId::RecoveryActionContinueUsingAcceptedRecords,
				  "recovery.action.continue_accepted",
				  "Continue using accepted records"},
	StaticMessage{MessageId::RecoveryActionRetryNormalLaunch,
				  "recovery.action.retry_normal", "Retry normal launch"},
	StaticMessage{MessageId::RecoveryActionExit, "recovery.action.exit",
				  "Exit"},
	StaticMessage{
		MessageId::RecoveryCounts, "recovery.counts",
		"Accepted: items={accepted_items} · storages={accepted_storages} · "
		"photos={accepted_photos} · skipped lines: items={skipped_items} "
		"storages={skipped_storages} photos={skipped_photos} · broken "
		"refs={broken_references} · orphan media={orphan_media}"},
	StaticMessage{
		MessageId::ImportValidationSummary, "backup.import.validation",
		"Staged import: {load_status} · items={accepted_items} · "
		"storages={accepted_storages} · photos={accepted_photos} · broken "
		"refs={broken_references} · orphan media={orphan_media}"},
	StaticMessage{MessageId::AddDescription, "shell.add.description",
				  "What are you adding?"},
	StaticMessage{MessageId::MoreDescription, "shell.more.description",
				  "Your catalog"},
	StaticMessage{MessageId::MoreOpenRecovery, "shell.more.open_recovery",
				  "Backup and recovery"},
	StaticMessage{MessageId::MoreDegradedGuidance,
				  "shell.more.degraded_guidance",
				  "Some records need attention. Check what’s missing and save "
				  "a copy of the files you have."},
	StaticMessage{MessageId::MoreScopeNote, "shell.more.scope_note",
				  "Your catalog stays on this device. Save a backup somewhere "
				  "safe before switching phones or uninstalling Shuba."},
	StaticMessage{MessageId::BackupExportButton, "backup.action.export_normal",
				  "Save a backup"},
	StaticMessage{MessageId::DiagnosticExportButton,
				  "backup.action.export_diagnostic", "Save diagnostics"},
	StaticMessage{MessageId::ImportBackupButton, "backup.action.import",
				  "Restore from ZIP"},
	StaticMessage{MessageId::RetryNormalLaunchButton,
				  "recovery.action.retry_launch", "Try opening the catalog"},
	StaticMessage{MessageId::AcknowledgeDegradedImport,
				  "backup.action.ack_degraded", "I understand the risks"},
	StaticMessage{MessageId::ConfirmValidatedBackupReplacement,
				  "backup.action.confirm_replacement", "Replace catalog"},
	StaticMessage{MessageId::CancelStagedImport, "backup.action.cancel_staged",
				  "Keep current catalog"},
	StaticMessage{MessageId::RecoveryZipWarning, "backup.warning.unencrypted",
				  "ZIP files are not encrypted. Keep them private."},
	StaticMessage{MessageId::RecoveryDegradedBackupGuidance,
				  "backup.warning.degraded",
				  "Some records or photos need attention. Backups preserve "
				  "damaged records as they are."},
	StaticMessage{MessageId::RecoveryFatalGuidance, "recovery.warning.fatal",
				  "Fatal recovery never overwrites data automatically. Import "
				  "backup still uses staging, validation, and explicit "
				  "replacement confirmation."},
	StaticMessage{MessageId::RecoveryRetryGuidance, "recovery.warning.retry",
				  "Try once to load the existing files."},
	StaticMessage{MessageId::RecoveryDegradedImportAcknowledged,
				  "backup.warning.degraded_acknowledged",
				  "You accepted the warning. Check the counts once more before "
				  "replacing your catalog."},
	StaticMessage{MessageId::RecoveryDegradedImportConfirmation,
				  "backup.warning.degraded_confirmation",
				  "This backup has problems. Some records or photos may be "
				  "unavailable after restoring."},
	StaticMessage{MessageId::RecoveryImportNoStagedBackup,
				  "backup.feedback.no_staged",
				  "No validated staged backup is ready to import."},
	StaticMessage{MessageId::BackupExportDestinationCancelled,
				  "backup.feedback.export_destination_cancelled",
				  "Backup export destination cancelled."},
	StaticMessage{MessageId::BackupExportDestinationFailed,
				  "backup.feedback.export_destination_failed",
				  "Backup export destination failed."},
	StaticMessage{MessageId::BackupExportPickerUnavailable,
				  "backup.feedback.export_picker_unavailable",
				  "Backup export destination picker could not be opened."},
	StaticMessage{MessageId::DiagnosticExportDestinationCancelled,
				  "backup.feedback.diagnostic_destination_cancelled",
				  "Diagnostic archive destination cancelled."},
	StaticMessage{MessageId::DiagnosticExportDestinationFailed,
				  "backup.feedback.diagnostic_destination_failed",
				  "Diagnostic archive destination failed."},
	StaticMessage{MessageId::DiagnosticExportPickerUnavailable,
				  "backup.feedback.diagnostic_picker_unavailable",
				  "Diagnostic archive destination picker could not be opened."},
	StaticMessage{MessageId::BackupImportSourceCancelled,
				  "backup.feedback.import_source_cancelled",
				  "Backup import source selection cancelled."},
	StaticMessage{MessageId::BackupImportSourceFailed,
				  "backup.feedback.import_source_failed",
				  "Backup import source selection failed."},
	StaticMessage{MessageId::BackupImportPickerUnavailable,
				  "backup.feedback.import_picker_unavailable",
				  "Backup import picker could not be opened."},
	StaticMessage{
		MessageId::RetryNormalStartupUnavailable,
		"recovery.feedback.retry_unavailable",
		"Retry normal launch is available only from startup safe mode."},
	StaticMessage{MessageId::RetryNormalStartupReachedRecovery,
				  "recovery.feedback.retry_recovery",
				  "Normal startup retry reached recovery state."},
	StaticMessage{MessageId::RetryNormalStartupCompleted,
				  "recovery.feedback.retry_completed",
				  "Normal startup retry completed."},
	StaticMessage{MessageId::DiagnosticArchiveExportCompleted,
				  "backup.feedback.diagnostic_completed",
				  "Diagnostics saved. Keep the ZIP private."},
	StaticMessage{MessageId::BackupZipExportCompleted,
				  "backup.feedback.export_completed", "Backup saved."},
	StaticMessage{MessageId::DegradedBackupPreserved,
				  "backup.feedback.degraded_preserved",
				  "Existing issues are also in the backup."},
	StaticMessage{MessageId::DiagnosticExportCancelled,
				  "backup.feedback.diagnostic_cancelled",
				  "Diagnostic export cancelled."},
	StaticMessage{MessageId::BackupExportCancelled,
				  "backup.feedback.export_cancelled",
				  "Backup export cancelled."},
	StaticMessage{MessageId::DiagnosticExportFailed,
				  "backup.feedback.diagnostic_failed",
				  "Diagnostic export failed."},
	StaticMessage{MessageId::BackupExportFailed,
				  "backup.feedback.export_failed", "Backup export failed."},
	StaticMessage{MessageId::BackupImportValidatedDegraded,
				  "backup.feedback.validated_degraded",
				  "Backup ZIP validated as degraded. Review summary and "
				  "confirm degraded import before replacement."},
	StaticMessage{MessageId::BackupImportValidated, "backup.feedback.validated",
				  "Backup ZIP validated. Confirm replacement to import."},
	StaticMessage{MessageId::BackupImportStagingCancelled,
				  "backup.feedback.staging_cancelled",
				  "Backup check cancelled. Your catalog hasn’t changed."},
	StaticMessage{
		MessageId::BackupImportRejected, "backup.feedback.rejected",
		"This file could not be restored. Nothing changed in your catalog."},
	StaticMessage{MessageId::BackupImportCompleted, "backup.feedback.completed",
				  "Backup restored. Your catalog is ready."},
	StaticMessage{MessageId::BackupImportReplacementCancelled,
				  "backup.feedback.replacement_cancelled",
				  "Restore cancelled. Your catalog hasn’t changed."},
	StaticMessage{MessageId::FatalReplacementRecoveryRequired,
				  "backup.feedback.fatal_recovery",
				  "Restore failed and the previous catalog couldn’t be "
				  "reopened. Save diagnostics before trying another backup."},
	StaticMessage{MessageId::BackupReplacementFailed,
				  "backup.feedback.replacement_failed",
				  "Restore failed. Your previous catalog is still in place."},
	StaticMessage{MessageId::DegradedImportWarningAcknowledged,
				  "backup.feedback.warning_acknowledged",
				  "Degraded import warning acknowledged. Press confirm again "
				  "to replace the current catalog."},
	StaticMessage{MessageId::ValidatedStagedImportCleared,
				  "backup.feedback.staged_cleared",
				  "Review closed. Your catalog hasn’t changed."},
	StaticMessage{MessageId::SaveItem, "common.action.save_item", "Save item"},
	StaticMessage{MessageId::SaveStorage, "common.action.save_storage",
				  "Save storage"},
	StaticMessage{MessageId::TagKeyPlaceholder, "forms.tag.key_placeholder",
				  "Key"},
	StaticMessage{MessageId::TagValuePlaceholder, "forms.tag.value_placeholder",
				  "Value"},
	StaticMessage{MessageId::TagRemove, "forms.tag.remove", "Remove"},
	StaticMessage{MessageId::PhotoAdd, "photo.action.add", "Add photos"},
	StaticMessage{MessageId::PhotoClearStaged, "photo.action.clear_staged",
				  "Clear"},
	StaticMessage{MessageId::Previous, "common.navigation.previous",
				  "Previous"},
	StaticMessage{MessageId::Next, "common.navigation.next", "Next"},
	StaticMessage{MessageId::SetMain, "photo.action.set_main", "Set as main"},
	StaticMessage{MessageId::PhotoMain, "photo.state.main", "Main"},
	StaticMessage{MessageId::ConfirmDelete, "photo.action.confirm_delete",
				  "Confirm delete"},
	StaticMessage{MessageId::Delete, "photo.action.delete", "Delete"},
	StaticMessage{MessageId::RemoveStaged, "photo.action.remove_staged",
				  "Remove staged"},
	StaticMessage{MessageId::MainAfterSave, "photo.state.main_after_save",
				  "Main after save"},
	StaticMessage{MessageId::NoStagedPhotosTitle, "photo.deck.no_staged_title",
				  "No staged photos"},
	StaticMessage{MessageId::NoStagedPhotosCaption,
				  "photo.deck.no_staged_caption",
				  "Use Add photos to stage images before saving."},
	StaticMessage{MessageId::NoStagedPhotosPlaceholder,
				  "photo.deck.no_staged_placeholder", "No staged photos yet."},
	StaticMessage{MessageId::NoCurrentPhotosTitle,
				  "photo.deck.no_current_title", "No current photos"},
	StaticMessage{MessageId::NoCurrentPhotosCaption,
				  "photo.deck.no_current_caption",
				  "Stored owner photos will appear here."},
	StaticMessage{MessageId::NoCurrentPhotosPlaceholder,
				  "photo.deck.no_current_placeholder",
				  "No current owner photos yet."},
	StaticMessage{MessageId::PreviewStateEmpty, "preview.state.empty",
				  "No photos"},
	StaticMessage{MessageId::PreviewStateLoading, "preview.state.loading",
				  "Loading"},
	StaticMessage{MessageId::PreviewStateLoaded, "preview.state.loaded",
				  "Preview"},
	StaticMessage{MessageId::PreviewStateBroken, "preview.state.broken",
				  "Broken"},
	StaticMessage{MessageId::PreviewStateStaged, "preview.state.staged",
				  "Staged"},
	StaticMessage{MessageId::PreviewPlaceholderEmpty,
				  "preview.placeholder.empty", "No photos yet."},
	StaticMessage{MessageId::PreviewPlaceholderLoading,
				  "preview.placeholder.loading",
				  "Preview will load when requested."},
	StaticMessage{MessageId::PreviewPlaceholderLoaded,
				  "preview.placeholder.loaded",
				  "Decoded image cannot be displayed."},
	StaticMessage{MessageId::PreviewPlaceholderBroken,
				  "preview.placeholder.broken",
				  "Photo preview is unavailable."},
	StaticMessage{MessageId::PreviewPlaceholderStaged,
				  "preview.placeholder.staged",
				  "Staged photo preview is unavailable."},
	StaticMessage{MessageId::PreviewCarouselNoSlides,
				  "preview.carousel.no_slides", "No photos / Photo preview"},
	StaticMessage{MessageId::PreviewViewerTitle, "preview.viewer.title",
				  "Photo viewer"},
	StaticMessage{MessageId::PreviewViewerGestureHint,
				  "preview.viewer.gesture_hint",
				  "Double-tap to zoom; drag when zoomed; swipe when fitted."},
	StaticMessage{MessageId::PreviewViewerLoading, "preview.viewer.loading",
				  "Loading full photo in background."},
	StaticMessage{MessageId::PreviewViewerDecodeUnavailable,
				  "preview.viewer.decode_unavailable",
				  "Decoded image cannot be displayed."},
	StaticMessage{MessageId::PreviewViewerCachedUnavailable,
				  "preview.viewer.cached_unavailable",
				  "Cached preview cannot be displayed."},
	StaticMessage{MessageId::PreviewViewerCancelled, "preview.viewer.cancelled",
				  "Photo display was cancelled."},
	StaticMessage{MessageId::PreviewViewerPlaceholder,
				  "preview.viewer.placeholder",
				  "Photo preview placeholder. Full decode is only attempted "
				  "for this viewer, not for result lists."},
	StaticMessage{MessageId::PreviewViewerRotateLeft,
				  "preview.viewer.rotate_left", "Rotate left"},
	StaticMessage{MessageId::PreviewViewerRotateRight,
				  "preview.viewer.rotate_right", "Rotate right"},
	StaticMessage{MessageId::PreviewViewerControls, "preview.viewer.controls",
				  "Viewer controls"},
	StaticMessage{MessageId::PhotoAlreadyMain, "photo.state.already_main",
				  "Already main photo"},
	StaticMessage{MessageId::PhotoDeletePrompt, "photo.delete.prompt",
				  "Delete selected photo? Metadata is removed first."},
	StaticMessage{MessageId::PhotoDeleteCurrent, "photo.action.delete_current",
				  "Delete current photo"},
	StaticMessage{MessageId::PhotoAddMore, "photo.action.add_more",
				  "Add more photos"},
	StaticMessage{MessageId::PhotoExportJpeg, "photo.action.export_jpeg",
				  "Export selected photo as JPEG"},
	StaticMessage{MessageId::CatalogBannerDegraded,
				  "catalog.banner.degraded_load",
				  "Degraded load: some records or media need attention. "
				  "Accepted records remain browsable."},
	StaticMessage{MessageId::CatalogBannerDemo, "catalog.banner.demo_active",
				  "Demo catalog is active. Existing canonical catalogs are "
				  "never overwritten by debug seeding."},
	StaticMessage{MessageId::CatalogEmptyGuidance, "catalog.empty_guidance",
				  "Empty catalog. Add item and Add storage are available from "
				  "Add; backup/import/recovery are available from More."},
	StaticMessage{MessageId::CatalogNoResults, "catalog.no_results",
				  "No results. Try clearing the query or filters, or include "
				  "archived records."},
	StaticMessage{MessageId::CatalogHeadingStorages, "catalog.heading.storages",
				  "Storages"},
	StaticMessage{MessageId::CatalogHeadingItems, "catalog.heading.items",
				  "Items"},
	StaticMessage{MessageId::CatalogCategoriesEmpty, "catalog.categories.empty",
				  "Categories: no values yet."},
	StaticMessage{MessageId::CatalogCategories, "catalog.filters.categories",
				  "Categories"},
	StaticMessage{MessageId::CatalogStatus, "catalog.filters.status", "Status"},
	StaticMessage{MessageId::CatalogStorageAny, "catalog.filters.storage_any",
				  "Any"},
	StaticMessage{MessageId::CatalogStorageUnassigned,
				  "catalog.filters.storage_unassigned", "Unassigned"},
	StaticMessage{MessageId::CatalogStorage, "catalog.filters.storage",
				  "Storage"},
	StaticMessage{MessageId::CatalogStorageScope,
				  "catalog.filters.storage_scope", "Storage scope"},
	StaticMessage{MessageId::CatalogNestedContents,
				  "catalog.filters.nested_contents", "Nested contents"},
	StaticMessage{MessageId::CatalogPhotoPresence,
				  "catalog.filters.photo_presence", "Photo presence"},
	StaticMessage{MessageId::CatalogShortcuts, "catalog.filters.shortcuts",
				  "Shortcuts"},
	StaticMessage{MessageId::CatalogShortcutListed,
				  "catalog.filters.shortcut_listed", "Listed"},
	StaticMessage{MessageId::CatalogShortcutSold,
				  "catalog.filters.shortcut_sold", "Sold"},
	StaticMessage{MessageId::CatalogShortcutArchived,
				  "catalog.filters.shortcut_archived", "Archived"},
	StaticMessage{MessageId::CatalogPreviewUntitledItem,
				  "catalog.preview.untitled_item", "Untitled item"},
	StaticMessage{MessageId::CatalogPreviewDefaultStorage,
				  "catalog.preview.default_storage", "Storage"},
	StaticMessage{MessageId::CatalogPreviewArchivedStorage,
				  "catalog.preview.archived_storage", "archived storage"},
	StaticMessage{MessageId::CatalogPreviewBrokenStorage,
				  "catalog.preview.broken_storage", "broken storage"},
	StaticMessage{MessageId::CatalogPreviewBrokenParent,
				  "catalog.preview.broken_parent", "broken parent"},
	StaticMessage{MessageId::CatalogItemNoSelection,
				  "catalog.item.no_selection", "No item selected."},
	StaticMessage{MessageId::CatalogItemMissing, "catalog.item.missing",
				  "Selected item is missing from the accepted catalog."},
	StaticMessage{MessageId::CatalogItemNoPhotosTitle,
				  "catalog.item.no_photos_title", "No item photos"},
	StaticMessage{MessageId::CatalogItemNoPhotosCaption,
				  "catalog.item.no_photos_caption",
				  "Add photos to make this item image-centric."},
	StaticMessage{MessageId::EntityActionEditItem, "entity.action.edit_item",
				  "Edit item"},
	StaticMessage{MessageId::PhotoActionOpenViewer, "photo.action.open_viewer",
				  "Open photo viewer"},
	StaticMessage{MessageId::CatalogItemPhotoWarning,
				  "catalog.item.photo_warning",
				  "Recovery/photo warning: photo state needs attention or "
				  "photo import is still pending."},
	StaticMessage{MessageId::CatalogStorageNoSelection,
				  "catalog.storage.no_selection", "No storage selected."},
	StaticMessage{MessageId::CatalogStorageMissing, "catalog.storage.missing",
				  "Selected storage is missing from the accepted catalog."},
	StaticMessage{MessageId::CatalogStorageNoPhotosTitle,
				  "catalog.storage.no_photos_title", "No storage photos"},
	StaticMessage{MessageId::CatalogStorageNoPhotosCaption,
				  "catalog.storage.no_photos_caption",
				  "Add photos to make this storage image-centric."},
	StaticMessage{MessageId::CatalogStorageIncludeNested,
				  "catalog.storage.include_nested", "Include nested contents"},
	StaticMessage{MessageId::CatalogStorageNestedDefault,
				  "catalog.storage.nested_default",
				  "Showing nested contents by default."},
	StaticMessage{MessageId::CatalogStorageDirectOnly,
				  "catalog.storage.direct_only", "Direct contents only mode."},
	StaticMessage{MessageId::CatalogStorageChildStorages,
				  "catalog.storage.child_storages", "Child storages"},
	StaticMessage{MessageId::CatalogStorageNoChildren,
				  "catalog.storage.no_children", "No child storages."},
	StaticMessage{MessageId::CatalogStorageItemsInside,
				  "catalog.storage.items_inside", "Items inside"},
	StaticMessage{MessageId::CatalogStorageNoItems, "catalog.storage.no_items",
				  "No items in this mode."},
	StaticMessage{MessageId::CatalogStorageActions, "catalog.storage.actions",
				  "Actions"},
	StaticMessage{MessageId::CatalogStorageAddItem, "catalog.storage.add_item",
				  "Add item here"},
	StaticMessage{MessageId::CatalogStorageAddNestedStorage,
				  "catalog.storage.add_nested_storage", "Add nested storage"},
	StaticMessage{MessageId::PhotoActionOpenStorageViewer,
				  "photo.action.open_storage_viewer",
				  "Open storage photo viewer"},
	StaticMessage{MessageId::PhotoActionExportStorageJpeg,
				  "photo.action.export_storage_jpeg",
				  "Export selected storage photo as JPEG"},
	StaticMessage{MessageId::EntityActionEditStorage,
				  "entity.action.edit_storage", "Edit storage"},
	StaticMessage{MessageId::StorageLabelUnassigned, "storage.label.unassigned",
				  "Unassigned storage"},
	StaticMessage{MessageId::FormsItemStatus, "forms.item_status", "Status"},
	StaticMessage{MessageId::FormsItemStatusDraft, "forms.item_status.draft",
				  "Draft"},
	StaticMessage{MessageId::FormsItemStatusPlannedShort,
				  "forms.item_status.planned_short", "Plan"},
	StaticMessage{MessageId::FormsItemStatusListedShort,
				  "forms.item_status.listed_short", "List"},
	StaticMessage{MessageId::FormsItemStatusSold, "forms.item_status.sold",
				  "Sold"},
	StaticMessage{MessageId::FormsItemStatusArchivedShort,
				  "forms.item_status.archived_short", "Arch"},
	StaticMessage{MessageId::FormsTagsEmpty, "forms.tags.empty",
				  "No tags yet. Add a row for brand, size, condition, or any "
				  "custom fact."},
	StaticMessage{MessageId::FormsTagsTitle, "forms.tags.title", "Tags"},
	StaticMessage{MessageId::FormsTagsAddRow, "forms.tags.add_row", "Add row"},
	StaticMessage{MessageId::FormsTagsClearAll, "forms.tags.clear_all",
				  "Clear all"},
	StaticMessage{MessageId::FormsItemDisplayName, "forms.item.display_name",
				  "Item name *"},
	StaticMessage{MessageId::FormsItemCategory, "forms.item.category",
				  "Category *"},
	StaticMessage{MessageId::FormsChoiceHide, "forms.choice.hide",
				  "Hide choices"},
	StaticMessage{MessageId::FormsChoiceChange, "forms.choice.change",
				  "Change"},
	StaticMessage{MessageId::FormsChoiceChoose, "forms.choice.choose",
				  "Choose"},
	StaticMessage{MessageId::FormsStorageUnassigned, "forms.storage.unassigned",
				  "No storage"},
	StaticMessage{MessageId::FormsStorageChoices, "forms.storage.choices",
				  "Storage choices"},
	StaticMessage{MessageId::FormsTagsKeyHints, "forms.tags.key_hints",
				  "Key hints"},
	StaticMessage{MessageId::FormsTagsReusableKeysEmpty,
				  "forms.tags.reusable_keys_empty",
				  "No reusable tag keys in this catalog yet."},
	StaticMessage{MessageId::FormsTagsItemKeys, "forms.tags.item_keys",
				  "Item tag keys"},
	StaticMessage{MessageId::FormsTagsStorageKeys, "forms.tags.storage_keys",
				  "Storage tag keys"},
	StaticMessage{MessageId::FormsTagsEmptyHint, "forms.tags.empty_hint",
				  "No tags yet. Use Key hints or Add row."},
	StaticMessage{MessageId::FormsNotes, "forms.notes", "Notes"},
	StaticMessage{MessageId::FormsListingCollapse, "forms.listing.collapse",
				  "Collapse listing details"},
	StaticMessage{MessageId::FormsListingExpand, "forms.listing.expand",
				  "Add listing details"},
	StaticMessage{MessageId::FormsListingMarketplace,
				  "forms.listing.marketplace", "Marketplace"},
	StaticMessage{MessageId::FormsListingUrl, "forms.listing.url",
				  "Listing URL"},
	StaticMessage{MessageId::FormsListingNote, "forms.listing.note",
				  "Listing note"},
	StaticMessage{MessageId::FormsFinanceCollapse, "forms.finance.collapse",
				  "Collapse finance details"},
	StaticMessage{MessageId::FormsFinanceExpand, "forms.finance.expand",
				  "Add finance details"},
	StaticMessage{MessageId::FormsFinanceAcquisitionSource,
				  "forms.finance.acquisition_source", "Acquisition source"},
	StaticMessage{MessageId::FormsListedOn, "forms.listing.date",
				  "Listing date"},
	StaticMessage{MessageId::FormsListingPrice, "forms.listing.price",
				  "Asking price"},
	StaticMessage{MessageId::FormsAcquiredOn, "forms.finance.date",
				  "Acquisition date"},
	StaticMessage{MessageId::FormsAcquisitionCost, "forms.finance.cost",
				  "Acquisition cost"},
	StaticMessage{MessageId::FormsOriginalPrice, "forms.finance.original_price",
				  "Original price"},
	StaticMessage{MessageId::FormsSalePrice, "forms.finance.sale_price",
				  "Sale price"},
	StaticMessage{MessageId::FormsExpenses, "forms.finance.expenses",
				  "Total expenses"},
	StaticMessage{MessageId::FormsProfit, "forms.finance.profit", "Profit"},
	StaticMessage{MessageId::FormsProfitHint, "forms.finance.profit_hint",
				  "To see profit, enter the sale price, cost and expenses in "
				  "the same currency. Use 0 for no expenses."},
	StaticMessage{MessageId::FormsProfitCurrency,
				  "forms.finance.profit_currency",
				  "Profit is unavailable because the currencies differ."},
	StaticMessage{MessageId::FormsProfitOverflow,
				  "forms.finance.profit_overflow",
				  "The amounts are too large to calculate profit."},
	StaticMessage{MessageId::FormsAmount, "forms.money.amount", "Amount"},
	StaticMessage{MessageId::FormsCurrency, "forms.money.currency", "Currency"},
	StaticMessage{MessageId::FormsDateHint, "forms.date.hint", "YYYY-MM-DD"},
	StaticMessage{MessageId::FormsInvalidDate, "forms.date.invalid",
				  "Enter a valid date in YYYY-MM-DD format."},
	StaticMessage{MessageId::FormsMissingAmount, "forms.money.missing_amount",
				  "Enter an amount or clear the currency."},
	StaticMessage{MessageId::FormsMissingCurrency,
				  "forms.money.missing_currency",
				  "Enter a currency or clear the amount."},
	StaticMessage{MessageId::FormsInvalidAmount, "forms.money.invalid",
				  "Use digits and a single decimal point or comma."},
	StaticMessage{MessageId::FormsAmountPrecision, "forms.money.precision",
				  "Use up to 9 digits after the decimal separator."},
	StaticMessage{MessageId::FormsAmountOverflow, "forms.money.overflow",
				  "That amount is too large to save."},
	StaticMessage{MessageId::FormsEditOnlyActions, "forms.edit_only_actions",
				  "Edit-only actions"},
	StaticMessage{MessageId::FormsArchiveItem, "forms.archive_item",
				  "Archive item"},
	StaticMessage{MessageId::FormsHardDeleteDisabled,
				  "forms.hard_delete.disabled",
				  "Hard delete disabled until deletion sequence tests pass"},
	StaticMessage{MessageId::FormsStorageDisplayName,
				  "forms.storage.display_name", "Storage name *"},
	StaticMessage{MessageId::FormsStorageType, "forms.storage.type",
				  "Storage type *"},
	StaticMessage{MessageId::FormsStorageNoParent, "forms.storage.no_parent",
				  "Top level"},
	StaticMessage{MessageId::FormsStorageParentChoices,
				  "forms.storage.parent_choices", "Parent choices"},
	StaticMessage{MessageId::FormsStorageLocation, "forms.storage.location",
				  "Location"},
	StaticMessage{MessageId::FormsStorageArchived, "forms.storage.archived",
				  "Storage archived"},
	StaticMessage{MessageId::FormsStorageArchive, "forms.storage.archive",
				  "Archive storage"},
	StaticMessage{MessageId::FormsStorageArchiveContentsAck,
				  "forms.storage.archive_contents_ack",
				  "Confirm archive-with-contents warning if shown"},
	StaticMessage{MessageId::FormsPhotoOwnerNone, "forms.photo.owner_none",
				  "No photo owner selected."},
	StaticMessage{MessageId::FormsPhotoOwnerEmpty, "forms.photo.owner_empty",
				  "No photo records for this owner yet. Add photos to import "
				  "into app-private JPEG XL storage."},
	StaticMessage{MessageId::FormsPhotoNoneSelected,
				  "forms.photo.none_selected", "No selected photo."},
	StaticMessage{
		MessageId::FormsPhotoMissing, "forms.photo.missing",
		"Selected photo record is missing from the accepted catalog."},
	StaticMessage{MessageId::ScreenFieldValue, "screen.field_value",
				  "{label}: {value}"},
	StaticMessage{MessageId::ScreenTagsSummary, "screen.tags.summary",
				  "Tags: {tag_list}"},
	StaticMessage{MessageId::ScreenListingEmpty, "screen.listing.empty",
				  "Listing: no values yet"},
	StaticMessage{MessageId::ScreenFinanceEmpty, "screen.finance.empty",
				  "Finance: no values yet"},
	StaticMessage{MessageId::WorkflowPreviewUnavailable,
				  "workflow.preview.scheduler_unavailable",
				  "Photo preview is unavailable."},
	StaticMessage{MessageId::DemoBadge, "chrome.demo", "Demo"},
	StaticMessage{MessageId::CatalogReviewIssues, "catalog.review_issues",
				  "Some records need attention"},
	StaticMessage{MessageId::CatalogViewAll, "catalog.view_all", "View all"},
	StaticMessage{MessageId::CatalogShowMore, "catalog.show_more", "Show more"},
	StaticMessage{MessageId::CatalogSortTitle, "catalog.sort.title", "Sort by"},
	StaticMessage{MessageId::CatalogSortSuggested, "catalog.sort.suggested",
				  "Best match"},
	StaticMessage{MessageId::CatalogSortRecent, "catalog.sort.recent",
				  "Recently updated"},
	StaticMessage{MessageId::CatalogSortName, "catalog.sort.name", "Name"},
	StaticMessage{MessageId::CatalogSortOldest, "catalog.sort.oldest",
				  "Oldest update"},
	StaticMessage{MessageId::CatalogRootOnly, "catalog.storage.root_only",
				  "Top level"},
	StaticMessage{MessageId::CatalogIncludeArchived,
				  "catalog.filters.include_archived", "Include archived"},
	StaticMessage{MessageId::CatalogResetSearch, "catalog.reset_search",
				  "Reset search and filters"},
	StaticMessage{MessageId::CatalogNewTitle, "catalog.new_title",
				  "Your catalog is empty"},
	StaticMessage{MessageId::CatalogNewHint, "catalog.new_hint",
				  "Start with an item or a place to store it."},
	StaticMessage{MessageId::CatalogNoMatches, "catalog.no_matches",
				  "No matches"},
	StaticMessage{MessageId::CatalogNoMatchesHint, "catalog.no_matches_hint",
				  "Try another name, tag or location."},
	StaticMessage{MessageId::StoragesNewTitle, "storage.new_title",
				  "Where do you keep things?"},
	StaticMessage{
		MessageId::StoragesNewHint, "storage.new_hint",
		"Add a room, a shelf or a box. You can put one inside another."},
	StaticMessage{MessageId::CatalogUnassigned, "catalog.item.unassigned",
				  "No storage"},
	StaticMessage{MessageId::CatalogMissingStorage,
				  "catalog.item.missing_storage", "Missing storage"},
	StaticMessage{MessageId::CatalogMissingParent,
				  "catalog.storage.missing_parent", "Missing parent"},
	StaticMessage{MessageId::CatalogInArchive, "catalog.storage.in_archive",
				  "Archived storage"},
	StaticMessage{MessageId::CatalogAllArchived, "catalog.all_archived",
				  "Everything is archived"},
	StaticMessage{
		MessageId::CatalogAllArchivedHint, "catalog.all_archived_hint",
		"Include archived records to browse your items and storages."},
	StaticMessage{MessageId::FormsItemNameExample, "forms.item.example",
				  "e.g. Linen jacket"},
	StaticMessage{MessageId::FormsCategoryExample, "forms.category.example",
				  "e.g. Clothing"},
	StaticMessage{MessageId::FormsStorageNameExample, "forms.storage.example",
				  "e.g. Hallway closet"},
	StaticMessage{MessageId::FormsTypeExample, "forms.type.example",
				  "e.g. Closet, shelf or box"},
	StaticMessage{MessageId::FormsLocationExample, "forms.location.example",
				  "e.g. Top shelf on the left"},
	StaticMessage{MessageId::FormsNameRequired, "forms.errors.name",
				  "Enter a name."},
	StaticMessage{MessageId::FormsCategoryRequired, "forms.errors.category",
				  "Enter a category."},
	StaticMessage{MessageId::FormsTypeRequired, "forms.errors.type",
				  "Enter a storage type."},
	StaticMessage{MessageId::FormsTagKeyRequired, "forms.errors.tag",
				  "Enter a key or remove this tag."},
	StaticMessage{MessageId::FormsRequiredHint, "forms.required_hint",
				  "* Required fields"},
	StaticMessage{MessageId::FormsDiscardTitle, "forms.discard.title",
				  "Discard changes?"},
	StaticMessage{
		MessageId::FormsDiscardHint, "forms.discard.hint",
		"Your edits and any photos waiting to be added will be lost."},
	StaticMessage{MessageId::FormsDiscard, "forms.discard.confirm",
				  "Discard changes"},
	StaticMessage{MessageId::FormsContinue, "forms.discard.continue",
				  "Keep editing"},
	StaticMessage{MessageId::FormsSaveAnyway, "forms.warning.save_anyway",
				  "Save anyway"},
	StaticMessage{MessageId::FormsMissingStorage, "forms.warning.no_storage",
				  "You can assign this item to a storage later."},
	StaticMessage{MessageId::FormsMissingPhoto, "forms.warning.no_photos",
				  "You can add photos later."},
	StaticMessage{MessageId::FormsMissingStorageAndPhoto,
				  "forms.warning.no_storage_or_photos",
				  "You can add photos and choose a storage later."},
	StaticMessage{MessageId::FormsArchiveWithContents, "forms.warning.archive",
				  "This storage contains other records. Its contents will stay "
				  "linked to it."},
	StaticMessage{MessageId::FormsArchiveSwitch, "forms.storage.archive_switch",
				  "Archived"},
	StaticMessage{MessageId::FormsMessageSaved, "forms.feedback.saved",
				  "Saved"},
	StaticMessage{MessageId::FormsMessageUnchanged, "forms.feedback.unchanged",
				  "No changes"},
	StaticMessage{MessageId::FormsMessageFailed, "forms.feedback.failed",
				  "Couldn’t save changes. Review the details below."},
	StaticMessage{MessageId::FormsMessageConfirm, "forms.feedback.confirm",
				  "Review before saving"},
	StaticMessage{
		MessageId::FormsMissingParent, "forms.warning.parent_missing",
		"Choose another parent or move this storage to the top level."},
	StaticMessage{MessageId::FormsParentCycle, "forms.warning.parent_cycle",
				  "A storage can’t go inside itself or one of its contents."},
	StaticMessage{MessageId::FormsStorageMissing,
				  "forms.warning.storage_missing",
				  "Choose an existing storage or leave the item unassigned."},
	StaticMessage{MessageId::FormsTagSuggestions, "forms.tags.suggestions",
				  "Use an existing tag key"},
	StaticMessage{MessageId::FormsTagClearConfirm, "forms.tags.clear_confirm",
				  "Remove all tags?"},
	StaticMessage{MessageId::FormsTagKeep, "forms.tags.keep", "Keep tags"},
	StaticMessage{MessageId::FormsSuggestedCategories, "forms.category.recent",
				  "Choose a category"},
	StaticMessage{MessageId::FormsSuggestedTypes, "forms.type.recent",
				  "Choose a storage type"},
	StaticMessage{MessageId::FormsParent, "forms.storage.parent_label",
				  "Parent storage"},
	StaticMessage{MessageId::FormsPhotosPendingMain,
				  "forms.photos.pending_main",
				  "This will be the main photo after saving."},
	StaticMessage{MessageId::FormsPhotosPendingUnavailable,
				  "forms.photos.unavailable",
				  "This photo is not ready to become the main photo."},
	StaticMessage{
		MessageId::FormsIdentityConflict, "forms.warning.id_conflict",
		"This record couldn’t be assigned a unique ID. Save again to retry."},
	StaticMessage{MessageId::FormsSaveRetry, "forms.feedback.retry",
				  "Check free space and try saving again."},
	StaticMessage{MessageId::FormsSaveFailedTitle,
				  "forms.feedback.failed_title", "Couldn’t save changes"},
	StaticMessage{MessageId::ChoiceSearch, "choice.search", "Search this list"},
	StaticMessage{MessageId::DetailsListing, "details.listing", "Listing"},
	StaticMessage{MessageId::DetailsFinance, "details.finance", "Finances"},
	StaticMessage{MessageId::DetailsBrokenPhoto, "details.photos.broken",
				  "Photo unavailable. Open to manage it."},
	StaticMessage{MessageId::DetailsLoadingPhoto, "details.photos.loading",
				  "Loading photo…"},
	StaticMessage{MessageId::DetailsExportPhoto, "details.photos.export",
				  "Export photo as JPEG"},
	StaticMessage{MessageId::DetailsMissingStorage, "details.storage.missing",
				  "Storage is missing. Edit the item to choose another one."},
	StaticMessage{
		MessageId::DetailsParentCycle, "details.parent.cycle",
		"This storage is inside itself. Edit it to choose another parent."},
	StaticMessage{
		MessageId::DetailsMissingParent, "details.parent.missing",
		"Parent storage is missing. Edit this storage to choose another one."},
	StaticMessage{MessageId::DetailsNested, "details.nested", "Include nested"},
	StaticMessage{MessageId::DetailsCollapse, "details.collapse", "Collapse"},
	StaticMessage{MessageId::DetailsNoItems, "details.items.empty",
				  "No items here yet."},
	StaticMessage{MessageId::DetailsHiddenItems, "details.items.hidden",
				  "All items here are archived. Include archived to see them."},
	StaticMessage{MessageId::ViewerZoomOut, "photo.viewer.zoom_out",
				  "Zoom out"},
	StaticMessage{MessageId::ViewerZoomIn, "photo.viewer.zoom_in", "Zoom in"},
	StaticMessage{MessageId::ViewerFit, "photo.viewer.fit", "Fit to screen"},
	StaticMessage{MessageId::ViewerRetry, "photo.viewer.retry", "Try again"},
	StaticMessage{MessageId::ViewerUnavailable, "photo.viewer.unavailable",
				  "This photo is missing or unreadable."},
	StaticMessage{MessageId::ViewerEmptyHint, "photo.viewer.empty_hint",
				  "Add a photo from your device."},
	StaticMessage{MessageId::ViewerMetadata, "photo.viewer.metadata",
				  "Photo details"},
	StaticMessage{MessageId::ViewerItem, "photo.viewer.item", "Item"},
	StaticMessage{MessageId::ViewerStorage, "photo.viewer.storage", "Storage"},
	StaticMessage{MessageId::ViewerDimensions, "photo.viewer.dimensions",
				  "Dimensions"},
	StaticMessage{MessageId::ViewerSize, "photo.viewer.size", "Stored size"},
	StaticMessage{MessageId::ViewerSource, "photo.viewer.source",
				  "Source format"},
	StaticMessage{MessageId::ViewerRotationHint, "photo.viewer.rotation_hint",
				  "Rotation only affects this view. The stored photo and JPEG "
				  "export keep their original orientation."},
	StaticMessage{MessageId::ViewerDeleteWarning, "photo.viewer.delete_warning",
				  "Delete this photo from the catalog? This cannot be undone. "
				  "The original on your device will stay where it is."},
	StaticMessage{MessageId::ViewerKeep, "photo.viewer.keep", "Keep photo"},
	StaticMessage{MessageId::ViewerMain, "photo.viewer.main", "Main photo"},
	StaticMessage{MessageId::PhotoUnitByte, "photo.size.bytes", "B"},
	StaticMessage{MessageId::PhotoUnitKiB, "photo.size.kib", "KiB"},
	StaticMessage{MessageId::PhotoUnitMiB, "photo.size.mib", "MiB"},
	StaticMessage{MessageId::DeckSaved, "photo.deck.saved", "Saved"},
	StaticMessage{MessageId::DeckAdded, "photo.deck.added", "Added"},
	StaticMessage{MessageId::DeckHeading, "photo.deck.heading", "Photos"},
	StaticMessage{MessageId::DeckClearAll, "photo.deck.clear_all",
				  "Clear added photos"},
	StaticMessage{MessageId::DeckKeepAll, "photo.deck.keep_all",
				  "Keep added photos"},
	StaticMessage{MessageId::DeckClearWarning, "photo.deck.clear_warning",
				  "Remove all new photos from this draft? Saved photos will "
				  "stay in the catalog."},
	StaticMessage{MessageId::DeckDeleteWarning, "photo.deck.delete_warning",
				  "Delete this saved photo now? Cancelling your other edits "
				  "will not bring it back."},
	StaticMessage{MessageId::DeckRemove, "photo.deck.remove", "Remove"},
	StaticMessage{MessageId::DeckCancelMain, "photo.deck.cancel_main",
				  "Undo main choice"},
	StaticMessage{MessageId::DeckNewMain, "photo.deck.new_main",
				  "Main on save"},
	StaticMessage{MessageId::DeckBroken, "photo.deck.broken",
				  "Photo unavailable"},
	StaticMessage{MessageId::DeckImportFailed, "photo.deck.failed",
				  "Could not add this file"},
	StaticMessage{MessageId::DeckChangeMain, "photo.deck.change_main",
				  "Make main"},
	StaticMessage{MessageId::DeckMain, "photo.deck.main", "Main"},
	StaticMessage{MessageId::AddItemHint, "shell.add.item_hint",
				  "Start with a name and a category. Add photos or sale "
				  "details when you’re ready."},
	StaticMessage{MessageId::AddWithPhotos, "shell.add.with_photos",
				  "Start with photos"},
	StaticMessage{MessageId::AddWithPhotosHint, "shell.add.with_photos_hint",
				  "Pick photos for a new item, then fill in its details."},
	StaticMessage{
		MessageId::AddStorageHint, "shell.add.storage_hint",
		"Create a place to keep things, such as a room, a shelf or a box."},
	StaticMessage{MessageId::AddDestination, "shell.add.destination",
				  "Starting location"},
	StaticMessage{MessageId::AddUnassigned, "shell.add.unassigned",
				  "Choose later in the form"},
	StaticMessage{MessageId::AddLocationHint, "shell.add.location_hint",
				  "Use the same place for several new records. Leaving Add "
				  "clears this choice."},
	StaticMessage{MessageId::AddLocationClear, "shell.add.clear",
				  "Clear location"},
	StaticMessage{MessageId::MoreBackupHint, "shell.more.backup_hint",
				  "Save a ZIP copy, review a backup or restore your catalog."},
	StaticMessage{MessageId::MoreGuideHint, "shell.more.guide_hint",
				  "Follow highlights on the screen. Examples leave your "
				  "records unchanged."},
	StaticMessage{MessageId::PhotosSelectImport, "workflow.photo.select_import",
				  "Choose the photos to add."},
	StaticMessage{MessageId::PhotosSelectionCancelled,
				  "workflow.photo.selection_cancelled",
				  "No new photos selected."},
	StaticMessage{
		MessageId::PhotosSelectionFailed, "workflow.photo.selection_failed",
		"Couldn’t load the selection. Try choosing the photos again."},
	StaticMessage{MessageId::PhotosPickerUnavailable,
				  "workflow.photo.picker_unavailable",
				  "Couldn’t open the photo picker."},
	StaticMessage{MessageId::PhotosSelectPendingItem,
				  "workflow.photo.select_pending_item",
				  "Choose photos for this item."},
	StaticMessage{MessageId::PhotosSelectPendingStorage,
				  "workflow.photo.select_pending_storage",
				  "Choose photos for this storage."},
	StaticMessage{MessageId::PhotosPendingNoneSelected,
				  "workflow.photo.pending_none_selected",
				  "No photos selected."},
	StaticMessage{MessageId::PhotosJpegDestinationCancelled,
				  "workflow.photo.jpeg_destination_cancelled",
				  "JPEG export cancelled."},
	StaticMessage{MessageId::PhotosJpegDestinationFailed,
				  "workflow.photo.jpeg_destination_failed",
				  "Choose another location for the JPEG."},
	StaticMessage{MessageId::PhotosJpegCancelled,
				  "workflow.photo.jpeg_cancelled", "JPEG export cancelled."},
	StaticMessage{
		MessageId::PhotosJpegFailed, "workflow.photo.jpeg_failed",
		"Couldn’t save the JPEG. Check the available space and try again."},
	StaticMessage{MessageId::PhotosJpegPickerUnavailable,
				  "workflow.photo.jpeg_picker_unavailable",
				  "Couldn’t open the file picker. Try again."},
	StaticMessage{MessageId::PhotosDeleteCancelled,
				  "workflow.photo.delete_cancelled", "Photo kept."},
	StaticMessage{MessageId::PhotosPendingStagingCancelled,
				  "workflow.photo.pending_staging_cancelled",
				  "Stopped adding photos. Check the selection before saving."},
	StaticMessage{MessageId::PhotosPendingStagingFailed,
				  "workflow.photo.pending_staging_failed",
				  "Couldn’t add these photos to the draft. Check that the "
				  "files are available."},
	StaticMessage{MessageId::PhotosImportCancelled,
				  "workflow.photo.import_cancelled", "Photo import cancelled."},
	StaticMessage{MessageId::PhotosImportFailed, "workflow.photo.import_failed",
				  "Couldn’t add the photos. Check the files and try again."},
	StaticMessage{MessageId::PhotosMetadataUpdateFailed,
				  "workflow.photo.metadata_update_failed",
				  "Couldn’t change the main photo. Try again."},
	StaticMessage{MessageId::PhotosMainUpdated, "workflow.photo.main_updated",
				  "Main photo updated."},
	StaticMessage{MessageId::PhotosMainUnchanged,
				  "workflow.photo.main_unchanged",
				  "This is already the main photo."},
	StaticMessage{MessageId::PhotosDeleteFailed, "workflow.photo.delete_failed",
				  "Couldn’t delete the photo. Try again."},
	StaticMessage{MessageId::PhotosPendingCleanupPartial,
				  "workflow.photo.pending_cleanup_partial",
				  "Some temporary copies could not be removed."},
	StaticMessage{MessageId::PhotosPendingCleared,
				  "workflow.photo.pending_cleared",
				  "Removed the new photos from this draft."},
	StaticMessage{MessageId::PhotosPendingCleanupRetry,
				  "workflow.photo.pending_cleanup_retry",
				  "Couldn’t remove the temporary copy. Try removing it again."},
	StaticMessage{MessageId::PhotosPendingRemoved,
				  "workflow.photo.pending_removed",
				  "Removed this photo from the draft."},
	StaticMessage{MessageId::PhotosNoneAdded, "workflow.photo.none_added",
				  "No new photos were added."},
	StaticMessage{MessageId::PhotosItemSaved, "workflow.photo.item_saved",
				  "Item saved."},
	StaticMessage{MessageId::PhotosStorageSaved, "workflow.photo.storage_saved",
				  "Storage saved."},
	StaticMessage{MessageId::PhotosChoiceApplied,
				  "workflow.photo.choice_applied",
				  "The selected photo is now the main photo."},
	StaticMessage{MessageId::PhotosChoiceSkipped,
				  "workflow.photo.choice_skipped",
				  "The selected photo couldn’t be set as main."},
	StaticMessage{MessageId::PhotosDeleted, "workflow.photo.deleted",
				  "Photo deleted."},
	StaticMessage{MessageId::PhotosUnchanged, "workflow.photo.unchanged",
				  "No photo was deleted."},
	StaticMessage{MessageId::PhotosUnusedFile, "workflow.photo.unused_file",
				  "The image file may still take up space on this device."},
	StaticMessage{MessageId::PhotosDuplicatePending, "photos.duplicate_pending",
				  "This looks like another photo in this draft. Remove one if "
				  "you only need one copy."},
	StaticMessage{
		MessageId::PhotosDuplicateSaved, "photos.duplicate_saved",
		"This looks like a photo already saved here. You can still add it."},
	StaticMessage{
		MessageId::PhotosDuplicateAdded, "photos.duplicate_added",
		"Some photos may be duplicates. Check the album before adding more."},
	StaticMessage{MessageId::PhotosFeedbackReview, "photos.feedback_review",
				  "Some photos need attention."},
	StaticMessage{MessageId::FeedbackShowDetails, "feedback.show_details",
				  "Show technical details"},
	StaticMessage{MessageId::FeedbackHideDetails, "feedback.hide_details",
				  "Hide technical details"},
	StaticMessage{MessageId::FeedbackNoCatalog, "feedback.no_catalog",
				  "Shuba can’t open its files. Restart the app and check the "
				  "available space on this device."},
	StaticMessage{MessageId::BackupReviewTitle, "backup.review.title",
				  "Review backup"},
	StaticMessage{MessageId::BackupCurrent, "backup.counts.current", "Current"},
	StaticMessage{MessageId::BackupIncoming, "backup.counts.incoming",
				  "Backup"},
	StaticMessage{MessageId::BackupExportHint, "backup.action.export_hint",
				  "Save records and available photos in a ZIP file."},
	StaticMessage{MessageId::DiagnosticExportHint,
				  "backup.action.diagnostic_hint",
				  "Include reports, original records and extra files for "
				  "troubleshooting."},
	StaticMessage{
		MessageId::BackupImportHint, "backup.action.import_hint",
		"Choose a file and check its contents before making changes."},
	StaticMessage{MessageId::BackupCancelRecovery,
				  "backup.action.cancel_recovery", "Back to recovery"},
	StaticMessage{MessageId::BackupReviewReplace, "backup.review.replace",
				  "Restoring replaces this catalog. Items won’t merge. Save a "
				  "separate backup first if you need both copies."},
	StaticMessage{MessageId::BackupReviewUnavailable,
				  "backup.review.unavailable",
				  "The current catalog could not be opened. Restoring will "
				  "replace its files with this backup."},
	StaticMessage{MessageId::RecoveryOpenFailed, "recovery.warning.open_failed",
				  "Shuba couldn’t open your catalog. Save the diagnostics "
				  "before restoring a trusted backup."},
	StaticMessage{MessageId::RecoveryNoFolder, "recovery.warning.unavailable",
				  "Shuba can’t reach its files. Check the device’s storage and "
				  "restart the app."},
	StaticMessage{MessageId::RecoverySafeMode, "recovery.warning.safe_mode",
				  "Shuba stopped during startup. You can try opening the "
				  "catalog again or restore a backup."},
	StaticMessage{MessageId::RecoveryReportShow, "recovery.report.show",
				  "View issues"},
	StaticMessage{MessageId::RecoveryReportHide, "recovery.report.hide",
				  "Hide report"},
	StaticMessage{MessageId::RecoveryReportDetails, "recovery.report.details",
				  "Show technical details"},
	StaticMessage{MessageId::RecoveryDetailsHide,
				  "recovery.report.hide_details", "Hide technical details"},
	StaticMessage{MessageId::RecoveryReportAdditional,
				  "recovery.report.additional", "More details"},
	StaticMessage{MessageId::RecoveryItemsSkipped,
				  "recovery.counts.items_skipped", "Unreadable items"},
	StaticMessage{MessageId::RecoveryStoragesSkipped,
				  "recovery.counts.storages_skipped", "Unreadable storages"},
	StaticMessage{MessageId::RecoveryPhotosSkipped,
				  "recovery.counts.photos_skipped", "Unreadable photo records"},
	StaticMessage{MessageId::RecoveryMediaMissing,
				  "recovery.counts.missing_files", "Missing photo files"},
	StaticMessage{MessageId::RecoveryBroken, "recovery.counts.broken",
				  "Broken links"},
	StaticMessage{MessageId::RecoveryOrphan, "recovery.counts.orphans",
				  "Unlinked photos"},
	StaticMessage{MessageId::RecoveryInterrupted, "recovery.interrupted",
				  "Import was interrupted. Shuba restored your previous "
				  "catalog. Check the records and save a backup."},
	StaticMessage{MessageId::RecoveryInterruptedLink,
				  "recovery.interrupted_link",
				  "Previous catalog restored. Review"},
	StaticMessage{
		MessageId::RecoveryAmbiguous, "recovery.interrupted_blocked",
		"Import was interrupted. Shuba found files it couldn’t safely restore "
		"automatically. Your files are still on this device."},
	StaticMessage{MessageId::BackupDamaged, "backup.feedback.damaged",
				  "This ZIP is damaged or incomplete. Try another backup. Your "
				  "catalog hasn’t changed."},
	StaticMessage{MessageId::BackupNoSpace, "backup.feedback.no_space",
				  "There isn’t enough space to unpack the backup. Free up "
				  "space on this device and try again."},
	StaticMessage{MessageId::BackupReviewCleanupFailed,
				  "backup.feedback.cleanup_failed",
				  "Your catalog hasn’t changed. Some temporary files could not "
				  "be removed."},
	StaticMessage{MessageId::BackupLocalTitle, "backup.local.title",
				  "Earlier catalogs"},
	StaticMessage{MessageId::BackupLocalFind, "backup.local.find",
				  "Find earlier catalogs"},
	StaticMessage{MessageId::BackupLocalFindHint, "backup.local.find_hint",
				  "Look for a copy saved on this device before a restore."},
	StaticMessage{MessageId::BackupLocalOnDevice, "backup.local.on_device",
				  "On this device"},
	StaticMessage{MessageId::BackupLocalIntro, "backup.local.intro",
				  "Choose a copy to compare it with your catalog. You can go "
				  "back without making changes."},
	StaticMessage{MessageId::BackupLocalSavedHint, "backup.local.saved",
				  "Saved before a restore. Time shown is local."},
	StaticMessage{MessageId::BackupLocalInterrupted, "backup.local.interrupted",
				  "Interrupted restore"},
	StaticMessage{
		MessageId::BackupLocalInterruptedHint, "backup.local.interrupted_hint",
		"The previous catalog may be incomplete. Review it carefully."},
	StaticMessage{MessageId::BackupLocalRetention, "backup.local.retention",
				  "A later restore can replace this copy. Save your current "
				  "catalog as a ZIP outside Shuba for safekeeping."},
	StaticMessage{MessageId::BackupLocalEmpty, "backup.local.empty",
				  "No earlier catalogs found"},
	StaticMessage{MessageId::BackupLocalEmptyHint, "backup.local.empty_hint",
				  "Shuba saves the current catalog before a restore. You can "
				  "also restore a ZIP saved outside Shuba."},
	StaticMessage{MessageId::BackupLocalRefresh, "backup.local.refresh",
				  "Check again"},
	StaticMessage{MessageId::BackupLocalIncoming, "backup.local.incoming",
				  "Copy"},
	StaticMessage{MessageId::BackupLocalCancelled, "backup.local.cancelled",
				  "Canceled. Your catalog hasn’t changed."},
	StaticMessage{MessageId::BackupLocalPartial, "backup.local.partial",
				  "Some folders couldn’t be read. The list may be incomplete."},
	StaticMessage{MessageId::BackupLocalScanFailed, "backup.local.scan_failed",
				  "Couldn’t open the folder for earlier catalogs. Check device "
				  "storage and try again."},
	StaticMessage{MessageId::BackupLocalReviewFailed,
				  "backup.local.review_failed",
				  "Couldn’t open this copy. Check again or choose another "
				  "copy. Your catalog hasn’t changed."},
	StaticMessage{MessageId::BackupLocalSpace, "backup.local.space",
				  "Couldn’t prepare this copy for review. Check free space on "
				  "the device and try again."},
	StaticMessage{MessageId::BackupRuntimeFilesExcluded,
				  "backup.review.runtime_files",
				  "Reports, previous copies and temporary files will stay in "
				  "the ZIP. Shuba will restore only catalog data."},
	StaticMessage{MessageId::BackupReviewChanged, "backup.review.changed",
				  "The copy changed or became unavailable. Your catalog hasn’t "
				  "changed. Choose the copy again to review it."},
	StaticMessage{MessageId::BackupUseDefaultSettings,
				  "backup.review.settings_missing",
				  "The backup has no settings file. Shuba will use the default "
				  "settings."},
	StaticMessage{MessageId::BackupKeepInvalidSettings,
				  "backup.review.settings_invalid",
				  "Shuba will use default settings and keep the unreadable "
				  "settings file in diagnostics."},
	StaticMessage{MessageId::BackupEmptyList, "backup.review.empty_list",
				  "Missing list. Restores empty."},
	StaticMessage{MessageId::BackupRestoredEmptyLists,
				  "backup.feedback.restored_empty",
				  "Restored the available records. Missing lists are empty."},
	StaticMessage{MessageId::BackupRestoredSettings,
				  "backup.feedback.restored_settings",
				  "Catalog restored with default settings."},
	StaticMessage{MessageId::BackupRestorePreparationFailed,
				  "backup.feedback.defaults_failed",
				  "Couldn’t prepare this copy for restore. Check free space "
				  "and select it again. Your catalog hasn’t changed."},
	StaticMessage{MessageId::ProgressPhotosReady, "work.photos.prepare",
				  "Preparing photos"},
	StaticMessage{MessageId::ProgressPhotosAdd, "work.photos.add",
				  "Adding photos"},
	StaticMessage{MessageId::ProgressCover, "work.photos.cover",
				  "Changing cover photo"},
	StaticMessage{MessageId::ProgressRemovePhoto, "work.photos.remove",
				  "Deleting photo"},
	StaticMessage{MessageId::ProgressItem, "work.save.item", "Saving item"},
	StaticMessage{MessageId::ProgressStorage, "work.save.storage",
				  "Saving storage"},
	StaticMessage{MessageId::ProgressJpeg, "work.jpeg", "Exporting JPEG"},
	StaticMessage{MessageId::ProgressBackup, "work.backup", "Creating backup"},
	StaticMessage{MessageId::ProgressDiagnostic, "work.report",
				  "Saving diagnostics"},
	StaticMessage{MessageId::ProgressReview, "work.review", "Checking backup"},
	StaticMessage{MessageId::ProgressReplace, "work.restore",
				  "Restoring catalog"},
	StaticMessage{MessageId::ProgressDiscard, "work.discard", "Closing review"},
	StaticMessage{MessageId::ProgressFind, "work.earlier.find",
				  "Looking for catalogs"},
	StaticMessage{MessageId::ProgressLocal, "work.earlier.review",
				  "Checking catalog"},
	StaticMessage{MessageId::ProgressPreparing, "work.step.preparing",
				  "Getting ready…"},
	StaticMessage{MessageId::ProgressCopy, "work.step.copy", "Copying data"},
	StaticMessage{MessageId::ProgressDuplicate, "work.step.duplicate",
				  "Checking for duplicates"},
	StaticMessage{MessageId::ProgressReadPhoto, "work.step.open",
				  "Reading photo"},
	StaticMessage{MessageId::ProgressCompress, "work.step.compress",
				  "Encoding photo"},
	StaticMessage{MessageId::ProgressCatalog, "work.step.catalog",
				  "Updating records"},
	StaticMessage{MessageId::ProgressWritePhoto, "work.step.photo",
				  "Saving photo"},
	StaticMessage{MessageId::ProgressVerify, "work.step.verify",
				  "Checking files"},
	StaticMessage{MessageId::ProgressPacking, "work.step.pack", "Writing ZIP"},
	StaticMessage{MessageId::ProgressUnpack, "work.step.unpack",
				  "Unpacking ZIP"},
	StaticMessage{MessageId::ProgressPrevious, "work.step.previous",
				  "Saving current catalog"},
	StaticMessage{MessageId::ProgressOpen, "work.step.load", "Opening catalog"},
	StaticMessage{MessageId::ProgressFolder, "work.step.folder",
				  "Searching this device"},
	StaticMessage{MessageId::ProgressFinish, "work.step.finish", "Finishing…"},
	StaticMessage{MessageId::ProgressStopping, "work.stopping", "Stopping…"},
	StaticMessage{MessageId::ProgressWaiting, "work.step.wait",
				  "Waiting for a safe point"},
	StaticMessage{MessageId::StorageFilterTypes, "storage.filters.types",
				  "Storage types"},
	StaticMessage{MessageId::StorageFilterParent, "storage.filters.parent",
				  "Direct parent"},
	StaticMessage{MessageId::StorageFilterClearTypes,
				  "storage.filters.clear_types", "Clear type selection"},
	StaticMessage{MessageId::StorageFilterClearParent,
				  "storage.filters.clear_parent", "Show all levels"},
	StaticMessage{MessageId::FilterClearCategory,
				  "catalog.filters.clear_category", "Clear category selection"},
	StaticMessage{MessageId::FilterClearStatus, "catalog.filters.clear_status",
				  "Remove this status filter"},
	StaticMessage{MessageId::FilterClearLocation,
				  "catalog.filters.clear_location",
				  "Show items in all locations"},
	StaticMessage{MessageId::FilterDirectOnly, "catalog.filters.direct_only",
				  "Direct only"},
	StaticMessage{MessageId::FilterClearPhoto, "catalog.filters.clear_photo",
				  "Clear photo filter"},
	StaticMessage{MessageId::FilterExcludeArchive,
				  "catalog.filters.exclude_archive", "Hide archived items"},
	StaticMessage{MessageId::BackupEmptyReplacement,
				  "backup.warning.empty_replacement",
				  "This copy has no readable records. Replacing your catalog "
				  "will leave it with no items, storages or photos."},
	StaticMessage{MessageId::SettingsTitle, "settings.title",
				  "Catalog settings"},
	StaticMessage{MessageId::SettingsSummary, "settings.summary",
				  "Currency shortcut {currency} · JPEG quality {quality}%"},
	StaticMessage{MessageId::SettingsCurrency, "settings.currency",
				  "Suggested currency"},
	StaticMessage{MessageId::SettingsCurrencyHelp, "settings.currency.hint",
				  "Enter an amount, then tap + next to the currency field to "
				  "use this label. Saved prices stay the same."},
	StaticMessage{MessageId::SettingsQuality, "settings.quality",
				  "JPEG export quality, 1–100"},
	StaticMessage{MessageId::SettingsQualityHelp, "settings.quality.hint",
				  "Lower values make smaller JPEGs. Higher values keep more "
				  "detail. Originals and backups are unchanged."},
	StaticMessage{MessageId::SettingsReset, "settings.reset", "Use defaults"},
	StaticMessage{MessageId::SettingsResetHint, "settings.reset.hint",
				  "BYN and 90% quality. Save to apply."},
	StaticMessage{MessageId::SettingsSave, "settings.save", "Save settings"},
	StaticMessage{MessageId::SettingsSaved, "settings.saved",
				  "Catalog settings saved."},
	StaticMessage{MessageId::SettingsSavedWarning, "settings.saved.warning",
				  "Settings saved, but Shuba couldn’t maintain all previous "
				  "copies. Export a backup for safekeeping."},
	StaticMessage{MessageId::SettingsDiscard, "settings.discard",
				  "Your unsaved settings will be lost. Other catalog data will "
				  "stay the same."},
	StaticMessage{MessageId::SettingsCurrencyError, "settings.error.currency",
				  "Enter a currency label, such as BYN or EUR."},
	StaticMessage{MessageId::SettingsQualityError, "settings.error.quality",
				  "Enter a whole number from 1 to 100."},
	StaticMessage{MessageId::SettingsUnavailable, "settings.error.unavailable",
				  "Settings couldn’t be read. Restart Shuba and check the "
				  "catalog before trying again."},
	StaticMessage{MessageId::SettingsConflict, "settings.error.conflict",
				  "The catalog changed. Restart Shuba to load the latest "
				  "settings before editing."},
	StaticMessage{
		MessageId::SettingsFailed, "settings.error.failed",
		"Settings couldn’t be saved. Check free space and try again."},
	StaticMessage{MessageId::SettingsProgress, "settings.progress",
				  "Saving settings"},
	StaticMessage{MessageId::SettingsShortcut, "settings.shortcut",
				  "Use {currency} for this amount"},
	StaticMessage{MessageId::RecoveryRecords, "recovery.records.title",
				  "Open a record"},
	StaticMessage{
		MessageId::RecoveryMissingPhoto, "recovery.records.photo",
		"Photo file missing. Check an earlier backup or add another copy."},
	StaticMessage{MessageId::RecoverySeveralMain,
				  "recovery.records.several_main",
				  "Several main photos. Choose one in the viewer."},
	StaticMessage{
		MessageId::RecoverySamePosition, "recovery.records.position",
		"Some photos share a position. They are shown in date order."},
	StaticMessage{MessageId::RecoveryRecordsNext, "recovery.records.next",
				  "Next issues"},
	StaticMessage{MessageId::RecoveryRecordsBack, "recovery.records.previous",
				  "Previous issues"},
	StaticMessage{MessageId::RecoveryMediaOffline, "recovery.report.media_scan",
				  "Shuba couldn’t check every photo file. Keep your backups "
				  "until you can verify the photos."},
	StaticMessage{MessageId::RecoveryNoOwner, "recovery.counts.no_owner",
				  "Photos without an item or storage"},
	StaticMessage{MessageId::RecoveryUnrecognized, "recovery.counts.ignored",
				  "Other files in the photo folder"},
	StaticMessage{
		MessageId::RecoveryUnlinkedHelp, "recovery.report.unlinked",
		"Some data has no record you can open. Save a ZIP before trying an "
		"earlier catalog. Technical details list the affected entries."},
	StaticMessage{
		MessageId::RecoveryIssuesResolved, "recovery.report.resolved",
		"Shuba found no remaining issues when it reloaded this catalog."},
	StaticMessage{MessageId::ShellOperationBusy, "shell.operation.busy",
				  "An operation is already in progress."},
	StaticMessage{MessageId::ShellOperationHeading, "shell.operation.heading",
				  "Operation in progress"},
	StaticMessage{MessageId::ShellOperationCancel, "shell.operation.cancel",
				  "Cancel operation"},
	StaticMessage{MessageId::ShellOperationFailed, "shell.operation.failed",
				  "Operation failed."},
};

// Keep the walkthrough copy separate while preserving MessageId order for
// translators and direct lookups. The count and checks below catch gaps,
// duplicates and missing labels at compile time.
constexpr auto static_message_table = [] {
	std::array<StaticMessage, static_cast<std::size_t>(MessageId::Count)>
		table{};
	for (const auto& entry : app_messages)
		table[static_cast<std::size_t>(entry.id)] = entry;
	for (const auto& entry : guide_messages)
		table[static_cast<std::size_t>(entry.id)] = entry;
	return table;
}();
static_assert(std::size(app_messages) + std::size(guide_messages)
			  == static_message_table.size());

constexpr std::array presentation_message_table{
	PresentationMessage{"catalog.item_status.draft", "Draft"},
	PresentationMessage{"catalog.item_status.planned", "Planned"},
	PresentationMessage{"catalog.item_status.listed", "Listed"},
	PresentationMessage{"catalog.item_status.sold", "Sold"},
	PresentationMessage{"catalog.item_status.archived", "Archived"},
	PresentationMessage{"storage.lifecycle.active", "Active"},
	PresentationMessage{"storage.lifecycle.archived", "Archived"},
	PresentationMessage{"catalog.photo_presence.usable", "Photos available"},
	PresentationMessage{"catalog.photo_presence.none", "No photos"},
	PresentationMessage{"catalog.photo_presence.broken",
						"Photos need attention"},
	PresentationMessage{"catalog.photo_presence.mixed",
						"Some photos need attention"},
	PresentationMessage{"catalog.photo_filter.any", "Any photo state"},
	PresentationMessage{"catalog.photo_filter.has", "Has photos"},
	PresentationMessage{"catalog.photo_filter.none", "No photos"},
	PresentationMessage{"catalog.photo_filter.broken", "Broken photos"},
	PresentationMessage{"photo.pending_status.selected", "Selected"},
	PresentationMessage{"photo.pending_status.staged", "Staged"},
	PresentationMessage{"photo.pending_status.failed", "Failed"},
	PresentationMessage{"photo.pending_status.cancelled", "Cancelled"},
	PresentationMessage{"photo.pending_status.removed", "Removed"},
	PresentationMessage{"photo.pending_status.consumed", "Imported"},
	PresentationMessage{"catalog.load_status.normal", "Loaded normally"},
	PresentationMessage{"catalog.load_status.degraded", "Loaded with warnings"},
	PresentationMessage{"catalog.load_status.fatal", "Could not load"},
	PresentationMessage{"startup_source.existing", "Existing catalog"},
	PresentationMessage{"startup_source.empty", "New empty catalog"},
	PresentationMessage{"startup_source.demo", "Demo catalog"},
	PresentationMessage{"startup_source.path_failed",
						"Storage path unavailable"},
	PresentationMessage{"startup_source.initialization_failed",
						"Catalog initialization failed"},
	PresentationMessage{"startup_source.load_failed", "Catalog loading failed"},
	PresentationMessage{"startup_source.exception", "Startup exception"},
	PresentationMessage{"startup_source.safe_mode", "Startup safe mode"},
};

constexpr std::array warning_message_table{
	PresentationMessage{"catalog.warning.no_photo", "no photo"},
	PresentationMessage{"catalog.warning.broken_photos", "broken photos"},
	PresentationMessage{"catalog.warning.broken_storage", "broken storage"},
	PresentationMessage{"catalog.warning.broken_parent", "broken parent"},
	PresentationMessage{"catalog.warning.archived", "archived"},
	PresentationMessage{"catalog.warning.archived_storage", "archived storage"},
};

constexpr std::array template_message_table{
	PresentationMessage{"recovery.technical_information",
						"Technical information"},
	PresentationMessage{"catalog.filters.summary.applied",
						"Active filters: {filters}"},
	PresentationMessage{"catalog.filters.draft_summary",
						"Draft filters: {filters}"},
	PresentationMessage{"catalog.filters.summary.none", "No active filters"},
	PresentationMessage{"catalog.filters.summary.categories",
						"Categories: {categories}"},
	PresentationMessage{"catalog.filters.summary.statuses",
						"Statuses: {statuses}"},
	PresentationMessage{"catalog.filters.summary.storage_unassigned",
						"Storage: unassigned"},
	PresentationMessage{"catalog.filters.summary.storage",
						"Storage: {storage}"},
	PresentationMessage{"catalog.filters.summary.nested",
						"Including nested contents"},
	PresentationMessage{"catalog.filters.summary.photos",
						"Photos: {photo_presence}"},
	PresentationMessage{"catalog.filters.summary.listed_shortcut",
						"Listed shortcut"},
	PresentationMessage{"catalog.filters.summary.sold_shortcut",
						"Sold shortcut"},
	PresentationMessage{"catalog.filters.summary.include_archived",
						"Including archived records"},
	PresentationMessage{"forms.item.storage", "Storage: {storage}"},
	PresentationMessage{"item.action.open_storage", "Open storage: {storage}"},
	PresentationMessage{"forms.storage.parent", "Parent storage: {storage}"},
	PresentationMessage{"storage.label.missing", "Storage not found: {id}"},
	PresentationMessage{"screen.listing.summary",
						"Listing: marketplace {marketplace}; URL {url}; price "
						"{price}; note {note}"},
	PresentationMessage{
		"screen.finance.summary",
		"Finance: source {source}; acquisition cost {acquisition_cost}; sale "
		"price {sale_price}; expenses {expenses}; profit {profit}"},
	PresentationMessage{
		"catalog.storage.choice",
		"Storage: {display_name}; type: {type}; location: {path_or_location}"},
	PresentationMessage{
		"shell.status",
		"Load: {load_status} · {source} · items={items} · storages={storages}"},
	PresentationMessage{"shell.status.demo",
						"Load: {load_status} · {source} · items={items} · "
						"storages={storages} · demo catalog"},
	PresentationMessage{
		"catalog.item.header",
		"Item: {name}; photo state: {photo_state}; category: {category}; "
		"status: {status}; storage: {storage_path}; warnings: {warnings}"},
	PresentationMessage{
		"catalog.storage.header",
		"Storage: {name}; type: {type}; path: {path}; location: {location}; "
		"notes: {notes}; warnings: {warnings}"},
	PresentationMessage{"catalog.result.item_card",
						"Item: {title}; photo state: {photo_state}; category: "
						"{category}; status: {status}; location: {location}; "
						"details: {details}; warnings: {warnings}"},
	PresentationMessage{
		"catalog.result.storage_card",
		"Storage: {title}; type: {type}; lifecycle: {lifecycle}; location: "
		"{location}; child storages: {direct_children}; items: {direct_items} "
		"direct, {nested_items} including nested contents; details: {details}; "
		"warnings: {warnings}"},
	PresentationMessage{
		"photo.deck.selection_summary",
		"{scope} photo {position} of {count}; total photos: {total}"},
	PresentationMessage{"photo.deck.stored_caption",
						"Stored photo {position} of {total}"},
	PresentationMessage{"photo.deck.staged_caption",
						"Staged photo {position} of {total}"},
	PresentationMessage{"preview.viewer.zoom_hint",
						"Zoom {scale}x; drag to pan; double-tap to fit."},
	PresentationMessage{
		"common.progress.summary",
		"Progress: {phase} · {message}{units} · {cancellability}"},
	PresentationMessage{"common.progress.no_events",
						"Progress: no events reported yet."},
	PresentationMessage{"common.progress.units", " · {current}/{total}"},
	PresentationMessage{"common.progress.current_units", " · {current}"},
	PresentationMessage{"common.progress.cancellable", "cancellable"},
	PresentationMessage{"common.progress.not_cancellable", "not cancellable"},
};

constexpr std::array plural_message_table{
	FormatterMessage{"catalog.result_count", "{count} result",
					 "{count} results"},
	FormatterMessage{"catalog.item_count", "{count} item", "{count} items"},
	FormatterMessage{"photo.staged_count", "{count} photo staged",
					 "{count} photos staged"},
	FormatterMessage{"catalog.results_count", "Results: {count} result",
					 "Results: {count} results"},
	FormatterMessage{"catalog.draft_results_count",
					 "Draft results: {count} result",
					 "Draft results: {count} results"},
	FormatterMessage{"photo.deck.current", "Current: {count} photo",
					 "Current: {count} photos"},
	FormatterMessage{"photo.deck.staged", "Staged: {count} photo",
					 "Staged: {count} photos"},
	FormatterMessage{"workflow.photo.added", "Added {count} photo.",
					 "Added {count} photos."},
	FormatterMessage{"workflow.photo.skipped", "Couldn’t add {count} photo.",
					 "Couldn’t add {count} photos."},
	FormatterMessage{"workflow.photo.ready", "{count} photo ready to save.",
					 "{count} photos ready to save."},
	FormatterMessage{"workflow.photo.saved_jpeg",
					 "Saved a JPEG ({count} byte).",
					 "Saved a JPEG ({count} bytes)."},
};

constexpr std::array progress_message_definition_table{
	ProgressMessageDefinition{platform::ProgressMessageId::CopyStarted,
							  "copy-started", "Copy", "Copy started."},
	ProgressMessageDefinition{platform::ProgressMessageId::Copying, "copying",
							  "Copy", "Copying content."},
	ProgressMessageDefinition{platform::ProgressMessageId::CopyCompleted,
							  "copy-completed", "Copy", "Copy completed."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::SourceFingerprintStarted,
		"source-fingerprint-started", "Source fingerprint",
		"Source-byte fingerprint started."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::SourceFingerprintCompleted,
		"source-fingerprint-completed", "Source fingerprint",
		"Source-byte fingerprint completed."},
	ProgressMessageDefinition{platform::ProgressMessageId::SourceDecodeStarted,
							  "source-decode-started", "Source image decode",
							  "Source image decode started."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::SourceDecodeCompleted,
		"source-decode-completed", "Source image decode",
		"Source image decode completed."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::SyntheticSourceDecodeStarted,
		"decode-started", "Source image decode",
		"Source image decode started."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::SyntheticSourceDecodeCompleted,
		"decode-completed", "Source image decode",
		"Source image decode completed."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::InternalPhotoDecodeStarted,
		"internal-decode-started", "Internal photo decode",
		"Internal photo decode started."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::InternalPhotoDecodeCompleted,
		"internal-decode-completed", "Internal photo decode",
		"Internal photo decode completed."},
	ProgressMessageDefinition{platform::ProgressMessageId::JpegWriteStarted,
							  "jpeg-write-started", "JPEG write",
							  "JPEG write started."},
	ProgressMessageDefinition{platform::ProgressMessageId::JpegWriteCompleted,
							  "jpeg-write-completed", "JPEG write",
							  "JPEG write completed."},
	ProgressMessageDefinition{platform::ProgressMessageId::JpegXlEncodeStarted,
							  "jxl-encode-started", "JPEG XL encode",
							  "JPEG XL encode started."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::JpegXlEncodeCompleted,
		"jxl-encode-completed", "JPEG XL encode", "JPEG XL encode completed."},
	ProgressMessageDefinition{platform::ProgressMessageId::JpegXlDecodeStarted,
							  "jxl-decode-started", "JPEG XL decode",
							  "JPEG XL decode started."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::JpegXlDecodeCompleted,
		"jxl-decode-completed", "JPEG XL decode", "JPEG XL decode completed."},
	ProgressMessageDefinition{platform::ProgressMessageId::ZipBuildStarted,
							  "zip-build-started", "ZIP archive",
							  "ZIP archive build started."},
	ProgressMessageDefinition{platform::ProgressMessageId::ZipBuildWriting,
							  "zip-build-writing", "ZIP archive",
							  "Writing ZIP archive."},
	ProgressMessageDefinition{platform::ProgressMessageId::ZipBuildValidating,
							  "zip-build-validating", "ZIP archive",
							  "Validating ZIP archive."},
	ProgressMessageDefinition{platform::ProgressMessageId::ZipInspecting,
							  "zip-inspecting", "ZIP archive",
							  "Inspecting ZIP archive entries."},
	ProgressMessageDefinition{platform::ProgressMessageId::ZipExtracting,
							  "zip-extracting", "ZIP archive",
							  "Extracting ZIP archive."},
	ProgressMessageDefinition{platform::ProgressMessageId::ZipExtractCompleted,
							  "zip-extract-completed", "ZIP archive",
							  "ZIP archive extraction completed."},
	ProgressMessageDefinition{platform::ProgressMessageId::MediaWriteStarted,
							  "media-write-started", "Media write",
							  "Media write started."},
	ProgressMessageDefinition{platform::ProgressMessageId::MediaWriteCompleted,
							  "media-write-completed", "Media write",
							  "Media write completed."},
	ProgressMessageDefinition{platform::ProgressMessageId::PhotoImportStarted,
							  "photo-import-started", "Photo import",
							  "Photo import started."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::PhotoImportSourceStarted,
		"photo-import-photo-started", "Photo import",
		"Photo import source started."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::PhotoImportCommitting,
		"photo-import-committing", "Photo import",
		"Photo metadata commit started."},
	ProgressMessageDefinition{platform::ProgressMessageId::PhotoImportCompleted,
							  "photo-import-completed", "Photo import",
							  "Photo import completed."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::PendingPhotoStagingStarted,
		"pending-photo-staging-started", "Pending photo staging",
		"Pending photo staging started."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::PendingPhotoSourceStarted,
		"pending-photo-source-started", "Pending photo staging",
		"Pending photo source staging started."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::PendingPhotoStagingCompleted,
		"pending-photo-staging-completed", "Pending photo staging",
		"Pending photo staging completed."},
	ProgressMessageDefinition{platform::ProgressMessageId::JpegExportStarted,
							  "jpeg-export-started", "JPEG export",
							  "JPEG export started."},
	ProgressMessageDefinition{platform::ProgressMessageId::JpegExportDecoding,
							  "jpeg-export-decoding", "JPEG export",
							  "Decoding internal JPEG XL photo."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::JpegExportWritingTemporary,
		"jpeg-export-writing-temp", "JPEG export",
		"Writing temporary JPEG export."},
	ProgressMessageDefinition{platform::ProgressMessageId::JpegExportCopying,
							  "jpeg-export-copying", "JPEG export",
							  "Copying JPEG to selected destination."},
	ProgressMessageDefinition{platform::ProgressMessageId::JpegExportCompleted,
							  "jpeg-export-completed", "JPEG export",
							  "JPEG export completed."},
	ProgressMessageDefinition{platform::ProgressMessageId::BackupPreparing,
							  "backup-preparing", "Backup export",
							  "Preparing normal backup."},
	ProgressMessageDefinition{platform::ProgressMessageId::BackupCopying,
							  "backup-copying", "Backup export",
							  "Copying backup ZIP to destination."},
	ProgressMessageDefinition{platform::ProgressMessageId::BackupCompleted,
							  "backup-done", "Backup export",
							  "Normal backup export completed."},
	ProgressMessageDefinition{platform::ProgressMessageId::DiagnosticPreparing,
							  "diagnostic-preparing", "Diagnostic archive",
							  "Preparing diagnostic archive."},
	ProgressMessageDefinition{platform::ProgressMessageId::DiagnosticCompleted,
							  "diagnostic-done", "Diagnostic archive",
							  "Diagnostic archive export completed."},
	ProgressMessageDefinition{platform::ProgressMessageId::BackupImportStaging,
							  "backup-import-staging", "Backup import",
							  "Staging backup ZIP for import."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::BackupImportValidated,
		"backup-import-validated", "Backup import",
		"Backup ZIP staging validation completed."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::CatalogReplacementValidating,
		"catalog-replacement-validating", "Catalog replacement",
		"Validating staged catalog before replacement."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::CatalogReplacementRollbackCopy,
		"catalog-replacement-rollback-copy", "Catalog replacement",
		"Creating full-catalog rollback copy."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::CatalogReplacementParkingActive,
		"catalog-replacement-parking-active", "Catalog replacement",
		"Moving current active catalog aside."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::CatalogReplacementMovingStaged,
		"catalog-replacement-moving-staged", "Catalog replacement",
		"Moving staged catalog into the active catalog root."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::CatalogReplacementLoading,
		"catalog-replacement-loading", "Catalog replacement",
		"Loading replaced active catalog."},
	ProgressMessageDefinition{
		platform::ProgressMessageId::CatalogReplacementCompleted,
		"catalog-replacement-done", "Catalog replacement",
		"Catalog replacement completed."},
	ProgressMessageDefinition{platform::ProgressMessageId::FindLocalCopies,
							  "find-local-copies", "Catalog recovery",
							  "Looking for earlier catalogs on this device."},
	ProgressMessageDefinition{platform::ProgressMessageId::ReviewLocalCopy,
							  "review-local-copy", "Catalog recovery",
							  "Preparing a local catalog for review."},
};

constexpr bool complete_message_table() {
	for (std::size_t i = 0; i < static_message_table.size(); ++i)
		if (static_message_table[i].id != static_cast<MessageId>(i)
			|| static_message_table[i].context.empty()
			|| static_message_table[i].english.empty())
			return false;
	return true;
}
static_assert(
	complete_message_table(),
	"Each MessageId must have exactly one complete translation entry");
static_assert(
	presentation_message_table.size()
	== static_cast<std::size_t>(PresentationMessageIndex::StartupSourceSafeMode)
		   + 1U);
static_assert(
	template_message_table.size()
	== static_cast<std::size_t>(TemplateMessageIndex::ProgressNotCancellable)
		   + 1U);
static_assert(plural_message_table.size()
			  == static_cast<std::size_t>(PluralMessageIndex::SavedJpeg) + 1U);
static_assert(progress_message_definition_table.size()
			  == static_cast<std::size_t>(platform::ProgressMessageId::Count));

template<typename Message, std::size_t Size>
[[nodiscard]] std::span<const Message> as_span(
	const std::array<Message, Size>& messages) noexcept {
	return {messages.data(), messages.size()};
}
}	 // namespace

std::span<const StaticMessage> static_messages() noexcept {
	return as_span(static_message_table);
}

std::span<const PresentationMessage> presentation_messages() noexcept {
	return as_span(presentation_message_table);
}

std::span<const PresentationMessage> catalog_warning_messages() noexcept {
	return as_span(warning_message_table);
}

std::span<const PresentationMessage> template_messages() noexcept {
	return as_span(template_message_table);
}

std::span<const FormatterMessage> plural_messages() noexcept {
	return as_span(plural_message_table);
}

std::span<const ProgressMessageDefinition>
progress_message_definitions() noexcept {
	return as_span(progress_message_definition_table);
}

MessageId recovery_action_message(ui::RecoveryAction action) noexcept {
	for (const RecoveryActionMessage& message : recovery_action_messages)
		if (message.action == action)
			return message.message;
	return MessageId::RecoveryActionExit;
}

const StaticMessage& static_message(MessageId id) noexcept {
	const auto index = static_cast<std::size_t>(id);
	return index < static_message_table.size() ? static_message_table[index]
											   : static_message_table.front();
}

const StaticMessage& static_template_message(MessageId id) noexcept {
	return static_message(id);
}

const PresentationMessage& presentation_message(
	PresentationMessageIndex index) noexcept {
	return presentation_message_table[static_cast<std::size_t>(index)];
}

const PresentationMessage& template_message(
	TemplateMessageIndex index) noexcept {
	return template_message_table[static_cast<std::size_t>(index)];
}

const FormatterMessage& plural_message(PluralMessageIndex index) noexcept {
	return plural_message_table[static_cast<std::size_t>(index)];
}

PresentationMessageIndex presentation_message_index(
	domain::ItemStatus status) noexcept {
	switch (status) {
		case domain::ItemStatus::Draft:
			return PresentationMessageIndex::ItemStatusDraft;
		case domain::ItemStatus::Planned:
			return PresentationMessageIndex::ItemStatusPlanned;
		case domain::ItemStatus::Listed:
			return PresentationMessageIndex::ItemStatusListed;
		case domain::ItemStatus::Sold:
			return PresentationMessageIndex::ItemStatusSold;
		case domain::ItemStatus::Archived:
			return PresentationMessageIndex::ItemStatusArchived;
	}
	return PresentationMessageIndex::ItemStatusDraft;
}

PresentationMessageIndex presentation_message_index(
	domain::StorageLifecycleStatus status) noexcept {
	switch (status) {
		case domain::StorageLifecycleStatus::Active:
			return PresentationMessageIndex::StorageLifecycleActive;
		case domain::StorageLifecycleStatus::Archived:
			return PresentationMessageIndex::StorageLifecycleArchived;
	}
	return PresentationMessageIndex::StorageLifecycleActive;
}

PresentationMessageIndex presentation_message_index(
	catalog::PhotoPresenceState state) noexcept {
	switch (state) {
		case catalog::PhotoPresenceState::HasUsablePhotos:
			return PresentationMessageIndex::PhotoPresenceUsable;
		case catalog::PhotoPresenceState::NoPhotoRecords:
			return PresentationMessageIndex::PhotoPresenceNone;
		case catalog::PhotoPresenceState::OnlyBrokenPhotos:
			return PresentationMessageIndex::PhotoPresenceBroken;
		case catalog::PhotoPresenceState::MixedUsableAndBrokenPhotos:
			return PresentationMessageIndex::PhotoPresenceMixed;
	}
	return PresentationMessageIndex::PhotoPresenceNone;
}

PresentationMessageIndex presentation_message_index(
	catalog::SearchPhotoPresenceFilter filter) noexcept {
	switch (filter) {
		case catalog::SearchPhotoPresenceFilter::Any:
			return PresentationMessageIndex::PhotoFilterAny;
		case catalog::SearchPhotoPresenceFilter::HasPhotos:
			return PresentationMessageIndex::PhotoFilterHas;
		case catalog::SearchPhotoPresenceFilter::NoPhotos:
			return PresentationMessageIndex::PhotoFilterNone;
		case catalog::SearchPhotoPresenceFilter::BrokenPhotos:
			return PresentationMessageIndex::PhotoFilterBroken;
	}
	return PresentationMessageIndex::PhotoFilterAny;
}

PresentationMessageIndex presentation_message_index(
	ui::PendingPhotoStatus status) noexcept {
	switch (status) {
		case ui::PendingPhotoStatus::Selected:
			return PresentationMessageIndex::PendingPhotoSelected;
		case ui::PendingPhotoStatus::Staged:
			return PresentationMessageIndex::PendingPhotoStaged;
		case ui::PendingPhotoStatus::Failed:
			return PresentationMessageIndex::PendingPhotoFailed;
		case ui::PendingPhotoStatus::Cancelled:
			return PresentationMessageIndex::PendingPhotoCancelled;
		case ui::PendingPhotoStatus::Removed:
			return PresentationMessageIndex::PendingPhotoRemoved;
		case ui::PendingPhotoStatus::Consumed:
			return PresentationMessageIndex::PendingPhotoConsumed;
	}
	return PresentationMessageIndex::PendingPhotoSelected;
}

PresentationMessageIndex presentation_message_index(
	persistence::CatalogLoadStatus status) noexcept {
	switch (status) {
		case persistence::CatalogLoadStatus::Normal:
			return PresentationMessageIndex::CatalogLoadNormal;
		case persistence::CatalogLoadStatus::Degraded:
			return PresentationMessageIndex::CatalogLoadDegraded;
		case persistence::CatalogLoadStatus::Fatal:
			return PresentationMessageIndex::CatalogLoadFatal;
	}
	return PresentationMessageIndex::CatalogLoadFatal;
}

PresentationMessageIndex presentation_message_index(
	ui::CatalogSessionStartupSource source) noexcept {
	switch (source) {
		case ui::CatalogSessionStartupSource::ExistingCatalog:
			return PresentationMessageIndex::StartupSourceExisting;
		case ui::CatalogSessionStartupSource::InitializedEmptyCatalog:
			return PresentationMessageIndex::StartupSourceEmpty;
		case ui::CatalogSessionStartupSource::SeededDemoCatalog:
			return PresentationMessageIndex::StartupSourceDemo;
		case ui::CatalogSessionStartupSource::PathResolutionFailed:
			return PresentationMessageIndex::StartupSourcePathFailed;
		case ui::CatalogSessionStartupSource::InitializationFailed:
			return PresentationMessageIndex::StartupSourceInitializationFailed;
		case ui::CatalogSessionStartupSource::LoadFailed:
			return PresentationMessageIndex::StartupSourceLoadFailed;
		case ui::CatalogSessionStartupSource::StartupException:
			return PresentationMessageIndex::StartupSourceException;
		case ui::CatalogSessionStartupSource::StartupCrashSafeMode:
			return PresentationMessageIndex::StartupSourceSafeMode;
	}
	return PresentationMessageIndex::StartupSourceLoadFailed;
}
}	 // namespace shuba::localization::detail
