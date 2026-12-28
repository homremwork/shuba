#pragma once

#include "Catalog/LocalCatalogCopies.hpp"
#include "Catalog/PhotoExport.hpp"
#include "Core/Clock.hpp"
#include "Core/OperationGate.hpp"
#include "Platform/PlatformServices.hpp"
#include "UI/Session/BackupRecoveryTypes.hpp"
#include "UI/Session/CatalogSettingsSession.hpp"
#include "UI/Session/PhotoSessionTypes.hpp"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <variant>

namespace shuba::ui {
enum class ShellOperationJobType : std::uint8_t {
	PendingItemStaging,
	PendingStorageStaging,
	DirectImport,
	PhotoSetMain,
	PhotoDelete,
	ItemSaveWithPendingPhotos,
	StorageSaveWithPendingPhotos,
	JpegExport,
	BackupExport,
	DiagnosticArchiveExport,
	BackupImportStaging,
	BackupImportReplacement,
	DiscardBackupReview,
	FindLocalCopies,
	ReviewLocalCopy,
	SaveSettings,
};

enum class ShellOperationState : std::uint8_t {
	Idle,
	Running,
	CancellationRequested,
	Applying,
};

struct PhotoBatchPosition final {
	std::uint64_t current{};
	std::uint64_t total{};
	friend bool operator==(const PhotoBatchPosition&,
						   const PhotoBatchPosition&) = default;
};

struct OperationProgress final {
	platform::ProgressEvent event;
	std::optional<PhotoBatchPosition> photo;
};

struct OperationState final {
	ShellOperationState state{ShellOperationState::Idle};
	std::optional<ShellOperationJobType> job_type;
	std::optional<core::OperationIdentifier> operation_id;
	std::optional<OperationProgress> latest_progress;
	std::uint64_t generation{};

	[[nodiscard]] bool active() const noexcept;
	[[nodiscard]] bool can_cancel() const noexcept;
};

class ShellOperationWorkerServiceFactory {
public:
	ShellOperationWorkerServiceFactory() = default;
	ShellOperationWorkerServiceFactory(
		const ShellOperationWorkerServiceFactory&) = delete;
	ShellOperationWorkerServiceFactory& operator=(
		const ShellOperationWorkerServiceFactory&) = delete;
	ShellOperationWorkerServiceFactory(
		ShellOperationWorkerServiceFactory&&) noexcept = default;
	ShellOperationWorkerServiceFactory& operator=(
		ShellOperationWorkerServiceFactory&&) noexcept = default;
	virtual ~ShellOperationWorkerServiceFactory()	   = default;

	[[nodiscard]] virtual std::unique_ptr<platform::ContentStagingService>
	make_content_staging_service() const = 0;
	[[nodiscard]] virtual std::unique_ptr<
		platform::SourceByteFingerprintService>
	make_source_fingerprint_service() const = 0;
	[[nodiscard]] virtual std::unique_ptr<platform::SourceImageDecodeService>
	make_source_decode_service() const = 0;
	[[nodiscard]] virtual std::unique_ptr<platform::InternalPhotoCodec>
	make_internal_photo_codec() const = 0;
	[[nodiscard]] virtual std::unique_ptr<platform::JpegExportService>
	make_jpeg_export_service() const {
		return nullptr;
	}
	[[nodiscard]] virtual std::unique_ptr<platform::ZipArchiveService>
	make_zip_archive_service() const {
		return nullptr;
	}
	[[nodiscard]] virtual std::unique_ptr<platform::DocumentExportService>
	make_document_export_service() const {
		return nullptr;
	}
};

class OperationRunner final {
public:
	using Result = std::variant<
		PendingPhotoStagingResult, PhotoImportSessionResult, EntityEditResult,
		ItemSaveWithPendingPhotosResult, StorageSaveWithPendingPhotosResult,
		catalog::PhotoExportResult, BackupExportSessionResult,
		BackupImportStagingSessionResult, BackupImportReplacementSessionResult,
		core::OperationResult, catalog::LocalCatalogList,
		catalog::BackupImportStagingResult, CatalogSettingsResult>;
	struct CompletionResult final {
		ShellOperationJobType job_type{};
		std::uint64_t generation{};
		Result value;
	};
	using Completion = std::function<void(CompletionResult)>;
	using Failure =
		std::function<void(ShellOperationJobType, std::uint64_t, std::string)>;
	struct Submission final {
		bool accepted{};
		std::uint64_t generation{};
	};

	struct Dependencies final {
		core::OperationGate& operation_gate;
		const ShellOperationWorkerServiceFactory& worker_service_factory;
		std::function<void(std::uint64_t, OperationProgress)> progress;
		Failure failure;
	};

	explicit OperationRunner(Dependencies dependencies);
	~OperationRunner();

	OperationRunner(const OperationRunner&)			   = delete;
	OperationRunner& operator=(const OperationRunner&) = delete;
	OperationRunner(OperationRunner&&) noexcept		   = delete;
	OperationRunner& operator=(OperationRunner&&) noexcept =
		delete;

	[[nodiscard]] Submission submit_pending_staging(
		ShellOperationJobType job_type, PendingPhotoStagingRequest request,
		Completion completion);
	[[nodiscard]] Submission submit_direct_import(
		PhotoImportSessionRequest request, Completion completion);
	[[nodiscard]] Submission submit_item_save(
		ItemSaveWithPendingPhotosRequest request, Completion completion);
	[[nodiscard]] Submission submit_storage_save(
		StorageSaveWithPendingPhotosRequest request, Completion completion);
	[[nodiscard]] Submission submit_photo_edit(
		ShellOperationJobType type, const CatalogSessionState& session,
		core::StableIdentifier photo_id, Completion completion);
	[[nodiscard]] Submission submit_jpeg_export(
		catalog::PhotoExportRequest request, Completion completion);
	[[nodiscard]] Submission submit_settings(CatalogSettingsRequest request,
											 Completion completion);
	[[nodiscard]] Submission submit_backup_export(
		BackupExportSessionRequest request, bool diagnostic_archive,
		Completion completion);
	[[nodiscard]] Submission submit_backup_import_staging(
		BackupImportStagingSessionRequest request, Completion completion);
	[[nodiscard]] Submission submit_local_catalog(
		platform::AppPrivatePaths paths,
		std::optional<catalog::LocalCatalogCopy> selection,
		Completion completion);
	[[nodiscard]] Submission submit_discard_backup_review(
		platform::AppPrivatePaths paths, std::filesystem::path staged_root,
		Completion completion);
	[[nodiscard]] Submission submit_backup_import_replacement(
		BackupImportReplacementSessionRequest request, Completion completion);
	[[nodiscard]] bool active() const;
	void request_cancellation();
	void stop();

private:
	class Impl;
	std::shared_ptr<Impl> impl;
};
}	 // namespace shuba::ui
