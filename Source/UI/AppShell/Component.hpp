#pragma once

#include "Catalog/PhotoExport.hpp"
#include "Localization/Facade.hpp"
#include "Platform/AndroidPreviousExit.hpp"
#include "Platform/JuceAndroidServices.hpp"
#include "Platform/JuceHashing.hpp"
#include "Platform/JuceZipArchive.hpp"
#include "UI/AppShell/BackHandler.hpp"
#include "UI/AppShell/ChromeComponent.hpp"
#include "UI/AppShell/FormEditors.hpp"
#include "UI/AppShell/LifecycleHandler.hpp"
#include "UI/AppShell/OperationRunner.hpp"
#include "UI/AppShell/PhotoCoordinator.hpp"
#include "UI/AppShell/RouteCoordinator.hpp"
#include "UI/AppShell/ScreenRenderer.hpp"
#include "UI/AppShell/State.hpp"
#include "UI/CallbackLifetime.hpp"
#include "UI/Session/BackupRecoveryTypes.hpp"
#include "UI/Session/CatalogSessionState.hpp"
#include "UI/Session/EntityEditTypes.hpp"
#include "UI/Session/ImagePreviewSession.hpp"
#include "UI/Session/PhotoSessionTypes.hpp"
#include "UI/View/Primitives/OperationProgress.hpp"
#include "UI/View/Primitives/Theme.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <filesystem>
#include <memory>
#include <optional>
#include <string>

namespace shuba::ui {
class ContentComponent;
class GuideOverlay;
class PreviewScheduler;
class EditCoordinator;

class OperationWorkerServiceFactory final
	: public ShellOperationWorkerServiceFactory {
public:
	[[nodiscard]] std::unique_ptr<platform::ContentStagingService>
	make_content_staging_service() const override;
	[[nodiscard]] std::unique_ptr<platform::SourceByteFingerprintService>
	make_source_fingerprint_service() const override;
	[[nodiscard]] std::unique_ptr<platform::SourceImageDecodeService>
	make_source_decode_service() const override;
	[[nodiscard]] std::unique_ptr<platform::InternalPhotoCodec>
	make_internal_photo_codec() const override;
	[[nodiscard]] std::unique_ptr<platform::JpegExportService>
	make_jpeg_export_service() const override;
	[[nodiscard]] std::unique_ptr<platform::ZipArchiveService>
	make_zip_archive_service() const override;
	[[nodiscard]] std::unique_ptr<platform::DocumentExportService>
	make_document_export_service() const override;
};

class ShellIdentifierSource final : public core::IdentifierSource {
public:
	[[nodiscard]] core::StableIdentifier next_stable_identifier() override;
	[[nodiscard]] core::OperationIdentifier next_operation_identifier()
		override;

private:
	core::RandomIdentifierSource random_identifiers;
};

class ShellClock final : public core::Clock {
public:
	[[nodiscard]] core::EpochMilliseconds now() const override;
};

class Component final
	: public juce::Component
	, private juce::Timer
	, public BackHandler
	, public LifecycleHandler {
public:
	struct PlatformServices final {
		platform::InternalPhotoCodec& internal_photo_codec;
		platform::AppPrivatePathProvider& path_provider;
		platform::AndroidPreviousExitService& android_previous_exit_service;
		localization::Localization& localization;
		std::string app_version;
		std::string platform_name;
		bool debug_demo_seed_enabled{};
		platform::DocumentImportService* document_import{};
		platform::DocumentExportService* document_export{};
		platform::PhotoSelectionService* photo_selection{};
	};

	Component(CatalogSessionState session_state,
					  PlatformServices platform_services);
	~Component() override;

	void paint(juce::Graphics& graphics) override;
	void resized() override;
	[[nodiscard]] bool handle_system_back() override;
	void handle_application_suspended() override;
	void handle_application_resumed() override;

private:
	[[nodiscard]] ManagedPhotoDeckState* pending_photo_clear() noexcept;
	[[nodiscard]] bool photo_confirmation_pending() noexcept;
	[[nodiscard]] bool tag_clear_pending() const noexcept;
	void refresh_all();
	void clear_controlled_startup_attempt_marker();
	void show_guide(bool directory);
	void refresh_controls();
	void refresh_content();
	void select_root(RootDestination destination_value);
	void save_settings();
	void open_item_detail(core::StableIdentifier item_id);
	void open_storage_detail(core::StableIdentifier storage_id);
	void open_photo_viewer(
		const domain::PhotoOwner& owner,
		const std::optional<core::StableIdentifier>& requested_photo_id);
	void request_add_photos(const domain::PhotoOwner& owner);
	void request_add_pending_item_photos();
	void request_add_pending_storage_photos();
	void request_export_photo(const core::StableIdentifier& photo_id);
	void request_delete_photo_confirmation(
		const core::StableIdentifier& photo_id);
	void confirm_delete_photo(const core::StableIdentifier& photo_id);
	void cancel_delete_photo_confirmation();
	[[nodiscard]] std::optional<std::uint64_t> begin_backup_picker();
	[[nodiscard]] bool finish_backup_picker(std::uint64_t generation);
	void request_export_archive(bool diagnostic);
	void request_import_backup();
	void reset_catalog_navigation();
	void retry_normal_startup();
	void apply_backup_export_result(BackupExportSessionResult result,
									bool diagnostic_archive);
	void apply_backup_import_staging_result(
		BackupImportStagingSessionResult result);
	void confirm_staged_backup_import();
	void discard_staged_backup_import();
	void request_local_catalog(std::optional<std::size_t> index);
	void apply_local_catalog_list(catalog::LocalCatalogList list);
	void apply_local_catalog_review(std::size_t index,
									catalog::BackupImportStagingResult result);
	void apply_backup_import_replacement_result(
		BackupImportReplacementSessionResult result);
	void cleanup_item_pending_photos();
	void cleanup_storage_pending_photos();
	void remove_item_pending_photo(std::size_t pending_photo_index);
	void remove_storage_pending_photo(std::size_t pending_photo_index);
	void open_filters();
	void apply_catalog_filters();
	void close_catalog_filters();
	void reset_search();
	void show_catalog_storages();
	void release_catalog_search_focus();
	void schedule_catalog_search_focus_release();
	[[nodiscard]] juce::String catalog_draft_result_count_text() const;
	void request_internal_preview_async(core::StableIdentifier photo_id,
										ImagePreviewSize target_size,
										ImagePreviewRequestPriority priority);
	void request_staged_preview_async(PendingPhotoSource source,
									  ImagePreviewSize target_size,
									  ImagePreviewRequestPriority priority);
	void begin_shell_operation(ShellOperationJobType job_type,
							   std::uint64_t generation);
	void complete_shell_operation();
	void apply_shell_operation_failure(ShellOperationJobType job_type,
									   std::uint64_t generation,
									   std::string details);
	void request_shell_operation_cancellation();
	void apply_shell_operation_progress(std::uint64_t generation,
										OperationProgress update);
	void update_shell_operation_progress_surface();
	[[nodiscard]] std::optional<juce::String> preview_failure_message(
		const ImagePreviewRequestIdentity& identity) const;
	void request_photo_display_async(core::StableIdentifier photo_id);
	void invalidate_preview_failure(
		const ImagePreviewRequestIdentity& identity);
	void invalidate_all_previews();
	void invalidate_internal_photo_preview(
		const core::StableIdentifier& photo_id);
	void invalidate_staged_photo_preview(
		const std::filesystem::path& staged_path);
	bool content_refresh_pending{};
	void schedule_content_refresh();
	void preview_ready(ImagePreviewSize size);
	void timerCallback() override;

	Theme theme;
	CatalogSessionState session;
	RouteState route;
	ScreenScrollHistory scroll_history;
	CatalogFilterState catalog_filter_state;
	ItemFormState item_form;
	StorageFormState storage_form;
	FeedbackState feedback;
	BackupState backup;
	PhotoDisplayState photo_display;
	ImagePreviewCache preview_cache;
	std::unique_ptr<PreviewScheduler> preview_scheduler;
	std::unique_ptr<RouteCoordinator> route_coordinator;
	std::unique_ptr<EditCoordinator> edit_coordinator;
	ShellIdentifierSource edit_identifiers;
	ShellClock edit_clock;
	platform::AppPrivatePathProvider& path_provider;
	platform::AndroidPreviousExitService& android_previous_exit_service;
	localization::Localization& localization;
	std::string app_version;
	std::string platform_name;
	bool debug_demo_seed_enabled{};
	core::OperationGate ui_operation_gate;
	OperationWorkerServiceFactory shell_operation_worker_services;
	OperationState shell_operation;
	std::unique_ptr<OperationRunner> shell_operation_runner;
	platform::JuceAndroidPhotoSelectionService photo_selection_service;
	platform::JuceAndroidDocumentExportService android_document_export;
	platform::DocumentExportService& document_export_service;
	platform::JuceAndroidContentStagingService content_staging_service;
	platform::JuceMd5SourceByteFingerprintService source_fingerprint_service;
	platform::JuceAndroidSourceImageDecodeService source_decode_service;
	platform::JuceJpegExportService jpeg_export_service;
	platform::JuceZipArchiveService zip_archive_service;
	platform::JuceAndroidDocumentImportService android_document_import;
	platform::DocumentImportService& document_import_service;
	std::uint64_t next_document_generation{};
	std::shared_ptr<CallbackLifetimeToken> document_picker_callback_lifetime{
		std::make_shared<CallbackLifetimeToken>()};
	platform::InternalPhotoCodec& internal_photo_codec;
	platform::ProgressCollector progress_events;
	platform::NeverCancelledToken never_cancelled;
	std::unique_ptr<PhotoCoordinator> photo_coordinator;
	std::unique_ptr<ScreenRenderer> screen_renderer;
	std::unique_ptr<ChromeComponent> chrome;
	std::unique_ptr<ShellOperationProgressComponent> shell_operation_progress;
	juce::Viewport viewport;
	FormEditors editors;
	std::unique_ptr<ContentComponent> content;
	std::unique_ptr<GuideOverlay> guide;
	int scroll_before_guide{};
};
}	 // namespace shuba::ui
