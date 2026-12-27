#include "B02TestSupport.hpp"
#include "Localization/Facade.hpp"
#include "Platform/LinuxFakes.hpp"
#include "UI/AppShell/PhotoCoordinator.hpp"
#include "UI/CallbackLifetime.hpp"
#include "UI/Session/CatalogStartupSession.hpp"

#include <catch2/catch_test_macros.hpp>

#include <juce_events/juce_events.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {
using namespace std::chrono_literals;

class BlockingPoint final {
public:
	void enter_and_wait(shuba::platform::CancellationToken& cancellation) {
		std::unique_lock<std::mutex> lock{mutex};
		entered = true;
		condition.notify_all();
		while (!released && !cancellation.cancellation_requested())
			condition.wait_for(lock, 1ms);
	}

	void wait_until_entered() {
		std::unique_lock<std::mutex> lock{mutex};
		REQUIRE(condition.wait_for(lock, 5s, [this] { return entered; }));
	}

	void release() {
		const std::lock_guard<std::mutex> lock{mutex};
		released = true;
		condition.notify_all();
	}

private:
	std::mutex mutex;
	std::condition_variable condition;
	bool entered{};
	bool released{};
};

class DeferredPhotoSelectionService final
	: public shuba::platform::PhotoSelectionService {
public:
	[[nodiscard]] shuba::core::OperationResult request_photo_selection(
		const shuba::platform::PhotoSelectionRequest& request,
		shuba::platform::PhotoSelectionCompletion completion) override {
		last_request	   = request;
		completion_handler = std::move(completion);
		return shuba::core::OperationResult::success();
	}

	[[nodiscard]] bool has_pending_completion() const noexcept {
		return static_cast<bool>(completion_handler);
	}

	[[nodiscard]] const shuba::platform::PhotoSelectionRequest&
	last_photo_selection_request() const noexcept {
		return last_request;
	}

	void abandon_pending_completion() { completion_handler = {}; }
	[[nodiscard]] auto copy_pending_completion() const {
		return completion_handler;
	}

	void complete_with_cancellation() {
		REQUIRE(completion_handler);
		shuba::platform::PhotoSelectionCompletion completion =
			std::move(completion_handler);
		completion(shuba::platform::platform_value_user_cancelled<
				   std::vector<shuba::platform::ContentSourceDescriptor>>());
	}

	void complete_with_sources(
		std::vector<shuba::platform::ContentSourceDescriptor> sources) {
		REQUIRE(completion_handler);
		shuba::platform::PhotoSelectionCompletion completion =
			std::move(completion_handler);
		completion(shuba::platform::platform_value_success(std::move(sources)));
	}

private:
	shuba::platform::PhotoSelectionRequest last_request;
	shuba::platform::PhotoSelectionCompletion completion_handler;
};

class DeferredDocumentExportService final
	: public shuba::platform::DocumentExportService {
public:
	[[nodiscard]] shuba::core::OperationResult
	request_export_destination_selection(
		const shuba::platform::DocumentExportRequest& request,
		shuba::platform::DocumentExportDestinationCompletion completion)
		override {
		last_request	   = request;
		completion_handler = std::move(completion);
		return shuba::core::OperationResult::success();
	}

	[[nodiscard]] shuba::core::OperationResult copy_file_to_destination(
		const shuba::platform::DocumentCopyRequest& request,
		const shuba::platform::PlatformOperationContext& context,
		shuba::platform::ProgressSink& progress_sink,
		shuba::platform::CancellationToken& cancellation_token) override {
		(void)request;
		(void)context;
		(void)progress_sink;
		(void)cancellation_token;
		return shuba::core::OperationResult::success();
	}

	[[nodiscard]] bool has_pending_completion() const noexcept {
		return static_cast<bool>(completion_handler);
	}

	void complete_with_cancellation() {
		REQUIRE(completion_handler);
		shuba::platform::DocumentExportDestinationCompletion completion =
			std::move(completion_handler);
		completion(shuba::platform::platform_value_user_cancelled<
				   shuba::platform::DocumentDestinationDescriptor>());
	}

private:
	shuba::platform::DocumentExportRequest last_request;
	shuba::platform::DocumentExportDestinationCompletion completion_handler;
};

class TestFingerprintService final
	: public shuba::platform::SourceByteFingerprintService {
public:
	[[nodiscard]] shuba::platform::PlatformValueResult<
		shuba::platform::SourceByteFingerprint>
	fingerprint_source_bytes(
		const shuba::platform::SourceByteFingerprintRequest& request,
		const shuba::platform::PlatformOperationContext& context,
		shuba::platform::ProgressSink& progress_sink,
		shuba::platform::CancellationToken& cancellation_token) override {
		(void)request;
		(void)context;
		(void)progress_sink;
		(void)cancellation_token;
		return shuba::platform::platform_value_success(
			shuba::platform::SourceByteFingerprint{.source_md5 = "test"});
	}
};

class TestShellOperationWorkerServiceFactory final
	: public shuba::ui::ShellOperationWorkerServiceFactory {
public:
	[[nodiscard]] std::unique_ptr<shuba::platform::ContentStagingService>
	make_content_staging_service() const override {
		return std::make_unique<
			shuba::platform::LinuxFakeContentStagingService>();
	}

	[[nodiscard]]
	std::unique_ptr<shuba::platform::SourceByteFingerprintService>
	make_source_fingerprint_service() const override {
		return std::make_unique<TestFingerprintService>();
	}

	[[nodiscard]] std::unique_ptr<shuba::platform::SourceImageDecodeService>
	make_source_decode_service() const override {
		auto decoder = std::make_unique<
			shuba::platform::SyntheticSourceImageDecodeService>();
		decoder->set_decoded_pixels(
			{.width				 = 2,
			 .height			 = 1,
			 .format			 = shuba::platform::PixelFormat::Rgba8,
			 .bytes				 = {8, 16, 24, 255, 32, 40, 48, 255},
			 .source_description = "B29 picker fixture"});
		return decoder;
	}

	[[nodiscard]] std::unique_ptr<shuba::platform::InternalPhotoCodec>
	make_internal_photo_codec() const override {
		return std::make_unique<shuba::platform::MarkerInternalPhotoCodec>();
	}
};

class BlockingContentStagingService final
	: public shuba::platform::ContentStagingService {
public:
	explicit BlockingContentStagingService(
		std::shared_ptr<BlockingPoint> point_value)
		: point(std::move(point_value)) {}

	[[nodiscard]] shuba::platform::PlatformValueResult<
		shuba::platform::StagedContent>
	stage_content(const shuba::platform::ContentStagingRequest& request,
				  const shuba::platform::PlatformOperationContext&,
				  shuba::platform::ProgressSink&,
				  shuba::platform::CancellationToken& cancellation) override {
		point->enter_and_wait(cancellation);
		if (cancellation.cancellation_requested())
			return shuba::platform::platform_value_user_cancelled<
				shuba::platform::StagedContent>();
		return shuba::platform::platform_value_success(
			shuba::platform::StagedContent{
				.staged_path =
					request.target_directory / request.target_file_name,
				.display_name = "provider-photo.jpg",
				.byte_count	  = std::uint64_t{42}});
	}

private:
	std::shared_ptr<BlockingPoint> point;
};

class BlockingShellOperationWorkerServiceFactory final
	: public shuba::ui::ShellOperationWorkerServiceFactory {
public:
	explicit BlockingShellOperationWorkerServiceFactory(
		std::shared_ptr<BlockingPoint> point_value)
		: point(std::move(point_value)) {}

	[[nodiscard]] std::unique_ptr<shuba::platform::ContentStagingService>
	make_content_staging_service() const override {
		return std::make_unique<BlockingContentStagingService>(point);
	}

	[[nodiscard]]
	std::unique_ptr<shuba::platform::SourceByteFingerprintService>
	make_source_fingerprint_service() const override {
		return std::make_unique<TestFingerprintService>();
	}

	[[nodiscard]] std::unique_ptr<shuba::platform::SourceImageDecodeService>
	make_source_decode_service() const override {
		return std::make_unique<
			shuba::platform::SyntheticSourceImageDecodeService>();
	}

	[[nodiscard]] std::unique_ptr<shuba::platform::InternalPhotoCodec>
	make_internal_photo_codec() const override {
		return std::make_unique<shuba::platform::MarkerInternalPhotoCodec>();
	}

private:
	std::shared_ptr<BlockingPoint> point;
};

[[nodiscard]] shuba::core::StableIdentifier require_identifier(
	std::string value) {
	std::optional<shuba::core::StableIdentifier> identifier =
		shuba::core::StableIdentifier::try_create_file_safe(std::move(value));
	REQUIRE(identifier.has_value());
	return std::move(*identifier);
}

struct CoordinatorHarness final {
	shuba::ui::CatalogSessionState session;
	shuba::ui::RouteState route;
	shuba::ui::ItemFormState item_form;
	shuba::ui::StorageFormState storage_form;
	shuba::ui::FeedbackState feedback;
	shuba::ui::PhotoDisplayState photo_display;
	shuba::ui::ImagePreviewCache preview_cache;
	shuba::platform::ScriptedIdentifierSource identifiers;
	shuba::core::ManualClock clock{shuba::core::EpochMilliseconds{1000}};
	shuba::core::OperationGate operation_gate;
	TestShellOperationWorkerServiceFactory worker_service_factory;
	shuba::ui::OperationState shell_operation_state;
	shuba::ui::OperationRunner shell_operation_runner{
		shuba::ui::OperationRunner::Dependencies{
			.operation_gate			= operation_gate,
			.worker_service_factory = worker_service_factory,
			.progress				= {},
			.failure				= {}}};
	DeferredPhotoSelectionService photo_selection;
	DeferredDocumentExportService document_export;
	shuba::platform::LinuxFakeContentStagingService content_staging;
	TestFingerprintService fingerprinting;
	shuba::platform::SyntheticSourceImageDecodeService source_decoder;
	shuba::platform::MarkerJpegExportService jpeg_export;
	shuba::platform::MarkerInternalPhotoCodec internal_photo_codec;
	shuba::platform::ProgressCollector progress;
	shuba::platform::NeverCancelledToken cancellation;
	shuba::localization::Localization localization =
		shuba::localization::make_localization(
			shuba::localization::Language::English, {});
	std::uint32_t refresh_count{};

	[[nodiscard]] shuba::ui::PhotoCoordinator::Dependencies
	dependencies() {
		return shuba::ui::PhotoCoordinator::Dependencies{
			.session						   = session,
			.route							   = route,
			.item_form						   = item_form,
			.storage_form					   = storage_form,
			.feedback						   = feedback,
			.photo_display					   = photo_display,
			.preview_cache					   = preview_cache,
			.identifiers					   = identifiers,
			.clock							   = clock,
			.operation_gate					   = operation_gate,
			.photo_selection_service		   = photo_selection,
			.document_export_service		   = document_export,
			.content_staging_service		   = content_staging,
			.source_fingerprint_service		   = fingerprinting,
			.source_decode_service			   = source_decoder,
			.jpeg_export_service			   = jpeg_export,
			.internal_photo_codec			   = internal_photo_codec,
			.progress_events				   = progress,
			.cancellation_token				   = cancellation,
			.shell_operation_runner			   = shell_operation_runner,
			.shell_operation_state			   = shell_operation_state,
			.localization					   = localization,
			.invalidate_all_previews		   = {},
			.invalidate_internal_photo_preview = {},
			.invalidate_staged_photo_preview   = {},
			.refresh_all					   = [this] { ++refresh_count; },
			.begin_shell_operation			   = {},
			.complete_shell_operation		   = {}};
	}
};
}	 // namespace

TEST_CASE(
	"B29 ignores deferred photo-picker completion after coordinator "
	"destruction",
	"[b29][photo-coordinator][lifetime]") {
	CoordinatorHarness harness;
	{
		shuba::ui::PhotoCoordinator coordinator{harness.dependencies()};
		coordinator.request_add_photos(shuba::domain::PhotoOwner{
			.type = shuba::domain::PhotoOwnerType::Item,
			.id	  = require_identifier("owner-b29-picker")});
		REQUIRE(harness.photo_selection.has_pending_completion());
		REQUIRE(harness.feedback.photo_message
				== harness.localization.text(
					shuba::localization::MessageId::PhotosSelectImport));
	}

	const std::uint32_t refreshes_before_completion = harness.refresh_count;
	harness.photo_selection.complete_with_cancellation();
	REQUIRE(harness.refresh_count == refreshes_before_completion);
	REQUIRE(harness.feedback.photo_message
			== harness.localization.text(
				shuba::localization::MessageId::PhotosSelectImport));
}

TEST_CASE(
	"B29 ignores deferred JPEG-destination completion after coordinator "
	"destruction",
	"[b29][photo-coordinator][lifetime]") {
	CoordinatorHarness harness;
	const shuba::core::StableIdentifier photo_id =
		require_identifier("photo-b29-export");
	{
		shuba::ui::PhotoCoordinator coordinator{harness.dependencies()};
		coordinator.request_export_photo(photo_id);
		REQUIRE(harness.document_export.has_pending_completion());
	}

	const std::uint32_t refreshes_before_completion = harness.refresh_count;
	harness.document_export.complete_with_cancellation();
	REQUIRE(harness.refresh_count == refreshes_before_completion);
	REQUIRE(harness.feedback.photo_message.empty());
}

TEST_CASE("B29 callback lifetime invalidation suppresses deferred delivery",
		  "[b29][shell-operation][lifetime]") {
	const std::shared_ptr<shuba::ui::CallbackLifetimeToken> lifetime =
		std::make_shared<shuba::ui::CallbackLifetimeToken>();
	const std::weak_ptr<shuba::ui::CallbackLifetimeToken> weak_lifetime =
		lifetime;
	std::optional<shuba::ui::CallbackLifetimeLease> initial_lease =
		shuba::ui::CallbackLifetimeLease::try_acquire(weak_lifetime);
	REQUIRE(initial_lease.has_value());
	initial_lease.reset();

	lifetime->invalidate_and_wait();
	REQUIRE_FALSE(shuba::ui::CallbackLifetimeLease::try_acquire(weak_lifetime)
					  .has_value());
}

TEST_CASE(
	"B29 direct and pending picker routes use the canonical image request",
	"[b29][photo-coordinator][picker]") {
	CoordinatorHarness harness;
	shuba::ui::PhotoCoordinator coordinator{harness.dependencies()};
	const shuba::platform::PhotoSelectionRequest expected_request{
		.allow_multiple = true,
		.accepted_mime_types =
			shuba::platform::supported_source_image_picker_mime_types()};
	const shuba::domain::PhotoOwner owner{
		.type = shuba::domain::PhotoOwnerType::Item,
		.id	  = require_identifier("owner-b29-canonical-picker")};

	coordinator.request_add_photos(owner);
	REQUIRE(harness.photo_selection.last_photo_selection_request()
			== expected_request);
	harness.photo_selection.abandon_pending_completion();

	coordinator.request_add_pending_item_photos();
	REQUIRE(harness.photo_selection.last_photo_selection_request()
			== expected_request);
	harness.photo_selection.abandon_pending_completion();

	coordinator.request_add_pending_storage_photos();
	REQUIRE(harness.photo_selection.last_photo_selection_request()
			== expected_request);
	harness.photo_selection.abandon_pending_completion();
}

TEST_CASE("R13 picker completion submits shallow sources before worker staging",
		  "[r13][photo-coordinator][picker][responsiveness]") {
	juce::ScopedJuceInitialiser_GUI juce_initialiser;
	CoordinatorHarness harness;
	const std::filesystem::path staging_root =
		std::filesystem::temp_directory_path() / "shuba-r13-picker-boundary";
	harness.session.paths = shuba::platform::AppPrivatePaths{
		.app_private_root	 = staging_root,
		.active_catalog_root = staging_root / "active",
		.operation_tmp_root	 = staging_root / "operations",
		.staged_content_root = staging_root / "staged",
		.export_tmp_root	 = staging_root / "exports",
		.media_root			 = staging_root / "active" / "media"};
	std::shared_ptr<BlockingPoint> point = std::make_shared<BlockingPoint>();
	BlockingShellOperationWorkerServiceFactory factory{point};
	shuba::core::OperationGate gate;
	shuba::ui::OperationState operation_state;
	std::atomic_bool completed{};
	shuba::ui::OperationRunner runner{
		shuba::ui::OperationRunner::Dependencies{
			.operation_gate			= gate,
			.worker_service_factory = factory,
			.progress				= {},
			.failure				= {}}};
	shuba::ui::PhotoCoordinator coordinator{
		shuba::ui::PhotoCoordinator::Dependencies{
			.session						   = harness.session,
			.route							   = harness.route,
			.item_form						   = harness.item_form,
			.storage_form					   = harness.storage_form,
			.feedback						   = harness.feedback,
			.photo_display					   = harness.photo_display,
			.preview_cache					   = harness.preview_cache,
			.identifiers					   = harness.identifiers,
			.clock							   = harness.clock,
			.operation_gate					   = gate,
			.photo_selection_service		   = harness.photo_selection,
			.document_export_service		   = harness.document_export,
			.content_staging_service		   = harness.content_staging,
			.source_fingerprint_service		   = harness.fingerprinting,
			.source_decode_service			   = harness.source_decoder,
			.jpeg_export_service			   = harness.jpeg_export,
			.internal_photo_codec			   = harness.internal_photo_codec,
			.progress_events				   = harness.progress,
			.cancellation_token				   = harness.cancellation,
			.shell_operation_runner			   = runner,
			.shell_operation_state			   = operation_state,
			.localization					   = harness.localization,
			.invalidate_all_previews		   = {},
			.invalidate_internal_photo_preview = {},
			.invalidate_staged_photo_preview   = {},
			.refresh_all = [&harness] { ++harness.refresh_count; },
			.begin_shell_operation =
				[&](shuba::ui::ShellOperationJobType type,
					std::uint64_t generation) {
		operation_state.state	   = shuba::ui::ShellOperationState::Running;
		operation_state.job_type   = type;
		operation_state.generation = generation;
	},
			.complete_shell_operation = [&] {
		operation_state.state = shuba::ui::ShellOperationState::Idle;
		completed.store(true, std::memory_order_release);
	}}};

	coordinator.request_add_pending_item_photos();
	REQUIRE(harness.photo_selection.has_pending_completion());
	harness.photo_selection.complete_with_sources(
		{shuba::platform::make_opaque_content_source(
			"content://provider/images/42", "selected-photo")});
	REQUIRE(operation_state.active());
	CHECK(harness.feedback.photo_message.empty());
	point->wait_until_entered();
	std::atomic_bool sentinel{};
	REQUIRE(juce::MessageManager::callAsync(
		[&sentinel] { sentinel.store(true, std::memory_order_release); }));
	for (std::size_t attempt = 0U;
		 attempt < 1000U && !sentinel.load(std::memory_order_acquire);
		 ++attempt) {
		REQUIRE(juce::MessageManager::getInstance()->runDispatchLoopUntil(1));
	}
	REQUIRE(sentinel.load(std::memory_order_acquire));
	REQUIRE_FALSE(completed.load(std::memory_order_acquire));

	point->release();
	for (std::size_t attempt = 0U;
		 attempt < 1000U && !completed.load(std::memory_order_acquire);
		 ++attempt) {
		REQUIRE(juce::MessageManager::getInstance()->runDispatchLoopUntil(1));
	}
	REQUIRE(completed.load(std::memory_order_acquire));
	REQUIRE_FALSE(gate.is_busy());
}

TEST_CASE(
	"R13 item and storage picker paths publish staged results and restore idle",
	"[r13][photo-coordinator][picker][forms]") {
	juce::ScopedJuceInitialiser_GUI juce_initialiser;
	for (const bool item_target : {true, false}) {
		CoordinatorHarness harness;
		const std::filesystem::path root =
			std::filesystem::temp_directory_path()
			/ (item_target ? "shuba-r13-item-form" : "shuba-r13-storage-form");
		std::filesystem::create_directories(root / "source");
		const std::filesystem::path source = root / "source" / "photo.jpg";
		{
			std::ofstream output{source, std::ios::binary | std::ios::trunc};
			output << "r13-form-source";
		}
		harness.session.paths = shuba::platform::AppPrivatePaths{
			.app_private_root	 = root,
			.active_catalog_root = root / "active",
			.operation_tmp_root	 = root / "operations",
			.staged_content_root = root / "staged",
			.export_tmp_root	 = root / "exports",
			.media_root			 = root / "active" / "media"};
		shuba::ui::OperationState& operation_state =
			harness.shell_operation_state;
		std::atomic_bool completed{};
		std::atomic_uint32_t invalidation_count{};
		shuba::ui::PhotoCoordinator::Dependencies dependencies =
			harness.dependencies();
		std::vector<std::filesystem::path> invalidated;
		dependencies.invalidate_staged_photo_preview = [&](const auto& path) {
			invalidated.push_back(path);
		};
		dependencies.invalidate_all_previews = [&] {
			invalidation_count.fetch_add(1U, std::memory_order_acq_rel);
		};
		dependencies.begin_shell_operation =
			[&](shuba::ui::ShellOperationJobType type,
				std::uint64_t generation) {
			operation_state.state	 = shuba::ui::ShellOperationState::Running;
			operation_state.job_type = type;
			operation_state.generation = generation;
		};
		dependencies.complete_shell_operation = [&] {
			operation_state.state = shuba::ui::ShellOperationState::Idle;
			completed.store(true, std::memory_order_release);
		};
		shuba::ui::PhotoCoordinator coordinator{
			std::move(dependencies)};

		if (item_target)
			coordinator.request_add_pending_item_photos();
		else
			coordinator.request_add_pending_storage_photos();
		harness.photo_selection.complete_with_sources(
			{shuba::platform::make_local_file_source(source, "photo.jpg")});
		CHECK(harness.feedback.photo_message.empty());
		for (std::size_t attempt = 0U;
			 attempt < 1000U && !completed.load(std::memory_order_acquire);
			 ++attempt) {
			REQUIRE(
				juce::MessageManager::getInstance()->runDispatchLoopUntil(1));
		}
		REQUIRE(completed.load(std::memory_order_acquire));
		REQUIRE(operation_state.state == shuba::ui::ShellOperationState::Idle);
		const std::vector<shuba::ui::PendingPhotoSource>& pending =
			item_target ? harness.item_form.pending_photos
						: harness.storage_form.pending_photos;
		REQUIRE(pending.size() == 1U);
		REQUIRE(pending.front().ready_for_import());
		REQUIRE(harness.refresh_count >= 1U);
		REQUIRE(invalidation_count.load(std::memory_order_acquire) == 0U);
		REQUIRE_FALSE(harness.operation_gate.is_busy());
		REQUIRE(pending.front().staged_path);
		const auto copy = *pending.front().staged_path;
		if (item_target)
			coordinator.cleanup_item_pending_photos();
		else
			coordinator.cleanup_storage_pending_photos();
		CHECK(pending.empty());
		CHECK_FALSE(std::filesystem::exists(copy));
		CHECK(std::filesystem::exists(source));
		CHECK(invalidated == std::vector{copy});
		CHECK(invalidation_count.load(std::memory_order_acquire) == 0U);
		std::error_code ignored;
		std::filesystem::remove_all(root, ignored);
	}
}

TEST_CASE(
	"Direct import selects its new photo on both detail routes without "
	"evicting unrelated previews",
	"[b29][photo-coordinator][import][details]") {
	using namespace shuba;
	juce::ScopedJuceInitialiser_GUI gui;
	for (bool item : {true, false}) {
		CAPTURE(item);
		auto temp =
			test_support::b02::FakePathProvider::create_under_system_temp(
				"shuba-direct-import-" + juce::Uuid{}.toString().toStdString());
		CoordinatorHarness harness;
		platform::LinuxFakePathProvider paths{temp.root() / "session"};
		harness.session =
			ui::load_catalog_session({.path_provider = paths,
									  .identifiers	 = harness.identifiers,
									  .clock		 = harness.clock,
									  .debug_demo_seed_enabled = true});
		REQUIRE_FALSE(harness.session.fatal());
		const auto source = temp.root() / "new.jpg";
		std::ofstream{source, std::ios::binary} << "synthetic photo";
		const domain::PhotoOwner owner{
			.type = item ? domain::PhotoOwnerType::Item
						 : domain::PhotoOwnerType::Storage,
			.id	  = require_identifier(item ? "item-red-dress"
											: "storage-wardrobe")};
		auto& route		  = harness.route;
		route.destination = item ? ui::RootDestination::ItemDetail
								 : ui::RootDestination::StorageDetail;
		if (item)
			route.selected_item_id = owner.id;
		else
			route.selected_storage_id = owner.id;
		auto dependencies = harness.dependencies();
		std::size_t global_invalidations{};
		std::vector<core::StableIdentifier> invalidated;
		bool done{};
		dependencies.invalidate_all_previews = [&] { ++global_invalidations; };
		dependencies.invalidate_internal_photo_preview = [&](const auto& id) {
			invalidated.push_back(id);
		};
		auto& operation					   = harness.shell_operation_state;
		dependencies.begin_shell_operation = [&](auto type,
												 std::uint64_t generation) {
			operation.state		 = ui::ShellOperationState::Running;
			operation.job_type	 = type;
			operation.generation = generation;
		};
		dependencies.complete_shell_operation = [&] {
			operation.state = ui::ShellOperationState::Idle;
			done			= true;
		};
		ui::PhotoCoordinator coordinator{std::move(dependencies)};
		coordinator.request_add_photos(owner);
		harness.photo_selection.complete_with_sources(
			{platform::make_local_file_source(source, "new.jpg")});
		CHECK(harness.feedback.photo_message.empty());
		for (int i = 0; !done && i < 1000; ++i)
			REQUIRE(
				juce::MessageManager::getInstance()->runDispatchLoopUntil(1));
		REQUIRE(done);
		INFO(harness.feedback.photo_message);
		for (const auto& issue : harness.feedback.photo_diagnostics)
			UNSCOPED_INFO(issue.code << " " << issue.message);
		REQUIRE(route.selected_photo_id);
		const auto selected = *route.selected_photo_id;
		const auto* photo =
			catalog::find_photo_envelope(harness.session.repository, selected);
		REQUIRE(photo);
		CHECK(domain::owner_of(photo->record) == owner);
		CHECK(route.selected_photo_owner == owner);
		CHECK(global_invalidations == 0);
		invalidated.clear();
		// The worker never writes through the UI's session. While active, a
		// repeated action cannot queue a second edit or supersede the first.
		const auto finish = [&] {
			for (int i = 0; !done && i < 1000; ++i)
				REQUIRE(
					juce::MessageManager::getInstance()->runDispatchLoopUntil(
						1));
			REQUIRE(done);
			REQUIRE_FALSE(operation.active());
			REQUIRE_FALSE(harness.operation_gate.is_busy());
		};
		auto& display								   = harness.photo_display;
		display.displayed_photo_id					   = selected;
		display.viewer_transform_photo_id			   = selected;
		display.viewer_zoom							   = 2.0f;
		display.viewer_rotation_quarter_turns		   = 1;
		harness.item_form.photo_deck.staged_main_index = 1;
		done										   = false;
		coordinator.request_set_main_photo(selected);
		REQUIRE(operation.active());
		CHECK(operation.job_type == ui::ShellOperationJobType::PhotoSetMain);
		const auto generation = operation.generation;
		coordinator.request_set_main_photo(selected);
		CHECK(operation.generation == generation);
		finish();
		const auto* main =
			catalog::find_photo_envelope(harness.session.repository, selected);
		REQUIRE(main);
		CHECK(main->record.is_main);
		CHECK(display.displayed_photo_id == selected);
		CHECK(display.viewer_rotation_quarter_turns == 1);
		CHECK(display.viewer_zoom == 2.0f);
		CHECK(invalidated.empty());
		CHECK(harness.item_form.photo_deck.staged_main_index == 1);

		done = false;
		coordinator.confirm_delete_photo(selected);
		REQUIRE_FALSE(operation.active());
		REQUIRE(display.pending_delete_photo_id == selected);
		coordinator.confirm_delete_photo(selected);
		REQUIRE(operation.active());
		CHECK(operation.job_type == ui::ShellOperationJobType::PhotoDelete);
		REQUIRE(
			catalog::find_photo_envelope(harness.session.repository, selected));
		finish();
		CHECK(catalog::find_photo_envelope(harness.session.repository, selected)
			  == nullptr);
		CHECK(invalidated == std::vector{selected});
		CHECK(global_invalidations == 0);
		CHECK(route.selected_photo_owner == owner);
		CHECK(route.selected_photo_id != selected);
		CHECK_FALSE(harness.photo_display.pending_delete_photo_id);
	}
}

TEST_CASE(
	"A late photo selection never stages files for another draft or catalog",
	"[b29][photo-coordinator][picker]") {
	using namespace shuba;
	juce::ScopedJuceInitialiser_GUI gui;
	CoordinatorHarness harness;
	harness.route.destination		   = ui::RootDestination::ItemForm;
	harness.session.catalog_id		   = require_identifier("original");
	auto dependencies				   = harness.dependencies();
	std::size_t submissions			   = 0;
	dependencies.begin_shell_operation = [&](auto, auto) { ++submissions; };
	ui::PhotoCoordinator coordinator{std::move(dependencies)};
	coordinator.request_add_pending_item_photos();
	REQUIRE(harness.photo_selection.has_pending_completion());
	SECTION("returning to a new blank item in the same catalog") {
		harness.feedback.clear_photo();
		harness.item_form = {};
	}
	SECTION("another screen") {
		harness.route.destination = ui::RootDestination::StorageForm;
	}
	SECTION("an existing item replaced the draft") {
		harness.item_form.mode				= ui::FormMode::Edit;
		harness.item_form.draft.existing_id = require_identifier("other-item");
	}
	SECTION("the user is deciding whether to discard edits") {
		harness.route.reviewing_discard = true;
	}
	SECTION("a catalog switch") {
		harness.session.catalog_id = require_identifier("replacement");
	}
	SECTION("a save is already running") {
		harness.shell_operation_state.state = ui::ShellOperationState::Running;
	}
	harness.feedback.photo_message = "current feedback";
	harness.photo_selection.complete_with_sources(
		{platform::make_opaque_content_source("content://provider/photos/late",
											  "late.jpg")});
	CHECK(submissions == 0);
	CHECK(harness.feedback.photo_message == "current feedback");
	CHECK(harness.item_form.pending_photos.empty());
	CHECK(harness.refresh_count == 0);
}

TEST_CASE(
	"Photo picker results belong to a single visit and can complete only once",
	"[b29][photo-coordinator][picker]") {
	using namespace shuba;
	CoordinatorHarness harness;
	harness.route.destination = ui::RootDestination::StorageForm;
	const auto id			  = require_identifier("candidate");
	ui::PhotoCoordinator coordinator{harness.dependencies()};
	SECTION("late storage picker cannot overwrite another picker's feedback") {
		coordinator.request_add_pending_storage_photos();
		auto late = harness.photo_selection.copy_pending_completion();
		coordinator.request_add_pending_storage_photos();
		late(platform::platform_value_user_cancelled<
			 std::vector<platform::ContentSourceDescriptor>>());
		CHECK(harness.refresh_count == 0);
		CHECK(harness.feedback.photo_message
			  == harness.localization.text(
				  localization::MessageId::PhotosSelectPendingStorage));
		harness.photo_selection.complete_with_cancellation();
		CHECK(harness.refresh_count == 1);
	}
	SECTION("a second callback is ignored") {
		coordinator.request_add_pending_storage_photos();
		auto twice = harness.photo_selection.copy_pending_completion();
		harness.photo_selection.complete_with_cancellation();
		REQUIRE(harness.refresh_count == 1);
		harness.feedback.photo_message = "latest message";
		twice(platform::platform_value_user_cancelled<
			  std::vector<platform::ContentSourceDescriptor>>());
		CHECK(harness.refresh_count == 1);
		CHECK(harness.feedback.photo_message == "latest message");
	}
	SECTION("a changed item cannot receive a stale import message") {
		harness.route.destination	   = ui::RootDestination::ItemDetail;
		harness.route.selected_item_id = id;
		coordinator.request_add_photos(
			{.type = domain::PhotoOwnerType::Item, .id = id});
		harness.route.selected_item_id = require_identifier("different");
		harness.feedback.photo_message = "changed item";
		harness.photo_selection.complete_with_cancellation();
		CHECK(harness.refresh_count == 0);
		CHECK(harness.feedback.photo_message == "changed item");
	}
	SECTION("a photo switch invalidates an export destination") {
		harness.route.destination		= ui::RootDestination::PhotoViewer;
		harness.route.selected_photo_id = id;
		coordinator.request_export_photo(id);
		harness.route.selected_photo_id = require_identifier("different");
		harness.document_export.complete_with_cancellation();
		CHECK(harness.refresh_count == 0);
		CHECK(harness.feedback.photo_message.empty());
	}
	SECTION("a busy export does not open a destination picker") {
		harness.shell_operation_state.state = ui::ShellOperationState::Running;
		coordinator.request_export_photo(id);
		CHECK_FALSE(harness.document_export.has_pending_completion());
	}
	SECTION("an empty selection does not start a direct import") {
		coordinator.request_add_photos(
			{.type = domain::PhotoOwnerType::Storage, .id = id});
		harness.photo_selection.complete_with_sources({});
		CHECK(harness.feedback.photo_message
			  == harness.localization.text(
				  localization::MessageId::PhotosPendingNoneSelected));
		CHECK(harness.refresh_count == 1);
	}
	SECTION("a successful status without a selection is handled as a failure") {
		coordinator.request_add_pending_storage_photos();
		auto empty = harness.photo_selection.copy_pending_completion();
		empty({});
		CHECK(harness.feedback.photo_message
			  == harness.localization.text(
				  localization::MessageId::PhotosSelectionFailed));
		CHECK(harness.refresh_count == 1);
	}
}
