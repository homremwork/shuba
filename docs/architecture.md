# Architecture

## Purpose and authority

Shuba is a local-first, single-device Android catalog for personal resale items. The design optimizes for understandable C++23 ownership, recoverable local data, and a small Android integration surface. The first-version operating envelope is approximately 500 items and 3,000 photos; it is a sizing assumption for design and acceptance, not a performance guarantee. The product does not provide cloud synchronization, shared catalogs, marketplace automation, image classification, advanced accounting, SQL storage, broad media-library access, or direct camera capture.

The supported implementation baseline is C++23 with JUCE for UI/platform integration, Glaze for persisted JSON data, and libjxl for internal image media. Add another dependency only when it materially avoids custom infrastructure, remains isolated behind a small interface, does not expand the product boundary, and does not materially complicate the Android build. If a future Unicode requirement cannot be served by JUCE, select one maintained UTF library behind the same narrow-boundary rule rather than embedding ad hoc conversion code. Linux host/headless testing is maintained for development confidence, but a desktop product or desktop-specific UI adaptation is not a goal; expand desktop support only when it remains demonstrably low-cost and does not distort Android ownership.

This document records durable constraints that are difficult to reconstruct from individual files. It does not replace code contracts. For a behavior change, consult the owning public header and its focused tests first:

| Area | Live authority |
| --- | --- |
| Domain records and validation | [`Source/Domain/Domain.hpp`](../Source/Domain/Domain.hpp:14) |
| Catalog projections and use cases | [`Source/Catalog`](../Source/Catalog) |
| File schema and persistence | [`Source/Persistence`](../Source/Persistence) |
| Platform interfaces and Android implementations | [`Source/Platform/PlatformServices.hpp`](../Source/Platform/PlatformServices.hpp:16) and [`Source/Platform/JuceAndroidServices.hpp`](../Source/Platform/JuceAndroidServices.hpp:7) |
| Startup and workflow state | [`Source/UI/Session`](../Source/UI/Session) |
| JUCE application shell and rendering | [`Source/UI/AppShell`](../Source/UI/AppShell) |
| English/Russian presentation | [`Source/Localization`](../Source/Localization) |

```mermaid
flowchart LR
    U[System picker or document provider] --> P[Platform adapters]
    P --> W[Worker owned staging and media work]
    W --> C[Catalog use cases]
    C --> S[App private catalog]
    S --> R[Repository projections]
    R --> Q[Search and UI sessions]
    Q --> V[JUCE shell]
    V --> U
    C --> B[Backup and recovery]
    B --> S
```

## Layering and ownership

- [`Source/Core`](../Source/Core) contains small value types, IDs, clocks, result/diagnostic types, and operation serialization. It must not acquire JUCE widget, Android, or catalog UI dependencies.
- [`Source/Domain`](../Source/Domain) defines business records and pure validation/derivation. It must not perform file, picker, codec, or UI work.
- [`Source/Persistence`](../Source/Persistence) owns the serialized schema, line-oriented load/write behavior, catalog-container layout, previous copies, and recovery artifacts. It must not contain UI policy.
- [`Source/Catalog`](../Source/Catalog) composes repository projections and application use cases for search, media import/export, backup, and catalog replacement. It depends on abstract platform services rather than Android/JUCE classes.
- [`Source/Platform`](../Source/Platform) defines abstract boundaries. Linux fakes support host tests; JUCE/Android classes implement the platform-facing services.
- [`Source/UI/Session`](../Source/UI/Session) converts user workflows into use-case requests and session state. Session code is intentionally JUCE-widget-free.
- [`Source/UI/View`](../Source/UI/View), [`Source/UI/Screens`](../Source/UI/Screens), and [`Source/UI/AppShell`](../Source/UI/AppShell) render read-only projections and route user intent. Widgets must not own persistence or business rules.
- [`Source/UI/AppShell/Component.hpp`](../Source/UI/AppShell/Component.hpp:61) is the persistent JUCE composition root. It owns shell state, platform service instances, route coordination, progress presentation, and teardown.

A feature should remain within its narrowest owning layer. Do not solve a persistence rule in a screen renderer, copy platform behavior into a use case, or make a worker read mutable editor/component state.

## Domain model

### Records and lifecycle

[`ItemRecord`](../Source/Domain/Domain.hpp:157) represents a resale item. It has a required display name and category, optional storage assignment, tags/notes, status, listing data, acquisition data, finance data, and timestamps. [`StorageRecord`](../Source/Domain/Domain.hpp:174) represents a physical or conceptual container; its visual type is data, not a hard-coded subtype, and it may have an optional parent storage.

Items use [`ItemStatus`](../Source/Domain/Domain.hpp:22): draft, planned, listed, sold, or archived. Storages use [`StorageLifecycleStatus`](../Source/Domain/Domain.hpp:34): active or archived. Archive is a business state: it retains metadata and media, remains visible to diagnostics/backup/explicit searches, and is not a substitute for unsafe deletion.

[`PhotoRecord`](../Source/Domain/Domain.hpp:197) is the canonical link from a photo to an item or storage. Do **not** add persisted owner-side photo ID lists; the repository derives ordered owner projections from photo records. A photo may be marked main and has an explicit sort order. Internal media identity derives from the stable photo ID.

Tags are lightweight key/value rows. UI-created blank keys are rejected. Existing blank keys can remain readable as compatibility data but do not generate tag-key hints; see [`validate_tag_for_ui_save()`](../Source/Domain/Domain.hpp:229) and [`validate_existing_tag_row()`](../Source/Domain/Domain.hpp:231).

[`MoneyAmount`](../Source/Domain/Domain.hpp:88) stores integer units, scale, and currency; use the parsing, normalization, rendering, and same-currency profit helpers rather than floating-point calculations.

### Derived state is not canonical state

[`CatalogRepositoryState`](../Source/Catalog/CatalogRepository.hpp:179) derives indexes, storage paths, parent/owner reference health, photo presence, default visibility, diagnostics, orphan-media observations, and search projections. UI and search consume those projections rather than reproducing relationship logic.

Broken references and missing media must remain diagnosable rather than silently repaired. A usable projection can be built from degraded data, but it must retain warning state and recovery information.

## Catalog persistence and recovery

### App-private layout

The path names are intentionally centralized in [`MetadataSchema.hpp`](../Source/Persistence/MetadataSchema.hpp:14), [`JsonlCatalog.hpp`](../Source/Persistence/JsonlCatalog.hpp:14), and [`CatalogStorage.hpp`](../Source/Persistence/CatalogStorage.hpp:16). The active catalog contains:

- `manifest.json` with catalog identity, layout, and feature declarations;
- `settings.json` with the small persisted settings scope;
- `data/items.jsonl`, `data/storages.jsonl`, and `data/photos.jsonl` as current-state entity tables;
- `media/photos` containing internal `.jxl` media;
- `recovery` reports and quarantined invalid JSONL lines; and
- `backup/previous-data-copies` for retained pre-write metadata copies.

The app-private container also separates the active catalog, full-catalog rollback copies, and operation temporary files through [`CatalogContainerLayout`](../Source/Persistence/CatalogStorage.hpp:30). Do not place canonical media in a public/shared directory.

### Schema compatibility

[`ManifestRecord`](../Source/Persistence/MetadataSchema.hpp:124) and [`SettingsRecord`](../Source/Persistence/MetadataSchema.hpp:144) are singleton JSON documents. Item, storage, and photo records use one JSON object per JSONL line. This allows tolerant loading and localized quarantine rather than all-or-nothing parsing.

The [settings session](../Source/UI/Session/CatalogSettingsSession.cpp) carries the validated catalog currency label and JPEG export quality into the app. A successful reload replaces both. The exporter uses this quality for new JPEGs. Editing checks the active catalog ID and original settings under the metadata gate, preserves raw extension fields on the settings object and within `jpegExport`, and compares the parsed temporary document with the requested values before replacement. Unchanged settings skip the write. [Settings tests](../tests/CatalogSettingsTests.cpp) cover stale edits and failed writes.

[`EntityEnvelope`](../Source/Persistence/MetadataSchema.hpp:84) preserves top-level unknown fields for item, storage, and photo records through a map of raw JSON values. This is a forward-compatibility boundary, not permission to partially reinterpret malformed known nested values. Preserve opaque unknown values on read/write; add a schema migration only when the project can define and test the conversion.

### Writes, loading, and fatal states

Startup and backup review [read each metadata file](../Source/Persistence/CatalogStorage.cpp) from a regular file under a physical catalog directory. The reader checks the length and end of the stream. An empty table is valid. An incomplete read or redirected path blocks normal loading.

[Photo media access](../Source/Catalog/PhotoMediaFiles.cpp) checks the catalog, media directory and file before reading or cleaning up a photo. Scans ignore symbolic links and report a degraded load. An import can create missing directories after restoring a catalog without media. If a location is blocked, the original paths remain untouched.

Metadata changes pass through [`commit_metadata_file()`](../Source/Persistence/CatalogStorage.hpp:105): validate serialized text, write a temporary sibling, retain a bounded previous copy when requested, atomically replace the canonical file, and report cleanup warnings. The default retention for individual metadata-copy groups is defined in [`default_previous_metadata_copy_retention`](../Source/Persistence/CatalogStorage.hpp:27).

[`load_catalog_jsonl()`](../Source/Persistence/JsonlCatalog.hpp:160) evaluates entity files line by line. Invalid lines produce diagnostics and [`QuarantineEntry`](../Source/Persistence/JsonlCatalog.hpp:76) data; a [`RecoveryReport`](../Source/Persistence/JsonlCatalog.hpp:123) records the outcome. The catalog load status is normal, degraded, or fatal via [`CatalogLoadStatus`](../Source/Persistence/JsonlCatalog.hpp:45):

- **Normal:** data loaded without material recovery warnings.
- **Degraded:** a usable catalog exists, but skipped records, broken references, missing media, or other warnings require visible recovery context.
- **Fatal:** normal editing must not continue. Preserve evidence, present safe recovery actions, and avoid overwriting uncertain state.

[Guarded startup](../Source/UI/Session/CatalogStartupSession.cpp) checks for an earlier crash before loading data. An unresolved marker opens safe mode. A retry or normal launch checks for an interrupted import before writing a fresh marker or cleaning temporary files. Previous exit records, startup reports, and parked catalogs are recovery evidence.

### Import replacement

[Backup staging](../Source/Catalog/BackupArchive.cpp) copies a selected archive into app-private storage and validates it. [Catalog replacement](../Source/Catalog/CatalogReplacement.cpp) requires explicit confirmation, with a separate acknowledgement for degraded imports. It checks the staging location and rejects links and special files. It reserves a new working directory and copies the current catalog into a fresh rollback directory. The default retention is one full rollback.

Replacement parks the active directory, moves the staged catalog into place, and validates the installed copy. If the process stops between those two moves, [startup recovery](../Source/Persistence/CatalogStorage.cpp) can move one unambiguous parked catalog back into an empty location. Existing metadata always takes precedence. Multiple candidates, links, or unexpected files block automatic restoration. Startup cleanup removes only empty replacement job directories and preserves the parked data. The [startup](../tests/B17CatalogSessionTests.cpp) and [replacement](../tests/B16CatalogReplacementTests.cpp) tests cover these boundaries.

[Local catalog recovery](../Source/Catalog/LocalCatalogCopies.cpp) lists saved full catalogs and interrupted replacement candidates. It scans only recognized directories and checks each selected source again on the worker. Reviewing a copy never moves the original. The worker copies catalog data into a new import workspace, skips runtime files and validates the result with the ZIP review rules. Cancellation releases the private review. Back returns to the page of candidates, including when normal startup failed.

The [review screen](../Source/UI/Screens/MaintenanceScreens.cpp) compares accepted record counts with the current catalog, shows skipped records and broken media, and pages technical details on demand. The same warning step protects a populated, damaged or unreadable catalog from accidental replacement by a copy with zero accepted records. This applies to both ZIP and local copies, even when the incoming catalog is valid. Acknowledging a warning preserves the scroll position and inserts a message where the warning button was. The final replacement button is separated from that location. The [shell tests](../tests/ShellIntegrationTests.cpp) exercise cancellation, changing catalogs, and returning to the earlier one.

The worker checks the reviewed catalog ID, record counts and warning summary again before replacing anything. A changed review expires without consuming confirmation. Reports, previous metadata copies and temporary files are removed from private ZIP extractions after validation. If any were omitted the review requires a warning acknowledgement, even when the remaining data is healthy. The original archive keeps all of its contents. An unusable rollback copy cannot evict older recovery copies during ordinary retention cleanup.

With explicit acknowledgement, a partial catalog with readable identity can use empty lists for missing tables and default settings for a missing or invalid settings file. The worker prepares these files in the incoming private tree after securing a rollback copy and before moving the current catalog. It preserves unreadable settings in `recovery/quarantine/settings.invalid.json` for diagnostic export. Safe-mode cleanup runs only after successful installation, while the operation gate is held. Ordinary startup never silently applies these repairs.

## Photos and long operations

### Media contract

[Content transfers](../Source/Platform/ContentTransfer.cpp) create staging files exclusively. A cancelled operation can only remove its own partial file. Positive source lengths must match the bytes read. A local export writes a separate file beside the requested destination and renames it after a successful close. Android document grants only cover the selected URI, so a provider write can leave a partial external document. Shuba checks write, flush and close errors before reporting success. The active catalog is independent of the export.

The platform checks each private directory before descending into it. If the photo directory is blocked, the catalog can still open its readable metadata. [Photo staging](../Source/Catalog/PhotoMediaFiles.cpp) verifies the exact destination and length of a new private copy. Draft previews, saves and cleanup check the path again. A link, a directory or a mismatched staging result never authorizes decoding or removing the original.

The system picker supplies source handles. Their content is staged into app-private temporary storage before durable import. [`PhotoImportUseCase`](../Source/Catalog/PhotoImport.hpp:72) owns the durable sequence: stage, fingerprint/warn, decode source, encode JPEG XL, write media, commit photo metadata, update derived state, and attempt cleanup on failure.

JPEG XL is the internal format declared by [`PhotoMediaFormat`](../Source/Domain/Domain.hpp:53). JPEG is the user-facing export format. Do not expose JPEG XL as the normal export choice. Duplicate source fingerprints create warnings but do not block import. Photo deletion commits metadata first and then cleans media with diagnostics; it does not rewrite owner records.

No persisted thumbnail files exist. Preview work uses bounded in-memory cached, scaled images and lazy scheduling. The current cache/scheduler boundary is [`ImagePreviewCache`](../Source/UI/Session/ImagePreviewSession.hpp:144) and [`PreviewScheduler`](../Source/UI/AppShell/PreviewScheduler.hpp:17). Introduce thumbnail files only after measured Android evidence shows that the in-memory policy is inadequate and a reviewed migration/backup impact is defined.

### Message-thread safety

A picker result belongs to one visit to a record, draft, viewer or recovery page. The shell checks the visit and catalog before accepting a reply, including cancellation or failure. A second reply or a late reply after leaving the page cannot change a different draft. Picker completions on the JUCE message thread capture only shallow source descriptors. Provider metadata lookup, stream opening, staging, hashing, decoding, encoding, archive work and document copy belong on the owned shell worker.

[`OperationRunner`](../Source/UI/AppShell/OperationRunner.hpp) reserves the worker from job acceptance until its result or failure callback returns. It resets cancellation before accepting a job so even an immediate Cancel reaches the worker. Only the worker posts progress, with at most one update waiting for delivery. Closing the shell stops and joins the worker, drops queued callbacks and allows an executing handler to finish safely.

The [progress panel](../Source/UI/View/Primitives/OperationProgress.cpp) updates in place to keep Android input responsive. [OperationPresentation](../Source/UI/View/OperationPresentation.cpp) translates each job and its current phase without exposing provider messages or paths. The worker preserves a batch's photo number across nested byte transfers, even when intermediate events are coalesced. The bar counts photos processed before the current one. For a transfer with a known size, the percentage refers to the current phase only. Other phases pulse while visible. Cancel disappears as soon as cancellation is requested and during installation of a replacement catalog.

[`OperationGate`](../Source/Core/OperationGate.hpp:1) and [`try_start_platform_operation()`](../Source/Platform/PlatformServices.hpp:329) enforce exclusive long-running operations. Preserve cancellation, progress, and safe cleanup semantics when adding another operation type.

## Backup, diagnostics, and search

A normal backup contains raw canonical catalog metadata and reachable internal media needed to restore the catalog. It excludes recovery/quarantine reports, previous copies, rollback copies, and temporary files. If the current catalog is degraded, normal backup preserves that raw damaged state with an explicit warning rather than silently rewriting only accepted records; a diagnostic archive is offered as a companion. A diagnostic archive is different: it preserves readable recovery evidence and includes readable orphan media, as made explicit by [`BackupArchiveKind`](../Source/Catalog/BackupArchive.hpp:23). Both are unencrypted ZIP archives and can contain sensitive local data; users must choose their destination deliberately.

[`build_search_index()`](../Source/Catalog/Search.hpp) builds an in-memory index from repository state. Search returns separate item and storage result groups and matches normalized text, tokens and substrings. Default browsing hides archived records. Explicit filters and diagnostics retain access to them.

Catalog and Storages each keep their own search text, draft and applied filters, sorting, page size and scroll position. Draft counts and displayed results share [matching logic](../Source/Catalog/Search.cpp). Counts skip scoring, formatting and sorting. Catalog can scope items to a storage and its descendants. Storages can instead match immediate children of a single parent, locations without a parent or all levels. Choosing a parent clears the top-level constraint and vice versa. A photo condition always applies to the records being searched.

Removing an applied filter immediately updates its list and resets that list to the first page. Status filters can be removed individually. Category and storage type selections are grouped to keep the list usable with many selections. Clearing an item's storage filter also resets the nested search preference for the next location.

ZIP imports accept single-volume, unencrypted classic ZIPs with UTF-8 paths, stored or DEFLATE data, and optional data descriptors. The platform reader checks local and central records, paths, non-overlapping data ranges, available space, exact sizes, and CRC-32 while streaming to the private review directory. It uses the zlib implementation already bundled with JUCE. These checks detect accidental damage. They do not authenticate the sender. ZIP64 and archives with more than 32 MiB of combined entry names are unsupported. Importing or exporting a ZIP uses a fresh operation directory and leaves the active catalog untouched until the user confirms a reviewed replacement.

## UI and platform boundary

The application starts in [`Source/Main.cpp`](../Source/Main.cpp:21), resolves user language, creates the app-private platform path provider, runs guarded catalog startup, and constructs [`Component`](../Source/UI/AppShell/Component.hpp:61). Root navigation includes catalog/search, storages, add, more/maintenance, and special detail/viewer routes. Detail and form workflows reuse session APIs; routing must not become a source of persistence truth.

[`Source/UI`](../Source/UI) and [`Assets`](../Assets) are the current visual authority. Improve UI through observed workflow feedback while preserving established information architecture and accessibility/safe-area invariants. Historical mockups, exploratory icon concepts, and exact prior geometry are not pixel-level design locks and are not required to continue UI work.

Fullscreen drawing is retained, but interactive content is constrained by all four reported safe-area insets through [`FullscreenSafeAreaInsets`](../Source/UI/View/SafeArea.hpp:8). Do not introduce device-specific navigation-bar height heuristics, poll Android settings, or disable fullscreen merely to compensate for layout bugs.

[`PlatformServices.hpp`](../Source/Platform/PlatformServices.hpp:16) is the contract between core/use-case code and the platform. Its permission model expects app-private storage and picker grants. Broad media-library and camera capabilities are deliberately unsupported by default. Keep Java/Kotlin restricted to unavoidable JUCE/Android glue; business decisions remain in C++.

### Catalog settings

[Catalog settings](../Source/UI/Screens/CatalogSettingsScreen.cpp) uses the same draft, discard review and keyboard visibility rules as the other forms. Selecting a preset or restoring defaults updates the draft. Only Save submits a worker operation. A failed write keeps the editors open. The saved currency is an explicit shortcut for an empty currency field next to an amount. The button checks both fields again when tapped to avoid overwriting a recent edit. No exchange rate, conversion or automatic change to an item is involved.

### Guided workflows

[`GuideBook`](../Source/UI/Guide/GuideBook.cpp) maps the current screen to a chapter and step. Only a successful startup that creates a new, empty catalog opens the tour automatically. Returning users, demo catalogs and recovery sessions keep their normal startup routes. This uses the existing startup result and adds no preferences to the catalog or its backups.

On forms, the most immediate decision takes priority. Help explains an open confirmation first, then the first field with a validation error, then any save warning. The same renderer draws real and example discard prompts. Back closes the overlay before it can cancel a confirmation or leave the form. Clearing multiple tags blocks Save and changes to those rows until the user chooses to clear or keep them.

The [guide directory](../Source/UI/Guide/GuideDirectory.cpp) searches only built-in localized topics, titles and instructions. It uses catalog text normalization with guide-specific word matching and keeps results in chapter order when scores tie. Choosing a result opens its exact step. The numbered outline centers the current step. Back clears a search, returns to the previous step from the directory, or closes the overlay. The last unfinished step lives in the overlay for the lifetime of the app shell. No query or progress is written to disk.

The overlay locates controls by [semantic identifiers](../Source/UI/View/GuideTarget.hpp). The highlighted area consumes touches, including taps over a destructive action. Closing with × or Back restores the original scroll position. **Show me** resolves the live control again, leaves it in view and attaches a temporary outline that ignores input. It never invokes a control. Removing or rebuilding the row also removes the outline.

When a control is unavailable, the [example renderer](../Source/UI/Guide/GuideExample.cpp) builds an isolated, in-memory catalog and takes a snapshot of the same screen components used by the app. It has no document pickers, storage paths to user data or operation callbacks. Only the current example image is retained, and closing the guide releases it.

## Localization

English is compiled fallback; Russian is the tracked production translation. Source-owned message definitions and typed progress definitions enumerate every live translatable identity through [`CatalogDefinition`](../Source/Localization/CatalogDefinition.hpp:1). [`Localization/shuba-ui.pot`](../Localization/shuba-ui.pot) must exactly match that enumeration, and [`Localization/ru.po`](../Localization/ru.po) must provide the exact Russian catalog.

Use [`Localization`](../Source/Localization/Facade.hpp:22) and its typed formatting APIs for UI presentation. Lower layers keep stable raw diagnostic/progress data; typed known progress messages are localized at the presentation boundary, while unknown events retain a technical fallback. Do not translate canonical tokens, filenames, MIME types, serialized values, user data, or arbitrary runtime diagnostics.

The public validation entry point is the [`shuba_validate_localization`](../CMakeLists.txt:329) CMake target. It compares source definitions, tracked POT/PO files, GNU gettext validation, placeholder contracts, and production parser acceptance before BinaryData generation. Generated Android/JUCE resource outputs are never localization authorities.

## Invariants for future work

1. Generated Android/JUCE files are outputs. Change [`Shuba.jucer`](../Shuba.jucer:3) or tracked source/tooling, then regenerate; do not patch generated files.
2. Temporary planning material is not a runtime, build, test, validation, packaging, or release input. Permanent decisions belong in this documentation or code-owned contracts.
3. Preserve app-private canonical data, staged external content, atomic metadata updates, and explicit catalog replacement confirmation.
4. Preserve the photo owner-record model, warning-only duplicate detection, JPEG XL internal/JPEG external policy, and no-thumbnail-files policy unless evidence justifies an explicit design change.
5. Keep long work off the JUCE message thread and retain exclusive-operation, cancellation, progress-coalescing, lifetime, and safe-startup safeguards.
6. Keep localization identity source-owned and validate the tracked catalogs through CMake.
7. Use focused tests to prove any change to data, recovery, platform, or UI invariants before broad manual acceptance.
