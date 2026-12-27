#include "Localization/MessageCatalog.hpp"

#include "UI/Session/CatalogSessionState.hpp"
#include "UI/Session/PhotoSessionTypes.hpp"

#include <array>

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

constexpr std::array static_message_table{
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
	StaticMessage{MessageId::GuideOpen, "guide.action.open", "Show guide"},
	StaticMessage{MessageId::GuideIndex, "guide.action.index", "All guides"},
	StaticMessage{MessageId::GuideClose, "guide.action.close", "Close guide"},
	StaticMessage{MessageId::GuideBack, "guide.action.previous",
				  "Previous step"},
	StaticMessage{MessageId::GuideDone, "guide.action.done", "Done"},
	StaticMessage{MessageId::GuideHere, "guide.here", "On this screen"},
	StaticMessage{MessageId::GuideSample, "guide.sample", "Example"},
	StaticMessage{MessageId::GuideBrowse, "guide.browse", "Choose a guide"},
	StaticMessage{MessageId::GuideDescription, "guide.description",
				  "Follow the highlights. Tap the step number to skip ahead. "
				  "Examples leave your catalog untouched."},
	StaticMessage{MessageId::GuideSampleItem, "guide.sample.item",
				  "Blue jacket"},
	StaticMessage{MessageId::GuideSampleCategory, "guide.sample.category",
				  "Clothing"},
	StaticMessage{MessageId::GuideSampleHome, "guide.sample.home", "Home"},
	StaticMessage{MessageId::GuideSampleStorage, "guide.sample.storage",
				  "Bedroom wardrobe"},
	StaticMessage{MessageId::GuideSampleType, "guide.sample.type", "Wardrobe"},
	StaticMessage{MessageId::GuideSampleLocation, "guide.sample.location",
				  "Top shelf, left side"},
	StaticMessage{MessageId::GuideSampleKey, "guide.sample.key", "Color"},
	StaticMessage{MessageId::GuideSampleBlue, "guide.sample.blue", "Blue"},
	StaticMessage{MessageId::GuideSampleNote, "guide.sample.note",
				  "Cotton, size M"},
	StaticMessage{MessageId::GuideSampleMarketplace, "guide.sample.market",
				  "Local listings"},
	StaticMessage{MessageId::GuideTopicOverview, "guide.topic.overview",
				  "Getting started"},
	StaticMessage{MessageId::GuideTitleWelcome, "guide.welcome.title",
				  "Welcome to Shuba"},
	StaticMessage{
		MessageId::GuideTextWelcome, "guide.welcome.body",
		"Track your things, where they are and what you sell. Tap Show me to "
		"find a control on your screen without pressing it."},
	StaticMessage{MessageId::GuideTitleFirstItem, "guide.first_item.title",
				  "Add your first item"},
	StaticMessage{MessageId::GuideTextFirstItem, "guide.first_item.body",
				  "Start here. A name and category are enough. You can add "
				  "photos, prices and a storage later."},
	StaticMessage{MessageId::GuideTitlePlaces, "guide.places.title",
				  "Remember where things are"},
	StaticMessage{MessageId::GuideTextPlaces, "guide.places.body",
				  "A storage can be a room, a shelf or a box. Put one inside "
				  "another to follow a path from room to shelf."},
	StaticMessage{MessageId::GuideTitleLookUp, "guide.look_up.title",
				  "Find something quickly"},
	StaticMessage{MessageId::GuideTextLookUp, "guide.look_up.body",
				  "Search the catalog by name or tag. Open Filters to narrow "
				  "the results by status, location or photos."},
	StaticMessage{MessageId::GuideTitlePrivate, "guide.private.title",
				  "Keep a copy"},
	StaticMessage{MessageId::GuideTextPrivate, "guide.private.body",
				  "Your catalog stays on this device. Open More to save a ZIP "
				  "backup somewhere safe, especially before changing phones."},
	StaticMessage{MessageId::GuideTitleAnytime, "guide.anytime.title",
				  "Help on every screen"},
	StaticMessage{
		MessageId::GuideTextAnytime, "guide.anytime.body",
		"Tap the question mark for help here, or choose All guides to walk "
		"through a task. Screens marked Example use sample data."},
	StaticMessage{MessageId::GuideTopicNewItem, "guide.topic.new_item",
				  "Add an item"},
	StaticMessage{MessageId::GuideTitleStartItem, "guide.start_item.title",
				  "Open Add"},
	StaticMessage{MessageId::GuideTextStartItem, "guide.start_item.body",
				  "Use the plus tab to create an item or a storage. Inside a "
				  "storage, Add item here fills in the location for you."},
	StaticMessage{MessageId::GuideTitleChooseItem, "guide.choose_item.title",
				  "Choose Add item"},
	StaticMessage{MessageId::GuideTextChooseItem, "guide.choose_item.body",
				  "Create a separate record for each thing you want to find, "
				  "photograph or sell."},
	StaticMessage{MessageId::GuideTitleItemName, "guide.item_name.title",
				  "Give it a name"},
	StaticMessage{MessageId::GuideTextItemName, "guide.item_name.body",
				  "Use a name you will remember, such as Blue jacket. An "
				  "asterisk marks each required field."},
	StaticMessage{MessageId::GuideTitleCategory, "guide.category.title",
				  "Choose a category"},
	StaticMessage{MessageId::GuideTextCategory, "guide.category.body",
				  "Type a category such as Clothing. When categories already "
				  "exist, you can pick one to keep spelling consistent."},
	StaticMessage{MessageId::GuideTitleOptionalPhotos,
				  "guide.optional_photos.title", "Add pictures if you like"},
	StaticMessage{MessageId::GuideTextOptionalPhotos,
				  "guide.optional_photos.body",
				  "Choose photos from your device. They stay with this draft "
				  "until you save. You can also add them later."},
	StaticMessage{MessageId::GuideTitleLocate, "guide.locate.title",
				  "Choose where it lives"},
	StaticMessage{MessageId::GuideTextLocate, "guide.locate.body",
				  "Choose a storage or leave the item unassigned. You can move "
				  "it later by editing this field."},
	StaticMessage{MessageId::GuideTitleStatus, "guide.status.title",
				  "Track its status"},
	StaticMessage{
		MessageId::GuideTextStatus, "guide.status.body",
		"Draft is fine to start. Choose Planned, Listed or Sold as the sale "
		"progresses. Archived hides the item from the usual list."},
	StaticMessage{MessageId::GuideTitleTags, "guide.tags.title",
				  "Add searchable details"},
	StaticMessage{
		MessageId::GuideTextTags, "guide.tags.body",
		"Add a row for each detail. Use a short key such as Color and a value "
		"such as Blue. Notes are useful for longer descriptions."},
	StaticMessage{MessageId::GuideTitleSaveItem, "guide.save_item.title",
				  "Save the record"},
	StaticMessage{MessageId::GuideTextSaveItem, "guide.save_item.body",
				  "Save keeps your changes. If a field needs attention, fix "
				  "the highlighted value and save again. Cancel lets you "
				  "review unsaved changes."},
	StaticMessage{MessageId::GuideTopicNewStorage, "guide.topic.new_storage",
				  "Set up a storage"},
	StaticMessage{MessageId::GuideTitleStartStorage,
				  "guide.start_storage.title", "Add a place"},
	StaticMessage{MessageId::GuideTextStartStorage, "guide.start_storage.body",
				  "Start with a broad location such as Home. Later you can put "
				  "a wardrobe or a box inside it."},
	StaticMessage{MessageId::GuideTitleChooseStorage,
				  "guide.choose_storage.title", "Choose Add storage"},
	StaticMessage{MessageId::GuideTextChooseStorage,
				  "guide.choose_storage.body",
				  "Use a storage for a place that holds items or other "
				  "storages. Use an item for an individual thing."},
	StaticMessage{MessageId::GuideTitleStorageName, "guide.storage_name.title",
				  "Name the place"},
	StaticMessage{MessageId::GuideTextStorageName, "guide.storage_name.body",
				  "Choose a name that will make sense in a path, such as "
				  "Bedroom wardrobe."},
	StaticMessage{MessageId::GuideTitleStorageType, "guide.storage_type.title",
				  "Describe the type"},
	StaticMessage{MessageId::GuideTextStorageType, "guide.storage_type.body",
				  "Enter a type such as Room, Shelf or Box. You can reuse a "
				  "type from your catalog."},
	StaticMessage{MessageId::GuideTitleParent, "guide.parent.title",
				  "Choose a parent"},
	StaticMessage{MessageId::GuideTextParent, "guide.parent.body",
				  "Leave Top level for an independent place. To put a box "
				  "inside a wardrobe, choose the wardrobe here."},
	StaticMessage{MessageId::GuideTitleStorageHint, "guide.storage_hint.title",
				  "Leave a location hint"},
	StaticMessage{MessageId::GuideTextStorageHint, "guide.storage_hint.body",
				  "Write a clue such as Top shelf, left side. Add a photo or "
				  "tags to make the place easier to recognize."},
	StaticMessage{MessageId::GuideTitleSaveStorage, "guide.save_storage.title",
				  "Save the storage"},
	StaticMessage{MessageId::GuideTextSaveStorage, "guide.save_storage.body",
				  "Open the saved storage to add items or make a smaller "
				  "storage inside it."},
	StaticMessage{MessageId::GuideTopicFind, "guide.topic.find",
				  "Search and filter"},
	StaticMessage{MessageId::GuideTitleSearch, "guide.search.title",
				  "Start with a few words"},
	StaticMessage{MessageId::GuideTextSearch, "guide.search.body",
				  "Type part of a name, category or tag. Matching items and "
				  "storages appear together. Clear the query with the cross."},
	StaticMessage{MessageId::GuideTitleSort, "guide.sort.title",
				  "Change the order"},
	StaticMessage{MessageId::GuideTextSort, "guide.sort.body",
				  "Sort by name or when records changed. Use Show more at the "
				  "end of a long list to see the next group."},
	StaticMessage{MessageId::GuideTitleOpenFilters, "guide.open_filters.title",
				  "Narrow the results"},
	StaticMessage{MessageId::GuideTextOpenFilters, "guide.open_filters.body",
				  "Filters work together with the search text. The count shows "
				  "how many results match your draft filters."},
	StaticMessage{MessageId::GuideTitleFilterCategories,
				  "guide.filter_categories.title", "Choose categories"},
	StaticMessage{MessageId::GuideTextFilterCategories,
				  "guide.filter_categories.body",
				  "Select one or more categories. For long lists, type in the "
				  "field above the choices to find one quickly."},
	StaticMessage{MessageId::GuideTitleFilterStatuses,
				  "guide.filter_statuses.title", "Pick a status"},
	StaticMessage{MessageId::GuideTextFilterStatuses,
				  "guide.filter_statuses.body",
				  "Select the stages you want to see. To find only archived "
				  "items, select Archived here."},
	StaticMessage{MessageId::GuideTitleFilterPlace, "guide.filter_place.title",
				  "Limit the location"},
	StaticMessage{MessageId::GuideTextFilterPlace, "guide.filter_place.body",
				  "Choose a storage, then decide whether to include its nested "
				  "storages. Unassigned finds items without a location."},
	StaticMessage{MessageId::GuideTitleFilterPhotos,
				  "guide.filter_photos.title", "Look for missing pictures"},
	StaticMessage{MessageId::GuideTextFilterPhotos, "guide.filter_photos.body",
				  "Use the photo choices to find records without photos or "
				  "with broken media."},
	StaticMessage{MessageId::GuideTitleApply, "guide.apply.title",
				  "Apply or start over"},
	StaticMessage{MessageId::GuideTextApply, "guide.apply.body",
				  "Apply shows the matches. Clear resets the choices. Close "
				  "the panel to leave the previous filters in place."},
	StaticMessage{MessageId::GuideTopicOrganize, "guide.topic.organize",
				  "Browse and move things"},
	StaticMessage{MessageId::GuideTitleOpenPlaces, "guide.open_places.title",
				  "Open Storages"},
	StaticMessage{
		MessageId::GuideTextOpenPlaces, "guide.open_places.body",
		"Find a place by name or explore from the top of your storage tree."},
	StaticMessage{MessageId::GuideTitleStorageFilters,
				  "guide.storage_filters.title", "Choose what to show"},
	StaticMessage{MessageId::GuideTextStorageFilters,
				  "guide.storage_filters.body",
				  "Top level shows the starting places. Include archived "
				  "brings hidden storages back into view."},
	StaticMessage{MessageId::GuideTitleStorageCard, "guide.storage_card.title",
				  "Look inside"},
	StaticMessage{MessageId::GuideTextStorageCard, "guide.storage_card.body",
				  "Open a storage to see its location, photos, nested places "
				  "and items. Back returns to the previous list."},
	StaticMessage{MessageId::GuideTitleAddHere, "guide.add_here.title",
				  "Add an item here"},
	StaticMessage{MessageId::GuideTextAddHere, "guide.add_here.body",
				  "The new item starts in this storage. You can still change "
				  "its location before saving."},
	StaticMessage{MessageId::GuideTitleNest, "guide.nest.title",
				  "Create a smaller place"},
	StaticMessage{MessageId::GuideTextNest, "guide.nest.body",
				  "For example, add a box inside this wardrobe. The current "
				  "storage becomes its parent."},
	StaticMessage{MessageId::GuideTitleScope, "guide.scope.title",
				  "Explore nested contents"},
	StaticMessage{MessageId::GuideTextScope, "guide.scope.body",
				  "Include nested to see items further down the tree. Turn it "
				  "off to see only the items directly inside this storage."},
	StaticMessage{MessageId::GuideTitleMovePlace, "guide.move_place.title",
				  "Move a storage"},
	StaticMessage{MessageId::GuideTextMovePlace, "guide.move_place.body",
				  "Edit the storage and change its parent. The items and "
				  "smaller storages inside move with it."},
	StaticMessage{MessageId::GuideTitleMoveItem, "guide.move_item.title",
				  "Move a single item"},
	StaticMessage{MessageId::GuideTextMoveItem, "guide.move_item.body",
				  "Open an item, choose Edit, then select another storage here "
				  "and save. Choose Unassigned to remove the link."},
	StaticMessage{MessageId::GuideTopicEdit, "guide.topic.edit",
				  "Edit a record and its tags"},
	StaticMessage{MessageId::GuideTitleSelectItem, "guide.select_item.title",
				  "Open a record"},
	StaticMessage{MessageId::GuideTextSelectItem, "guide.select_item.body",
				  "Tap an item in the results. Its detail screen brings "
				  "together the location, photos, prices, tags and notes."},
	StaticMessage{MessageId::GuideTitleFollowPlace, "guide.follow_place.title",
				  "Follow the storage path"},
	StaticMessage{MessageId::GuideTextFollowPlace, "guide.follow_place.body",
				  "Tap the location to see the storage and other items there. "
				  "Back returns to this record."},
	StaticMessage{MessageId::GuideTitleEditItem, "guide.edit_item.title",
				  "Edit the item"},
	StaticMessage{MessageId::GuideTextEditItem, "guide.edit_item.body",
				  "Open the editor to update the name, category, location, "
				  "status or other details."},
	StaticMessage{MessageId::GuideTitleEditTags, "guide.edit_tags.title",
				  "Add or remove a tag"},
	StaticMessage{MessageId::GuideTextEditTags, "guide.edit_tags.body",
				  "Add a key and a value in a new row. Reuse an existing key "
				  "for consistent searches. The cross removes that row."},
	StaticMessage{MessageId::GuideTitleNotes, "guide.notes.title",
				  "Write a note"},
	StaticMessage{MessageId::GuideTextNotes, "guide.notes.body",
				  "Use notes for details such as condition or repairs. Storage "
				  "records have notes and tags too."},
	StaticMessage{MessageId::GuideTitleDiscard, "guide.discard.title",
				  "Leave without saving"},
	StaticMessage{MessageId::GuideTextDiscard, "guide.discard.body",
				  "Cancel or Back asks what to do with unsaved edits. Keep "
				  "editing to return to the form, or discard the draft."},
	StaticMessage{MessageId::GuideTitleKeepEdits, "guide.keep_edits.title",
				  "Keep your changes"},
	StaticMessage{MessageId::GuideTextKeepEdits, "guide.keep_edits.body",
				  "Review any warning before saving again. Saved changes "
				  "appear in the catalog and searches."},
	StaticMessage{MessageId::GuideTopicPhotos, "guide.topic.photos",
				  "Manage photos"},
	StaticMessage{MessageId::GuideTitlePhotoPick, "guide.photo_pick.title",
				  "Choose photos"},
	StaticMessage{MessageId::GuideTextPhotoPick, "guide.photo_pick.body",
				  "Add photos to an item or storage with the system picker. "
				  "Select several at once if your photo provider allows it."},
	StaticMessage{MessageId::GuideTitlePhotoDraft, "guide.photo_draft.title",
				  "Review before saving"},
	StaticMessage{MessageId::GuideTextPhotoDraft, "guide.photo_draft.body",
				  "Browse the photos you added. Remove any you do not want. "
				  "New photos in a form join the catalog when you save."},
	StaticMessage{MessageId::GuideTitlePhotoStored, "guide.photo_stored.title",
				  "Add to a saved record"},
	StaticMessage{
		MessageId::GuideTextPhotoStored, "guide.photo_stored.body",
		"On a detail screen, Add photos imports directly into the catalog. "
		"Keep the screen open while the progress indicator is visible."},
	StaticMessage{MessageId::GuideTitlePhotoOpen, "guide.photo_open.title",
				  "Open a photo"},
	StaticMessage{MessageId::GuideTextPhotoOpen, "guide.photo_open.body",
				  "Tap a photo for a larger view. Use the arrows to switch "
				  "photos. Open an unavailable one to retry or remove it."},
	StaticMessage{MessageId::GuideTitlePhotoZoom, "guide.photo_zoom.title",
				  "Look closer"},
	StaticMessage{
		MessageId::GuideTextPhotoZoom, "guide.photo_zoom.body",
		"Pinch, double-tap or use the zoom buttons. Drag a zoomed photo to "
		"pan. Fit it back to the screen before swiping between photos."},
	StaticMessage{MessageId::GuideTitlePhotoRotate, "guide.photo_rotate.title",
				  "Rotate the view"},
	StaticMessage{MessageId::GuideTextPhotoRotate, "guide.photo_rotate.body",
				  "The rotate buttons change only this view. The catalog file "
				  "and exported JPEG keep their original orientation."},
	StaticMessage{MessageId::GuideTitlePhotoMain, "guide.photo_main.title",
				  "Pick a cover"},
	StaticMessage{MessageId::GuideTextPhotoMain, "guide.photo_main.body",
				  "On a different photo, choose Set as main to change the "
				  "preview used for this record."},
	StaticMessage{MessageId::GuideTitlePhotoExport, "guide.photo_export.title",
				  "Export a JPEG copy of a photo"},
	StaticMessage{
		MessageId::GuideTextPhotoExport, "guide.photo_export.body",
		"Choose Export photo as JPEG and pick a destination. The copy contains "
		"only the selected picture. Use a backup for the full catalog."},
	StaticMessage{MessageId::GuideTitlePhotoInfo, "guide.photo_info.title",
				  "Check file details"},
	StaticMessage{MessageId::GuideTextPhotoInfo, "guide.photo_info.body",
				  "Expand Photo details to see the linked record, dimensions, "
				  "stored size and source format when available."},
	StaticMessage{MessageId::GuideTitlePhotoDelete, "guide.photo_delete.title",
				  "Delete a photo"},
	StaticMessage{MessageId::GuideTextPhotoDelete, "guide.photo_delete.body",
				  "Delete asks for confirmation. Check that you have the right "
				  "photo. Deleting the catalog copy cannot be undone."},
	StaticMessage{MessageId::GuideTitlePhotoKeep, "guide.photo_keep.title",
				  "Change your mind"},
	StaticMessage{MessageId::GuideTextPhotoKeep, "guide.photo_keep.body",
				  "Choose Keep photo or use Back to cancel. A separate "
				  "original outside the catalog is unaffected."},
	StaticMessage{MessageId::GuideTopicSell, "guide.topic.sell",
				  "List an item and record a sale"},
	StaticMessage{MessageId::GuideTitleSaleStart, "guide.sale_start.title",
				  "Record a sale"},
	StaticMessage{MessageId::GuideTextSaleStart, "guide.sale_start.body",
				  "Use an existing item or fill in the same sections while "
				  "adding a new one."},
	StaticMessage{MessageId::GuideTitleListing, "guide.listing.title",
				  "Open the listing section"},
	StaticMessage{
		MessageId::GuideTextListing, "guide.listing.body",
		"Record the marketplace, link and notes here. Shuba keeps these "
		"details locally. Publish the listing on the marketplace yourself."},
	StaticMessage{MessageId::GuideTitleListingDate, "guide.listing_date.title",
				  "Enter a date"},
	StaticMessage{MessageId::GuideTextListingDate, "guide.listing_date.body",
				  "Use year, month and day in that order, for example "
				  "2026-03-15. If you do not know a date, leave it empty."},
	StaticMessage{MessageId::GuideTitleAsking, "guide.asking.title",
				  "Record the asking price"},
	StaticMessage{
		MessageId::GuideTextAsking, "guide.asking.body",
		"Enter the amount and its currency together. Use a comma or point for "
		"decimals. The asking price can differ from the final sale price."},
	StaticMessage{MessageId::GuideTitleMarkSold, "guide.mark_sold.title",
				  "Update the status"},
	StaticMessage{
		MessageId::GuideTextMarkSold, "guide.mark_sold.body",
		"Mark the item as listed once it is advertised. After the sale, change "
		"the status to Sold and record the actual amount below."},
	StaticMessage{MessageId::GuideTitleFinance, "guide.finance.title",
				  "Open finances"},
	StaticMessage{MessageId::GuideTextFinance, "guide.finance.body",
				  "Record how you acquired the item, its cost and any original "
				  "price you want to remember."},
	StaticMessage{MessageId::GuideTitleSalePrice, "guide.sale_price.title",
				  "Enter what you received"},
	StaticMessage{MessageId::GuideTextSalePrice, "guide.sale_price.body",
				  "Enter the actual sale price and total expenses. If there "
				  "were no expenses, enter zero with the same currency."},
	StaticMessage{MessageId::GuideTitleProfit, "guide.profit.title",
				  "Check profit"},
	StaticMessage{
		MessageId::GuideTextProfit, "guide.profit.body",
		"Profit is the sale price minus cost and expenses. All three amounts "
		"need the same currency. The asking price stays separate."},
	StaticMessage{MessageId::GuideTitleSaleSave, "guide.sale_save.title",
				  "Save the sale"},
	StaticMessage{MessageId::GuideTextSaleSave, "guide.sale_save.body",
				  "Save to update the record. The detail screen shows the "
				  "amounts and the calculated profit when available."},
	StaticMessage{MessageId::GuideTopicArchive, "guide.topic.archive",
				  "Archive and bring back"},
	StaticMessage{MessageId::GuideTitleArchiveItem, "guide.archive_item.title",
				  "Archive an item"},
	StaticMessage{
		MessageId::GuideTextArchiveItem, "guide.archive_item.body",
		"In the item editor, choose Archived and save. This hides the item "
		"from the usual list while keeping its details and photos."},
	StaticMessage{MessageId::GuideTitleArchiveStorage,
				  "guide.archive_storage.title", "Archive a storage"},
	StaticMessage{
		MessageId::GuideTextArchiveStorage, "guide.archive_storage.body",
		"Turn on Archived in the storage editor. Items and nested storages "
		"stay linked. Review any warning before confirming."},
	StaticMessage{MessageId::GuideTitleArchiveFilter,
				  "guide.archive_filter.title", "Find an archived item"},
	StaticMessage{
		MessageId::GuideTextArchiveFilter, "guide.archive_filter.body",
		"In Catalog filters, clear specific statuses to reveal Include "
		"archived, or select the Archived status alone. Then apply."},
	StaticMessage{MessageId::GuideTitleArchivePlace,
				  "guide.archive_place.title", "Find an archived place"},
	StaticMessage{
		MessageId::GuideTextArchivePlace, "guide.archive_place.body",
		"In Storages, turn on Include archived. Open the storage, edit it and "
		"turn off Archived to bring it back. Save the change."},
	StaticMessage{MessageId::GuideTitleArchiveRestore,
				  "guide.archive_restore.title", "Unarchive an item"},
	StaticMessage{
		MessageId::GuideTextArchiveRestore, "guide.archive_restore.body",
		"Open the archived item and edit its status. Choose an active status "
		"and save. Clear any archive-only filters to see it again."},
	StaticMessage{MessageId::GuideTopicBackup, "guide.topic.backup",
				  "Back up and restore"},
	StaticMessage{MessageId::GuideTitleBackupStart, "guide.backup_start.title",
				  "Open More"},
	StaticMessage{
		MessageId::GuideTextBackupStart, "guide.backup_start.body",
		"Shuba stores your catalog on this device. Make a separate backup "
		"before changing phones, clearing app data or uninstalling."},
	StaticMessage{MessageId::GuideTitleBackupOpen, "guide.backup_open.title",
				  "Open backup and recovery"},
	StaticMessage{MessageId::GuideTextBackupOpen, "guide.backup_open.body",
				  "Check the current catalog information and any warnings "
				  "before exporting or restoring."},
	StaticMessage{MessageId::GuideTitleBackupExport,
				  "guide.backup_export.title", "Save a ZIP backup"},
	StaticMessage{MessageId::GuideTextBackupExport, "guide.backup_export.body",
				  "Export a backup, pick a destination outside the app and "
				  "wait for confirmation. Keep this archive private because it "
				  "contains your records and photos."},
	StaticMessage{MessageId::GuideTitleBackupImport,
				  "guide.backup_import.title", "Restore from a ZIP backup"},
	StaticMessage{
		MessageId::GuideTextBackupImport, "guide.backup_import.body",
		"Save a copy of the current catalog first. Import opens a file picker. "
		"Shuba checks the selected ZIP before offering to replace anything."},
	StaticMessage{MessageId::GuideTitleBackupReview,
				  "guide.backup_review.title", "Check the contents"},
	StaticMessage{MessageId::GuideTextBackupReview, "guide.backup_review.body",
				  "Compare the catalog on this device with the backup. Check "
				  "items, storages and photo records. A dash means the current "
				  "catalog could not be opened."},
	StaticMessage{MessageId::GuideTitleBackupCancel,
				  "guide.backup_cancel.title", "Stop safely"},
	StaticMessage{MessageId::GuideTextBackupCancel, "guide.backup_cancel.body",
				  "Keep the current catalog or go back to close the review. "
				  "The original ZIP stays where you saved it."},
	StaticMessage{MessageId::GuideTitleBackupReplace,
				  "guide.backup_replace.title", "Confirm only when ready"},
	StaticMessage{
		MessageId::GuideTextBackupReplace, "guide.backup_replace.body",
		"Replace only when you are ready. The backup takes the place of the "
		"entire catalog. The two sets of records won’t merge."},
	StaticMessage{MessageId::GuideTopicRecovery, "guide.topic.recovery",
				  "Handle catalog warnings"},
	StaticMessage{MessageId::GuideTitleReviewIssue, "guide.review_issue.title",
				  "Review a warning"},
	StaticMessage{
		MessageId::GuideTextReviewIssue, "guide.review_issue.body",
		"Open the warning in Catalog to see what needs attention. When only "
		"some records load, you can still browse the accepted ones."},
	StaticMessage{MessageId::GuideTitleInspect, "guide.inspect.title",
				  "Read the report"},
	StaticMessage{
		MessageId::GuideTextInspect, "guide.inspect.body",
		"Open the report to see which records or files need attention. "
		"Technical details can help you investigate the problem."},
	StaticMessage{MessageId::GuideTitleDiagnostics, "guide.diagnostics.title",
				  "Keep diagnostic evidence"},
	StaticMessage{
		MessageId::GuideTextDiagnostics, "guide.diagnostics.body",
		"A diagnostic archive can contain private information. Store it "
		"securely. Use a normal backup when you need a restorable copy."},
	StaticMessage{MessageId::GuideTitleRetry, "guide.retry.title",
				  "Retry a normal launch"},
	StaticMessage{MessageId::GuideTextRetry, "guide.retry.body",
				  "If Shuba opens in safe mode after a startup problem, review "
				  "the warning. Retry normal launch when you are ready."},
	StaticMessage{MessageId::GuideTitleRecover, "guide.recover.title",
				  "Use a known good backup"},
	StaticMessage{
		MessageId::GuideTextRecover, "guide.recover.body",
		"If you need to restore, choose a trusted ZIP and check the preview. "
		"Only confirm replacement after protecting the current data."},
	StaticMessage{MessageId::GuideNext, "guide.action.next", "Next"},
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
	StaticMessage{MessageId::GuideTitleDraftMain, "guide.title.draft_main",
				  "Choose the cover before saving"},
	StaticMessage{
		MessageId::GuideTextDraftMain, "guide.text.draft_main",
		"With more than one photo, choose Make main under the one you want on "
		"the card. You can undo that choice before saving."},
	StaticMessage{MessageId::GuideTitleDraftRemove, "guide.title.draft_remove",
				  "Leave out one photo"},
	StaticMessage{MessageId::GuideTextDraftRemove, "guide.text.draft_remove",
				  "Remove takes this photo out of the draft. The original "
				  "stays on your device."},
	StaticMessage{MessageId::GuideTitleDraftClear, "guide.title.draft_clear",
				  "Start the selection over"},
	StaticMessage{MessageId::GuideTextDraftClear, "guide.text.draft_clear",
				  "Clear added photos asks you to confirm. It leaves saved "
				  "photos untouched. Use Back to keep the selection."},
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
	StaticMessage{MessageId::GuideTitleStartWithPhotos,
				  "guide.title.start_with_photos", "Start an item with photos"},
	StaticMessage{
		MessageId::GuideTextStartWithPhotos, "guide.text.start_with_photos",
		"If you already have pictures of one item, choose them first. Shuba "
		"opens a new item form so you can finish the record."},
	StaticMessage{MessageId::GuideTitleAddLocation, "guide.title.add_location",
				  "Set a starting location"},
	StaticMessage{MessageId::GuideTextAddLocation, "guide.text.add_location",
				  "Adding several things in the same place? Choose it here "
				  "once. New items and storages start there until you leave "
				  "Add. You can change the location in each form."},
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
	StaticMessage{MessageId::GuideTitlePhotoResult, "guide.title.photo_result",
				  "Check what’s ready"},
	StaticMessage{
		MessageId::GuideTextPhotoResult, "guide.text.photo_result",
		"This count is for the last selection. Check any files that couldn’t "
		"be read. Remove extra copies and pick another file if needed."},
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
	StaticMessage{MessageId::GuideTitleBackupRisk, "guide.backup_risk.title",
				  "Check warnings first"},
	StaticMessage{
		MessageId::GuideTextBackupRisk, "guide.backup_risk.body",
		"Check for an empty copy, missing files or skipped records. Accepting "
		"a warning only shows the Replace button. You can still go back."},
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
	StaticMessage{MessageId::GuideTopicLocal, "guide.topic.local",
				  "Recover an earlier catalog"},
	StaticMessage{MessageId::GuideTitleLocalOpen, "guide.local_open.title",
				  "Undo a restore"},
	StaticMessage{MessageId::GuideTextLocalOpen, "guide.local_open.body",
				  "Open Backup and recovery in More. Shuba may still have the "
				  "catalog you used before the restore."},
	StaticMessage{MessageId::GuideTitleLocalFind, "guide.local_find.title",
				  "Look on this device"},
	StaticMessage{MessageId::GuideTextLocalFind, "guide.local_find.body",
				  "Tap here to find copies Shuba kept before a restore. You "
				  "can also use it if the catalog won’t open."},
	StaticMessage{MessageId::GuideTitleLocalPick, "guide.local_pick.title",
				  "Choose a copy to check"},
	StaticMessage{
		MessageId::GuideTextLocalPick, "guide.local_pick.body",
		"Dated copies appear newest first. An interrupted restore may have no "
		"date. Tap a copy to check it without changing your catalog."},
	StaticMessage{MessageId::GuideTitleLocalReview, "guide.local_review.title",
				  "Compare the two catalogs"},
	StaticMessage{MessageId::GuideTextLocalReview, "guide.local_review.body",
				  "Check the date, item and photo counts, and any warnings. A "
				  "dash means the current catalog couldn’t be read."},
	StaticMessage{MessageId::GuideTitleLocalCancel, "guide.local_cancel.title",
				  "Go back to the copies"},
	StaticMessage{MessageId::GuideTextLocalCancel, "guide.local_cancel.body",
				  "Go back to compare another copy. To keep today’s changes as "
				  "well, exit the list and save a separate ZIP first."},
	StaticMessage{MessageId::GuideTitleLocalReplace,
				  "guide.local_replace.title", "Restore the entire copy"},
	StaticMessage{MessageId::GuideTextLocalReplace, "guide.local_replace.body",
				  "Confirm only after checking the copy. It replaces the whole "
				  "catalog. Changes from the two catalogs won’t be combined."},
	StaticMessage{MessageId::GuideTitleLocalEmpty, "guide.local_empty.title",
				  "If there’s no local copy"},
	StaticMessage{MessageId::GuideTextLocalEmpty, "guide.local_empty.body",
				  "Choose a ZIP saved earlier to review it first. Keep a ZIP "
				  "outside Shuba before clearing app data or changing phones."},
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
	StaticMessage{MessageId::GuideSteps, "guide.action.steps", "All steps"},
	StaticMessage{MessageId::GuideReturn, "guide.action.return",
				  "Return to the current step"},
	StaticMessage{MessageId::GuideCurrentStep, "guide.current_step",
				  "Current step"},
	StaticMessage{MessageId::GuideResume, "guide.resume", "Continue reading"},
	StaticMessage{MessageId::GuideSearch, "guide.search",
				  "Find a guide or step"},
	StaticMessage{MessageId::GuideSearchClear, "guide.search.clear",
				  "Clear guide search"},
	StaticMessage{MessageId::GuideSearchEmpty, "guide.search.empty",
				  "No matching steps"},
	StaticMessage{MessageId::GuideSearchHint, "guide.search.hint",
				  "Try a shorter phrase, like “photo” or “backup”."},
	StaticMessage{MessageId::GuideTitleContinueDraft,
				  "guide.continue_draft.title", "Return to the draft"},
	StaticMessage{MessageId::GuideTextContinueDraft,
				  "guide.continue_draft.body",
				  "Keep editing takes you back to your changes, including any "
				  "photos waiting to be saved. Back does the same here."},
	StaticMessage{MessageId::GuideTitleDiscardDraft,
				  "guide.discard_draft.title", "Discard unsaved changes"},
	StaticMessage{MessageId::GuideTextDiscardDraft, "guide.discard_draft.body",
				  "Discard changes closes the form and removes unsaved edits "
				  "and pending photos. It cannot undo changes already saved, "
				  "including deleted photos."},
	StaticMessage{MessageId::GuideTitleClearTags, "guide.clear_tags.title",
				  "Clear several tags"},
	StaticMessage{
		MessageId::GuideTextClearTags, "guide.clear_tags.body",
		"When a record has at least two tags, Clear all asks for confirmation. "
		"Use the remove button on a single row to leave the others alone."},
	StaticMessage{MessageId::GuideTitleKeepTags, "guide.keep_tags.title",
				  "Keep the tags"},
	StaticMessage{MessageId::GuideTextKeepTags, "guide.keep_tags.body",
				  "Keep tags or Back cancels the request. Clearing changes "
				  "only the draft until you save it."},
	StaticMessage{MessageId::GuideTitleKeepPending, "guide.keep_pending.title",
				  "Keep the selected photos"},
	StaticMessage{
		MessageId::GuideTextKeepPending, "guide.keep_pending.body",
		"Keep added photos returns to the selection. Clearing removes only "
		"unsaved photos from this draft. The originals stay on your device."},
	StaticMessage{MessageId::GuideTitleDeleteNow, "guide.delete_now.title",
				  "Check before deleting"},
	StaticMessage{
		MessageId::GuideTextDeleteNow, "guide.delete_now.body",
		"Confirm only if you want to delete this saved photo from the catalog "
		"now. Leaving the editor without saving will not bring it back."},
	StaticMessage{MessageId::GuideTitleRetryPhoto, "guide.retry_photo.title",
				  "Retry an unavailable photo"},
	StaticMessage{
		MessageId::GuideTextRetryPhoto, "guide.retry_photo.body",
		"Try again reloads the file. If it is still missing, look for the "
		"original or check a backup before removing the photo record."},
	StaticMessage{MessageId::GuideSampleSize, "guide.sample.size", "Size"},
	StaticMessage{MessageId::GuideTopicFix, "guide.topic.fix",
				  "Fix a form that won’t save"},
	StaticMessage{MessageId::GuideTitleMissingName, "guide.missing_name.title",
				  "Fill in a required name"},
	StaticMessage{
		MessageId::GuideTextMissingName, "guide.missing_name.body",
		"Give the item or storage a name. Spaces alone do not count. Check the "
		"fields marked with an asterisk before saving again."},
	StaticMessage{MessageId::GuideTitleMissingClass,
				  "guide.missing_class.title", "Enter the category or type"},
	StaticMessage{MessageId::GuideTextMissingClass, "guide.missing_class.body",
				  "An item needs a category. A storage needs a type. Type your "
				  "own label or choose a suggestion if you see one."},
	StaticMessage{MessageId::GuideTitleMissingTag, "guide.missing_tag.title",
				  "Give the tag a key"},
	StaticMessage{MessageId::GuideTextMissingTag, "guide.missing_tag.body",
				  "A value needs a key. For “Blue”, enter “Color” in the first "
				  "box. Remove the row if you don’t need it."},
	StaticMessage{MessageId::GuideTitleDateError, "guide.bad_date.title",
				  "Correct an invalid date"},
	StaticMessage{
		MessageId::GuideTextDateError, "guide.bad_date.body",
		"Use a real calendar date like 2026-02-28. Put the year first and "
		"include both hyphens. If the date is unknown, clear it."},
	StaticMessage{MessageId::GuideTitleCurrencyError, "guide.money_pair.title",
				  "Pair the amount and currency"},
	StaticMessage{
		MessageId::GuideTextCurrencyError, "guide.money_pair.body",
		"Enter a number on the left and its currency on the right, such as 85 "
		"and USD. Clear both boxes to leave a price unset."},
	StaticMessage{MessageId::GuideTitleAmountError, "guide.bad_amount.title",
				  "Check the number"},
	StaticMessage{MessageId::GuideTextAmountError, "guide.bad_amount.body",
				  "Use digits and one comma or point, like 12.50. Leave out "
				  "spaces and currency symbols. Check the amount and use at "
				  "most nine decimal places."},
	StaticMessage{MessageId::GuideTitleOptionalWarning,
				  "guide.optional_warning.title",
				  "Save without photos or storage"},
	StaticMessage{
		MessageId::GuideTextOptionalWarning, "guide.optional_warning.body",
		"A new item can be saved without a photo or a location. Add what’s "
		"missing now or tap Save anyway and edit the item later."},
	StaticMessage{MessageId::GuideTitleArchiveWarning,
				  "guide.archive_warning.title",
				  "Check a storage with contents"},
	StaticMessage{MessageId::GuideTextArchiveWarning,
				  "guide.archive_warning.body",
				  "Archiving keeps the items and nested storages linked. Turn "
				  "off Archived to leave this place active, or choose Save "
				  "anyway to archive it."},
	StaticMessage{MessageId::GuideTitleListingUrl, "guide.listing_url.title",
				  "Keep a link to the listing"},
	StaticMessage{
		MessageId::GuideTextListingUrl, "guide.listing_url.body",
		"Paste the listing address here. The link and marketplace are "
		"optional. Use the listing notes for details about the offer."},
	StaticMessage{MessageId::GuideTitleCost, "guide.cost.title",
				  "Enter what you paid"},
	StaticMessage{
		MessageId::GuideTextCost, "guide.cost.body",
		"Enter the acquisition cost and its currency. If the item was free, "
		"enter zero. A blank amount means you do not know the cost."},
	StaticMessage{MessageId::GuideTitleOriginalPrice,
				  "guide.original_price.title", "Keep the original price"},
	StaticMessage{
		MessageId::GuideTextOriginalPrice, "guide.original_price.body",
		"The original price is a reference, for example the price on a label "
		"before a discount. Profit uses your actual cost and expenses."},
	StaticMessage{MessageId::GuideTitleExpenses, "guide.expenses.title",
				  "Add up your expenses"},
	StaticMessage{MessageId::GuideTextExpenses, "guide.expenses.body",
				  "Enter one total for expenses such as shipping and fees. Use "
				  "the sale currency and exclude the acquisition cost. Enter "
				  "zero if there were no expenses."},
	StaticMessage{MessageId::GuideTitleAcquired, "guide.acquired.title",
				  "Record where and when"},
	StaticMessage{
		MessageId::GuideTextAcquired, "guide.acquired.body",
		"Use the source field for a shop, a gift or another origin. Enter the "
		"date you got the item here. It can differ from the listing date."},
	StaticMessage{MessageId::GuideSampleShop, "guide.sample.shop",
				  "Local shop"},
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
	StaticMessage{MessageId::GuideTopicWork, "guide.topic.work",
				  "Track or cancel a task"},
	StaticMessage{MessageId::GuideTitleWorkPhotos, "guide.work.photos.title",
				  "Follow a group of photos"},
	StaticMessage{
		MessageId::GuideTextWorkPhotos, "guide.work.photos.body",
		"The count shows which photo Shuba is working on. A large photo can "
		"take longer. Wait for the result to see which files were added."},
	StaticMessage{MessageId::GuideTitleWorkZip, "guide.work.zip.title",
				  "Watch the current step"},
	StaticMessage{MessageId::GuideTextWorkZip, "guide.work.zip.body",
				  "The bar follows the current step, like copying or checking "
				  "files. It can start again when the next step begins. Wait "
				  "for the final message before closing the app."},
	StaticMessage{MessageId::GuideTitleWorkStop, "guide.work.stop.title",
				  "Cancel a running task"},
	StaticMessage{MessageId::GuideTextWorkStop, "guide.work.stop.body",
				  "Tap Cancel when it appears. Shuba stops at a safe point. "
				  "Photos already saved in the catalog stay there. Check the "
				  "result before you retry."},
	StaticMessage{MessageId::GuideTitleWorkFinish, "guide.work.finish.title",
				  "Let the catalog finish saving"},
	StaticMessage{
		MessageId::GuideTextWorkFinish, "guide.work.finish.body",
		"While Shuba installs a catalog, Cancel is unavailable. Leave the app "
		"open. When saving finishes, check the records and any warnings."},
	StaticMessage{MessageId::StorageFilterTypes, "storage.filters.types",
				  "Storage types"},
	StaticMessage{MessageId::StorageFilterParent, "storage.filters.parent",
				  "Direct parent"},
	StaticMessage{MessageId::StorageFilterClearTypes,
				  "storage.filters.clear_types", "Clear type selection"},
	StaticMessage{MessageId::StorageFilterClearParent,
				  "storage.filters.clear_parent", "Show all levels"},
	StaticMessage{MessageId::GuideTopicStorageFind, "guide.topic.storage_find",
				  "Find and filter storages"},
	StaticMessage{MessageId::GuideTitlePlaceBridge, "guide.place_bridge.title",
				  "See every matching storage"},
	StaticMessage{
		MessageId::GuideTextPlaceBridge, "guide.place_bridge.body",
		"In Catalog, tap View all above the storage cards. The search, photo "
		"filter, archive choice and sort order follow you."},
	StaticMessage{MessageId::GuideTitlePlaceSearch, "guide.place_search.title",
				  "Search your places"},
	StaticMessage{MessageId::GuideTextPlaceSearch, "guide.place_search.body",
				  "Type a name, type, tag or location. A parent’s name can "
				  "also find the storages inside it."},
	StaticMessage{MessageId::GuideTitlePlaceFilters,
				  "guide.place_filters.title", "Narrow the list"},
	StaticMessage{MessageId::GuideTextPlaceFilters, "guide.place_filters.body",
				  "Open Filters. Your search stays in effect, and the number "
				  "at the top previews how many storages match."},
	StaticMessage{MessageId::GuideTitlePlaceTypes, "guide.place_types.title",
				  "Pick one or more types"},
	StaticMessage{
		MessageId::GuideTextPlaceTypes, "guide.place_types.body",
		"Choose the kinds of places to include. For example, select both boxes "
		"and shelves. Tap a selected type again to remove it."},
	StaticMessage{MessageId::GuideTitlePlaceParent, "guide.place_parent.title",
				  "Look one level inside"},
	StaticMessage{MessageId::GuideTextPlaceParent, "guide.place_parent.body",
				  "Pick a parent to see only its immediate children. Top level "
				  "shows places with no parent. Any searches every level."},
	StaticMessage{MessageId::GuideTitlePlacePhotos, "guide.place_photos.title",
				  "Check storage photos"},
	StaticMessage{MessageId::GuideTextPlacePhotos, "guide.place_photos.body",
				  "These choices check the photos of each storage. To find "
				  "items without photos, use the photo filter in Catalog."},
	StaticMessage{MessageId::GuideTitlePlaceArchive,
				  "guide.place_archive.title", "Include archived places"},
	StaticMessage{MessageId::GuideTextPlaceArchive, "guide.place_archive.body",
				  "Turn this on to see archived storages alongside active "
				  "ones. Opening an archived storage leaves it archived."},
	StaticMessage{MessageId::GuideTitlePlaceClear, "guide.place_clear.title",
				  "Clear the draft filters"},
	StaticMessage{MessageId::GuideTextPlaceClear, "guide.place_clear.body",
				  "Clear filters resets these choices. It keeps the search and "
				  "sorting. Use Back to keep the filters you had before."},
	StaticMessage{MessageId::GuideTitlePlaceApply, "guide.place_apply.title",
				  "Show the matches"},
	StaticMessage{MessageId::GuideTextPlaceApply, "guide.place_apply.body",
				  "Apply updates your storage list. Tap the × by a type, "
				  "parent or photo filter to clear just that choice."},
	StaticMessage{MessageId::GuideTitlePlaceOrder, "guide.place_order.title",
				  "Sort the storages"},
	StaticMessage{
		MessageId::GuideTextPlaceOrder, "guide.place_order.body",
		"Sort by name or by the time you last updated a storage. Open a "
		"storage and go back to return to the same part of the list."},
	StaticMessage{MessageId::GuideTitlePlaceReset, "guide.place_reset.title",
				  "When nothing matches"},
	StaticMessage{MessageId::GuideTextPlaceReset, "guide.place_reset.body",
				  "Reset search and filters clears both the query and the "
				  "filters. Your storages and sort order stay the same."},
	StaticMessage{MessageId::GuideTitleCatalogReset,
				  "guide.catalog_reset.title",
				  "Find your way back to all records"},
	StaticMessage{MessageId::GuideTextCatalogReset, "guide.catalog_reset.body",
				  "When a search has no matches, reset the search and filters "
				  "in one tap. The sort order stays the same."},
	StaticMessage{MessageId::GuideCompactIndex, "guide.action.compact_index",
				  "Topics"},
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
	StaticMessage{MessageId::GuideTitleFilterRemove,
				  "guide.filter_remove.title", "Remove one filter"},
	StaticMessage{
		MessageId::GuideTextFilterRemove, "guide.filter_remove.body",
		"Tap a filter with a × to remove it. The category button clears all "
		"selected categories. Your search and sort order stay the same."},
	StaticMessage{MessageId::GuideTitlePlaceRemove, "guide.place_remove.title",
				  "Widen your search"},
	StaticMessage{
		MessageId::GuideTextPlaceRemove, "guide.place_remove.body",
		"Tap a filter with a × to remove it. The type button clears all "
		"selected types. Other filters and your search stay in place."},
	StaticMessage{MessageId::GuideLocate, "guide.action.locate", "Show me"},
	StaticMessage{
		MessageId::GuideLocateHint, "guide.action.locate_hint",
		"Close the guide and highlight this control without pressing it."},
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
	StaticMessage{MessageId::GuideTopicSettings, "guide.topic.settings",
				  "Currency and JPEG quality"},
	StaticMessage{MessageId::GuideTitleSettingsOpen,
				  "guide.settings_open.title", "Set up this catalog"},
	StaticMessage{MessageId::GuideTextSettingsOpen, "guide.settings_open.body",
				  "Open Catalog settings in More. These choices travel with "
				  "your catalog when you restore it from a backup."},
	StaticMessage{MessageId::GuideTitleSettingsCurrency,
				  "guide.settings_currency.title",
				  "Choose a currency shortcut"},
	StaticMessage{MessageId::GuideTextSettingsCurrency,
				  "guide.settings_currency.body",
				  "Enter the label you use most, such as BYN or EUR. The "
				  "shortcut helps with new amounts. It never converts prices."},
	StaticMessage{MessageId::GuideTitleSettingsQuality,
				  "guide.settings_quality.title", "Adjust JPEG quality"},
	StaticMessage{
		MessageId::GuideTextSettingsQuality, "guide.settings_quality.body",
		"Type a whole number from 1 to 100 or tap a preset. Try 70 for smaller "
		"files or 90 for more detail. Stored photos stay intact."},
	StaticMessage{MessageId::GuideTitleSettingsReset,
				  "guide.settings_reset.title", "Return to the defaults"},
	StaticMessage{MessageId::GuideTextSettingsReset,
				  "guide.settings_reset.body",
				  "Use defaults puts BYN and 90 back in the form. You can "
				  "still change either value or leave without saving."},
	StaticMessage{MessageId::GuideTitleSettingsSave,
				  "guide.settings_save.title", "Save your choices"},
	StaticMessage{MessageId::GuideTextSettingsSave, "guide.settings_save.body",
				  "Save to use the new shortcut and JPEG quality. Cancel lets "
				  "you check unsaved changes before you leave."},
	StaticMessage{MessageId::GuideTitleSettingsShortcut,
				  "guide.settings_shortcut.title", "Fill in a currency"},
	StaticMessage{
		MessageId::GuideTextSettingsShortcut, "guide.settings_shortcut.body",
		"After entering an amount, tap + to use the suggested currency or type "
		"another label. The shortcut leaves existing currencies alone."},
	StaticMessage{MessageId::GuideTitleSettingsKeep,
				  "guide.settings_keep.title", "Keep editing settings"},
	StaticMessage{MessageId::GuideTextSettingsKeep, "guide.settings_keep.body",
				  "Tap Keep editing or press Back to check the settings you "
				  "entered. Nothing has been saved yet."},
	StaticMessage{MessageId::GuideTitleSettingsDiscard,
				  "guide.settings_discard.title", "Leave without saving"},
	StaticMessage{MessageId::GuideTextSettingsDiscard,
				  "guide.settings_discard.body",
				  "Discard changes returns to More. The catalog keeps the last "
				  "saved currency shortcut and JPEG quality."},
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
	StaticMessage{MessageId::GuideTitleAffected,
				  "guide.recovery.affected.title", "Open an affected record"},
	StaticMessage{
		MessageId::GuideTextAffected, "guide.recovery.affected.body",
		"Tap a name to open the item or storage. For a missing file, the album "
		"points to that photo. Back returns you to this report."},
	StaticMessage{MessageId::GuideTitleBrokenPlace,
				  "guide.recovery.location.title", "Repair a missing location"},
	StaticMessage{
		MessageId::GuideTextBrokenPlace, "guide.recovery.location.body",
		"On the record, tap Edit. Choose a different storage or clear the link "
		"and save. To break a loop, set one storage to Top level."},
	StaticMessage{MessageId::GuideTitleIssueDetails,
				  "guide.recovery.details.title", "Read skipped entries"},
	StaticMessage{MessageId::GuideTextIssueDetails,
				  "guide.recovery.details.body",
				  "Open technical details for IDs and line numbers. An "
				  "unreadable record has no link to open. Save a separate ZIP "
				  "before restoring an earlier catalog."},
	StaticMessage{MessageId::GuideTitleQuickJpeg,
				  "guide.photo.quick_export.title",
				  "Save a JPEG from the album"},
	StaticMessage{MessageId::GuideTextQuickJpeg,
				  "guide.photo.quick_export.body",
				  "Select a photo with the arrows and export it here. Choose a "
				  "folder in Android. The original stays in Shuba."},
	StaticMessage{MessageId::ShellOperationBusy, "shell.operation.busy",
				  "An operation is already in progress."},
	StaticMessage{MessageId::ShellOperationHeading, "shell.operation.heading",
				  "Operation in progress"},
	StaticMessage{MessageId::ShellOperationCancel, "shell.operation.cancel",
				  "Cancel operation"},
	StaticMessage{MessageId::ShellOperationFailed, "shell.operation.failed",
				  "Operation failed."},
};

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

static_assert(static_message_table.size()
			  == static_cast<std::size_t>(MessageId::Count));
constexpr bool messages_in_id_order() {
	for (std::size_t i = 0; i < static_message_table.size(); ++i)
		if (static_message_table[i].id != static_cast<MessageId>(i))
			return false;
	return true;
}
static_assert(messages_in_id_order(),
			  "Each static message must appear once, in MessageId order");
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
