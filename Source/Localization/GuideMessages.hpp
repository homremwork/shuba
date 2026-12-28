#pragma once

#include "Localization/MessageCatalog.hpp"

namespace shuba::localization::detail {
inline constexpr StaticMessage guide_messages[]{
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
	StaticMessage{MessageId::GuideTitlePhotoResult, "guide.title.photo_result",
				  "Check what’s ready"},
	StaticMessage{
		MessageId::GuideTextPhotoResult, "guide.text.photo_result",
		"This count is for the last selection. Check any files that couldn’t "
		"be read. Remove extra copies and pick another file if needed."},
	StaticMessage{MessageId::GuideTitleBackupRisk, "guide.backup_risk.title",
				  "Check warnings first"},
	StaticMessage{
		MessageId::GuideTextBackupRisk, "guide.backup_risk.body",
		"Check for an empty copy, missing files or skipped records. Accepting "
		"a warning only shows the Replace button. You can still go back."},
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
};
}	 // namespace shuba::localization::detail
