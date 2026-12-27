#include "Localization/Facade.hpp"
#include "Platform/LinuxFakes.hpp"
#include "UI/AppShell/EditCoordinator.hpp"
#include "UI/AppShell/ScreenRenderer.hpp"
#include "UI/Session/CatalogStartupSession.hpp"
#include "UI/Session/EntityEditSession.hpp"

#include <catch2/catch_test_macros.hpp>

#include <juce_events/juce_events.h>

#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace {
using namespace std::chrono_literals;

class TemporaryDirectory final {
public:
	explicit TemporaryDirectory(std::string leaf_name)
		: path_value(std::filesystem::temp_directory_path()
					 / std::move(leaf_name)) {
		std::error_code ignored;
		std::filesystem::remove_all(path_value, ignored);
		std::filesystem::create_directories(path_value);
	}

	~TemporaryDirectory() {
		std::error_code ignored;
		std::filesystem::remove_all(path_value, ignored);
	}

	[[nodiscard]] const std::filesystem::path& path() const noexcept {
		return path_value;
	}

private:
	std::filesystem::path path_value;
};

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

class TestFingerprintService final
	: public shuba::platform::SourceByteFingerprintService {
public:
	[[nodiscard]] shuba::platform::PlatformValueResult<
		shuba::platform::SourceByteFingerprint>
	fingerprint_source_bytes(
		const shuba::platform::SourceByteFingerprintRequest&,
		const shuba::platform::PlatformOperationContext&,
		shuba::platform::ProgressSink&,
		shuba::platform::CancellationToken&) override {
		return shuba::platform::platform_value_success(
			shuba::platform::SourceByteFingerprint{.source_md5 =
													   "post-r14-ready-photo"});
	}
};

class BlockingDecodeService final
	: public shuba::platform::SourceImageDecodeService {
public:
	explicit BlockingDecodeService(std::shared_ptr<BlockingPoint> point_value)
		: point(std::move(point_value)) {}

	[[nodiscard]] shuba::platform::PlatformValueResult<
		shuba::platform::ImagePixels>
	decode_source_image(
		const shuba::platform::SourceImageDecodeRequest&,
		const shuba::platform::PlatformOperationContext&,
		shuba::platform::ProgressSink&,
		shuba::platform::CancellationToken& cancellation) override {
		point->enter_and_wait(cancellation);
		if (cancellation.cancellation_requested()) {
			return shuba::platform::platform_value_user_cancelled<
				shuba::platform::ImagePixels>();
		}
		return shuba::platform::platform_value_success(
			shuba::platform::ImagePixels{
				.width				= 2,
				.height				= 1,
				.format				= shuba::platform::PixelFormat::Rgba8,
				.bytes				= {8, 16, 24, 255, 32, 40, 48, 255},
				.source_description = "post-R14 synthetic source"});
	}

private:
	std::shared_ptr<BlockingPoint> point;
};

class TestWorkerServiceFactory final
	: public shuba::ui::ShellOperationWorkerServiceFactory {
public:
	explicit TestWorkerServiceFactory(
		std::shared_ptr<BlockingPoint> point_value)
		: point(std::move(point_value)) {}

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
		return std::make_unique<BlockingDecodeService>(point);
	}

	[[nodiscard]] std::unique_ptr<shuba::platform::InternalPhotoCodec>
	make_internal_photo_codec() const override {
		return std::make_unique<shuba::platform::MarkerInternalPhotoCodec>();
	}

private:
	std::shared_ptr<BlockingPoint> point;
};

[[nodiscard]] bool has_edit_diagnostic(
	const shuba::ui::FeedbackState& feedback, std::string_view code) {
	for (const shuba::ui::EntityEditDiagnostic& diagnostic :
		 feedback.edit_diagnostics) {
		if (diagnostic.code == code)
			return true;
	}
	return false;
}

[[nodiscard]] shuba::core::StableIdentifier require_identifier(
	std::string text) {
	std::optional<shuba::core::StableIdentifier> identifier =
		shuba::core::StableIdentifier::try_create_file_safe(std::move(text));
	REQUIRE(identifier.has_value());
	return *identifier;
}

void pump_messages_until(const std::function<bool()>& predicate) {
	juce::MessageManager* manager = juce::MessageManager::getInstance();
	for (std::size_t attempt = 0U; attempt < 1000U && !predicate(); ++attempt)
		REQUIRE(manager->runDispatchLoopUntil(1));
	REQUIRE(predicate());
}

class CoordinatorHarness final {
public:
	explicit CoordinatorHarness(std::string temporary_name)
		: temporary(std::move(temporary_name))
		, path_provider(temporary.path())
		, clock(shuba::core::EpochMilliseconds{1000})
		, localization(shuba::localization::make_localization(
			  shuba::localization::Language::English, {}))
		, blocking_point(std::make_shared<BlockingPoint>())
		, worker_factory(blocking_point)
		, runner(shuba::ui::OperationRunner::Dependencies{
			  .operation_gate		  = operation_gate,
			  .worker_service_factory = worker_factory,
			  .progress				  = {},
			  .failure				  = {}}) {
		identifiers.script_stable_identifier("post-r14-catalog");
		identifiers.script_operation_identifier("post-r14-catalog-init");
		session = shuba::ui::load_catalog_session(
			shuba::ui::CatalogSessionLoadRequest{
				.path_provider			 = path_provider,
				.identifiers			 = identifiers,
				.clock					 = clock,
				.debug_demo_seed_enabled = false});
		REQUIRE(session.ready_for_browsing());

		coordinator = std::make_unique<shuba::ui::EditCoordinator>(
			shuba::ui::EditCoordinator::Dependencies{
				.session						= session,
				.route							= route,
				.item_form						= item_form,
				.storage_form					= storage_form,
				.feedback						= feedback,
				.identifiers					= identifiers,
				.clock							= clock,
				.operation_gate					= operation_gate,
				.content_staging_service		= staging_service,
				.source_fingerprint_service		= fingerprint_service,
				.source_decode_service			= decode_service,
				.internal_photo_codec			= photo_codec,
				.shell_operation_runner			= runner,
				.shell_operation_state			= operation_state,
				.localization					= localization,
				.editors						= editors,
				.cleanup_item_pending_photos	= {},
				.cleanup_storage_pending_photos = {},
				.invalidate_staged_photo_preview =
					[this](const std::filesystem::path& path) {
			invalidated.push_back(path);
		},
				.refresh_all	 = [this] { ++refresh_count; },
				.refresh_content = [this] { ++refresh_count; },
				.begin_shell_operation =
					[this](shuba::ui::ShellOperationJobType job_type,
						   std::uint64_t generation) {
			operation_state.state	 = shuba::ui::ShellOperationState::Running;
			operation_state.job_type = job_type;
			operation_state.generation = generation;
		},
				.complete_shell_operation = [this] {
			operation_state.state = shuba::ui::ShellOperationState::Idle;
			operation_state.job_type.reset();
			++completion_count;
		}});
	}

	~CoordinatorHarness() {
		coordinator.reset();
		runner.stop();
	}

	[[nodiscard]] shuba::core::StableIdentifier create_storage() {
		identifiers.script_stable_identifier("post-r14-storage");
		identifiers.script_operation_identifier("post-r14-storage-save");
		shuba::ui::EntityEditResult result = shuba::ui::save_storage_draft(
			shuba::ui::EntityEditRequest{.current_session	   = session,
										 .identifiers		   = identifiers,
										 .clock				   = clock,
										 .create_previous_copy = false},
			shuba::ui::StorageDraft{.display_name				  = "Shelf",
									.storage_type				  = "shelf",
									.archive_warning_acknowledged = true});
		REQUIRE(result.succeeded());
		REQUIRE(result.saved_record_id.has_value());
		session = std::move(result.session);
		return *result.saved_record_id;
	}

	void attach_ready_pending_photo() {
		const std::filesystem::path staged_path =
			session.paths->staged_content_root / "post-r14-ready.jpg";
		std::filesystem::create_directories(staged_path.parent_path());
		std::ofstream output{staged_path, std::ios::binary | std::ios::trunc};
		output << "post-r14-ready-source";
		output.close();
		item_form.pending_photos = {shuba::ui::PendingPhotoSource{
			.source_index  = 0U,
			.display_name  = "post-r14-ready.jpg",
			.byte_count	   = std::filesystem::file_size(staged_path),
			.status		   = shuba::ui::PendingPhotoStatus::Staged,
			.staged_source = shuba::platform::make_local_file_source(
				staged_path, "post-r14-ready.jpg"),
			.staged_path = staged_path,
			.source_md5	 = "post-r14-ready-photo"}};
	}

	void set_required_item_fields() {
		editors.item_name_editor.setText("Camera", juce::dontSendNotification);
		editors.item_category_editor.setText("Electronics",
											 juce::dontSendNotification);
	}

	TemporaryDirectory temporary;
	shuba::platform::LinuxFakePathProvider path_provider;
	shuba::platform::ScriptedIdentifierSource identifiers;
	shuba::core::ManualClock clock;
	shuba::localization::Localization localization;
	shuba::ui::CatalogSessionState session;
	shuba::ui::RouteState route;
	shuba::ui::ItemFormState item_form;
	shuba::ui::StorageFormState storage_form;
	shuba::ui::FeedbackState feedback;
	shuba::core::OperationGate operation_gate;
	shuba::platform::LinuxFakeContentStagingService staging_service;
	TestFingerprintService fingerprint_service;
	shuba::platform::SyntheticSourceImageDecodeService decode_service;
	shuba::platform::MarkerInternalPhotoCodec photo_codec;
	shuba::ui::OperationState operation_state;
	std::shared_ptr<BlockingPoint> blocking_point;
	TestWorkerServiceFactory worker_factory;
	shuba::ui::OperationRunner runner;
	shuba::ui::FormEditors editors;
	std::unique_ptr<shuba::ui::EditCoordinator> coordinator;
	std::uint32_t refresh_count{};
	std::uint32_t completion_count{};
	std::vector<std::filesystem::path> invalidated;
};
}	 // namespace

TEST_CASE("Post-R14 item detail exposes distinct edit and storage routes",
		  "[post-r14][item-detail][actions]") {
	const shuba::core::StableIdentifier item_id =
		require_identifier("post-r14-action-item");
	const shuba::core::StableIdentifier storage_id =
		require_identifier("post-r14-action-storage");
	const shuba::persistence::ItemEnvelope item{
		.record = shuba::domain::ItemRecord{.id			  = item_id,
											.display_name = "Camera",
											.category	  = "Electronics",
											.storage_id	  = storage_id}};
	const shuba::persistence::StorageEnvelope storage{
		.record =
			shuba::domain::StorageRecord{.id		   = storage_id,
										 .display_name = "Long Shelf Полка",
										 .storage_type = "shelf"}};
	shuba::catalog::CatalogRepositoryState repository;
	repository.storages.push_back(storage);
	repository.storage_index_by_id.emplace(storage_id.value(), 0U);
	const shuba::catalog::ItemProjection resolved_projection{
		.id						 = item_id,
		.storage_reference_state = shuba::domain::ReferenceState::Resolved,
		.storage_id				 = storage_id};

	SECTION("resolved assignment has one action per destination") {
		const std::vector<shuba::ui::ItemDetailAction> actions =
			shuba::ui::item_detail_actions(item, resolved_projection,
										   repository);
		REQUIRE(actions
				== std::vector<shuba::ui::ItemDetailAction>{
					shuba::ui::ItemDetailAction{
						.kind = shuba::ui::ItemDetailActionKind::EditItem,
						.destination_id = item_id},
					shuba::ui::ItemDetailAction{
						.kind = shuba::ui::ItemDetailActionKind::OpenStorage,
						.destination_id = storage_id}});
	}

	SECTION("broken assignment has no invalid open action") {
		shuba::catalog::ItemProjection projection = resolved_projection;
		projection.broken_storage_reference		  = true;
		const std::vector<shuba::ui::ItemDetailAction> actions =
			shuba::ui::item_detail_actions(item, projection, repository);
		REQUIRE(actions.size() == 1U);
		REQUIRE(actions.front().kind
				== shuba::ui::ItemDetailActionKind::EditItem);
	}

	SECTION("unassigned item has no open action") {
		shuba::persistence::ItemEnvelope unassigned = item;
		unassigned.record.storage_id.reset();
		const std::vector<shuba::ui::ItemDetailAction> actions =
			shuba::ui::item_detail_actions(
				unassigned, shuba::catalog::ItemProjection{.id = item_id},
				repository);
		REQUIRE(actions.size() == 1U);
		REQUIRE(actions.front().destination_id == item_id);
	}
}

TEST_CASE(
	"Invalid prices keep staged photos and reveal the problem before "
	"submission",
	"[edit-coordinator][finance]") {
	juce::ScopedJuceInitialiser_GUI juce_initialiser;
	CoordinatorHarness harness{"shuba-finance-staged"};
	harness.coordinator->open_new_item_form(harness.create_storage());
	harness.set_required_item_fields();
	harness.attach_ready_pending_photo();
	auto& editors = harness.editors;
	editors.listed_on.setText("2024-02-30", juce::dontSendNotification);
	editors.sale_price.amount.setText("45,50", juce::dontSendNotification);

	harness.coordinator->save_item_form();
	REQUIRE_FALSE(harness.operation_state.active());
	REQUIRE(harness.item_form.listing_expanded);
	REQUIRE(harness.item_form.finance_error
			== shuba::ui::ItemFinanceError{
				shuba::ui::ItemFinanceField::ListedOn,
				shuba::ui::ItemFinanceIssue::InvalidDate});
	REQUIRE(harness.session.repository.items.empty());
	editors.listed_on.setText("2024-02-29", juce::dontSendNotification);
	harness.coordinator->save_item_form();
	REQUIRE_FALSE(harness.operation_state.active());
	REQUIRE(harness.item_form.finance_expanded);
	REQUIRE(harness.item_form.finance_error
			== shuba::ui::ItemFinanceError{
				shuba::ui::ItemFinanceField::SalePrice,
				shuba::ui::ItemFinanceIssue::MissingCurrency});
	REQUIRE(harness.item_form.pending_photos.size() == 1U);
	REQUIRE(std::filesystem::exists(
		*harness.item_form.pending_photos.front().staged_path));
	REQUIRE_FALSE(harness.item_form.draft.listing.listed_on);
	REQUIRE(harness.session.repository.items.empty());

	editors.sale_price.currency.setText("EUR", juce::dontSendNotification);
	harness.coordinator->save_item_form();
	REQUIRE(harness.operation_state.active());
	harness.blocking_point->wait_until_entered();
	harness.blocking_point->release();
	pump_messages_until([&harness] { return harness.completion_count == 1U; });
	REQUIRE_FALSE(harness.item_form.finance_error);
	REQUIRE(harness.session.repository.items.size() == 1U);
	const auto& record = harness.session.repository.items.front().record;
	REQUIRE(record.listing.listed_on);
	CHECK(record.listing.listed_on->value == "2024-02-29");
	CHECK(record.finance.real_sale_price
		  == shuba::domain::parse_money_amount("45.5", "EUR").amount);

	harness.coordinator->open_existing_item_form(record.id);
	CHECK(editors.listed_on.getText() == "2024-02-29");
	CHECK(editors.sale_price.currency.getText() == "EUR");
	CHECK(editors.sale_price.amount.getText() == "45.5");
	harness.coordinator->open_new_item_form(std::nullopt);
	CHECK(editors.finance_fields() == shuba::ui::ItemFinanceFields{});
}

TEST_CASE("Post-R14 assigned pending-photo item save owns current feedback",
		  "[post-r14][edit-coordinator][warning-lifecycle]") {
	juce::ScopedJuceInitialiser_GUI juce_initialiser;
	CoordinatorHarness harness{"shuba-post-r14-assigned-warning"};
	const shuba::core::StableIdentifier storage_id = harness.create_storage();
	harness.route.destination = shuba::ui::RootDestination::StorageDetail;
	harness.route.selected_storage_id = storage_id;
	harness.feedback.edit_message	  = "Confirm warning and save again.";
	harness.feedback.edit_diagnostics = {shuba::ui::EntityEditDiagnostic{
		.severity = shuba::core::DiagnosticSeverity::RecoverableWarning,
		.code	  = "item_saved_without_storage",
		.message  = "stale no-storage warning"}};

	harness.coordinator->open_new_item_form(storage_id);
	REQUIRE(harness.route.destination == shuba::ui::RootDestination::ItemForm);
	REQUIRE(harness.item_form.draft.storage_id == storage_id);
	REQUIRE(harness.feedback.edit_message.empty());
	REQUIRE(harness.feedback.edit_diagnostics.empty());
	const std::uint32_t refreshes_after_open = harness.refresh_count;
	REQUIRE(refreshes_after_open > 0U);
	REQUIRE(harness.item_form.draft.storage_id == storage_id);

	harness.set_required_item_fields();
	harness.attach_ready_pending_photo();
	harness.coordinator->save_item_form();
	REQUIRE(harness.operation_state.active());
	REQUIRE(harness.item_form.draft.storage_id == storage_id);
	harness.item_form.draft.storage_id.reset();
	harness.blocking_point->wait_until_entered();
	REQUIRE_FALSE(
		has_edit_diagnostic(harness.feedback, "item_saved_without_storage"));

	harness.blocking_point->release();
	pump_messages_until([&harness] { return harness.completion_count == 1U; });
	REQUIRE_FALSE(harness.operation_state.active());
	REQUIRE(harness.route.destination
			== shuba::ui::RootDestination::ItemDetail);
	REQUIRE(harness.session.repository.items.size() == 1U);
	REQUIRE(harness.session.repository.items.front().record.storage_id
			== storage_id);
	REQUIRE_FALSE(
		has_edit_diagnostic(harness.feedback, "item_saved_without_storage"));
}

TEST_CASE(
	"Post-R14 unassigned item retains its current acknowledgement warning",
	"[post-r14][edit-coordinator][warning-lifecycle]") {
	juce::ScopedJuceInitialiser_GUI juce_initialiser;
	CoordinatorHarness harness{"shuba-post-r14-unassigned-warning"};
	harness.route.destination = shuba::ui::RootDestination::Add;
	harness.coordinator->open_new_item_form(std::nullopt);
	harness.set_required_item_fields();
	harness.attach_ready_pending_photo();

	harness.coordinator->save_item_form();
	pump_messages_until([&harness] { return harness.completion_count == 1U; });
	REQUIRE(harness.route.destination == shuba::ui::RootDestination::ItemForm);
	REQUIRE(harness.item_form.draft.warning_acknowledged);
	REQUIRE(
		has_edit_diagnostic(harness.feedback, "item_saved_without_storage"));

	harness.coordinator->save_item_form();
	REQUIRE(harness.operation_state.active());
	harness.blocking_point->wait_until_entered();
	REQUIRE(
		has_edit_diagnostic(harness.feedback, "item_saved_without_storage"));

	harness.blocking_point->release();
	pump_messages_until([&harness] { return harness.completion_count == 2U; });
	REQUIRE(harness.route.destination
			== shuba::ui::RootDestination::ItemDetail);
	REQUIRE(harness.session.repository.items.size() == 1U);
	REQUIRE_FALSE(
		harness.session.repository.items.front().record.storage_id.has_value());
	REQUIRE_FALSE(
		has_edit_diagnostic(harness.feedback, "item_saved_without_storage"));
}

TEST_CASE("New forms always return to the screen that launched them",
		  "[edit-coordinator][navigation]") {
	juce::ScopedJuceInitialiser_GUI juce_initialiser;
	CoordinatorHarness harness{"shuba-create-entry-points"};
	using Destination = shuba::ui::RootDestination;
	for (const auto origin :
		 {Destination::Catalog, Destination::Add, Destination::Storages,
		  Destination::StorageDetail}) {
		harness.route.destination = origin;
		harness.coordinator->open_new_item_form(std::nullopt);
		CHECK(harness.route.form_return_destination == origin);
		harness.route.destination = origin;
		harness.coordinator->open_new_storage_form(std::nullopt);
		CHECK(harness.route.form_return_destination == origin);
	}
}

TEST_CASE(
	"A collision releases a reserved ID so the next save can safely retry",
	"[edit-coordinator][collision]") {
	juce::ScopedJuceInitialiser_GUI juce_initialiser;
	CoordinatorHarness harness{"shuba-retry-conflict"};
	const auto storage = harness.create_storage();
	harness.coordinator->open_new_storage_form(std::nullopt);
	harness.editors.storage_name_editor.setText("Room",
												juce::dontSendNotification);
	harness.editors.storage_type_editor.setText("room",
												juce::dontSendNotification);
	harness.storage_form.draft.reserved_new_id = storage;
	harness.coordinator->save_storage_form();
	REQUIRE_FALSE(harness.storage_form.draft.reserved_new_id);
	CHECK(harness.route.destination == shuba::ui::RootDestination::StorageForm);
	REQUIRE(harness.session.repository.storages.size() == 1);
	CHECK(harness.session.repository.storages.front().record.display_name
		  == "Shelf");
	harness.identifiers.script_stable_identifier("new-room");
	harness.coordinator->save_storage_form();
	CHECK(harness.route.destination
		  == shuba::ui::RootDestination::StorageDetail);
	REQUIRE(harness.session.repository.storages.size() == 2);
	REQUIRE(harness.route.selected_storage_id);
	CHECK(harness.route.selected_storage_id->value() == "new-room");
}

TEST_CASE(
	"Unsaved item detection includes raw inputs, links and staged sources but "
	"ignores presentation state",
	"[edit-coordinator][discard]") {
	juce::ScopedJuceInitialiser_GUI juce_initialiser;
	CoordinatorHarness harness{"shuba-draft-detection"};
	const auto storage		  = harness.create_storage();
	harness.route.destination = shuba::ui::RootDestination::StorageDetail;
	harness.route.selected_storage_id = storage;
	harness.coordinator->open_new_item_form(storage);
	const auto changed = [&] {
		return harness.coordinator->has_unsaved_changes();
	};
	CHECK_FALSE(changed());
	harness.item_form.listing_expanded			  = true;
	harness.item_form.finance_expanded			  = true;
	harness.item_form.tag_candidates_expanded	  = true;
	harness.item_form.storage_candidates_expanded = true;
	harness.item_form.draft.warning_acknowledged  = true;
	CHECK_FALSE(changed());
	harness.item_form.draft.status = shuba::domain::ItemStatus::Sold;
	CHECK(changed());
	harness.item_form.draft.status = shuba::domain::ItemStatus::Draft;
	harness.item_form.draft.storage_id.reset();
	CHECK(changed());
	harness.item_form.draft.storage_id = storage;
	harness.item_form.draft.tags.push_back({"material", "wool"});
	CHECK(changed());
	harness.item_form.draft.tags.clear();
	harness.editors.expenses.amount.setText("2.", juce::dontSendNotification);
	CHECK(changed());
	harness.editors.expenses.amount.setText({}, juce::dontSendNotification);
	harness.editors.item_listing_note_editor.setText(
		"draft", juce::dontSendNotification);
	CHECK(changed());
	harness.editors.item_listing_note_editor.setText(
		{}, juce::dontSendNotification);
	CHECK_FALSE(changed());
	harness.attach_ready_pending_photo();
	CHECK(changed());
}

TEST_CASE(
	"Editing and reverting a storage returns to a clean form including its "
	"archive state",
	"[edit-coordinator][discard]") {
	juce::ScopedJuceInitialiser_GUI juce_initialiser;
	CoordinatorHarness harness{"shuba-storage-draft"};
	const auto storage = harness.create_storage();
	harness.coordinator->open_existing_storage_form(storage);
	auto changed = [&] { return harness.coordinator->has_unsaved_changes(); };
	CHECK_FALSE(changed());
	harness.editors.storage_name_editor.setText("Other",
												juce::dontSendNotification);
	CHECK(changed());
	harness.editors.storage_name_editor.setText("Shelf",
												juce::dontSendNotification);
	CHECK_FALSE(changed());
	harness.storage_form.draft.lifecycle_status =
		shuba::domain::StorageLifecycleStatus::Archived;
	CHECK(changed());
	harness.storage_form.draft.lifecycle_status =
		shuba::domain::StorageLifecycleStatus::Active;
	CHECK_FALSE(changed());
	harness.editors.storage_location_editor.setText("Left shelf",
													juce::dontSendNotification);
	harness.storage_form.draft.lifecycle_status =
		shuba::domain::StorageLifecycleStatus::Archived;
	harness.identifiers.script_operation_identifier("archive-with-changes");
	harness.coordinator->save_storage_form();
	REQUIRE(harness.route.destination
			== shuba::ui::RootDestination::StorageDetail);
	REQUIRE(harness.session.repository.storages.size() == 1);
	CHECK(harness.session.repository.storages.front().record.location
		  == "Left shelf");
	CHECK(harness.session.repository.storages.front().record.lifecycle_status
		  == shuba::domain::StorageLifecycleStatus::Archived);
	harness.coordinator->open_existing_storage_form(storage);
	CHECK_FALSE(changed());
	harness.storage_form.draft.lifecycle_status =
		shuba::domain::StorageLifecycleStatus::Active;
	harness.identifiers.script_operation_identifier("reactivate-storage");
	harness.coordinator->save_storage_form();
	CHECK(harness.session.repository.storages.front().record.lifecycle_status
		  == shuba::domain::StorageLifecycleStatus::Active);
}

TEST_CASE(
	"Required fields and empty tag keys fail before the pending-photo worker "
	"can begin",
	"[edit-coordinator][forms]") {
	juce::ScopedJuceInitialiser_GUI juce_initialiser;
	CoordinatorHarness harness{"shuba-required-fields"};
	harness.coordinator->open_new_item_form(std::nullopt);
	harness.attach_ready_pending_photo();
	harness.editors.item_name_editor.setText("  \t",
											 juce::dontSendNotification);
	harness.coordinator->save_item_form();
	REQUIRE_FALSE(harness.operation_state.active());
	CHECK(harness.item_form.errors.name);
	CHECK(harness.item_form.errors.classification);
	REQUIRE_FALSE(harness.item_form.draft.reserved_new_id.has_value());
	harness.set_required_item_fields();
	harness.item_form.draft.tags = {{"brand", "Example"}, {"  ", "Value"}};
	harness.coordinator->save_item_form();
	REQUIRE_FALSE(harness.operation_state.active());
	CHECK_FALSE(harness.item_form.errors.name);
	CHECK_FALSE(harness.item_form.errors.classification);
	CHECK(harness.item_form.errors.tag == 1);
	CHECK(harness.session.repository.items.empty());
	REQUIRE(harness.item_form.pending_photos.size() == 1U);
	CHECK(std::filesystem::exists(
		*harness.item_form.pending_photos.front().staged_path));
}

TEST_CASE(
	"An empty storage reports both missing fields without writing a record",
	"[edit-coordinator][forms]") {
	juce::ScopedJuceInitialiser_GUI juce_initialiser;
	CoordinatorHarness harness{"shuba-storage-requirements"};
	harness.coordinator->open_new_storage_form(std::nullopt);
	harness.coordinator->save_storage_form();
	CHECK(harness.storage_form.errors.name);
	CHECK(harness.storage_form.errors.classification);
	CHECK(harness.session.repository.storages.empty());
	harness.editors.storage_name_editor.setText("Shelf",
												juce::dontSendNotification);
	harness.coordinator->save_storage_form();
	CHECK_FALSE(harness.storage_form.errors.name);
	CHECK(harness.storage_form.errors.classification);
	CHECK(harness.session.repository.storages.empty());
}

TEST_CASE("Save confirmation covers only omissions still visible to the user",
		  "[forms][edit-coordinator][warning-lifecycle]") {
	using namespace shuba;
	using Message = localization::MessageId;
	juce::ScopedJuceInitialiser_GUI juce_initialiser;
	CoordinatorHarness harness{"shuba-recheck-warning"};
	const auto storage = harness.create_storage();
	harness.coordinator->open_new_item_form(std::nullopt);
	harness.set_required_item_fields();
	harness.coordinator->save_item_form();
	REQUIRE(harness.feedback.edit_warning);
	REQUIRE(harness.item_form.draft.reserved_new_id.has_value());
	const auto reserved = harness.item_form.draft.reserved_new_id;
	CHECK(harness.feedback.reveal_edit_message);
	CHECK(harness.feedback.edit_message
		  == harness.localization.text(Message::FormsMissingStorageAndPhoto));
	harness.item_form.draft.storage_id = storage;
	harness.coordinator->refresh_save_warning();
	CHECK(harness.feedback.edit_message
		  == harness.localization.text(Message::FormsMissingPhoto));
	CHECK_FALSE(
		has_edit_diagnostic(harness.feedback, "item_saved_without_storage"));
	harness.item_form.draft.storage_id.reset();
	harness.coordinator->refresh_save_warning();
	CHECK_FALSE(harness.feedback.edit_warning);
	CHECK_FALSE(harness.item_form.draft.warning_acknowledged);
	CHECK(harness.feedback.edit_message.empty());
	harness.coordinator->save_item_form();
	REQUIRE(harness.session.repository.items.empty());
	CHECK(harness.feedback.edit_warning);
	CHECK(harness.item_form.draft.reserved_new_id == reserved);
	harness.item_form.draft.storage_id = storage;
	harness.attach_ready_pending_photo();
	harness.coordinator->refresh_save_warning();
	CHECK_FALSE(harness.feedback.edit_warning);
	CHECK(harness.feedback.edit_diagnostics.empty());
	CHECK(harness.feedback.edit_message.empty());
	CHECK_FALSE(harness.feedback.reveal_edit_message);
}

TEST_CASE(
	"Archiving a populated storage needs explicit confirmation and keeps all "
	"edits",
	"[forms][edit-coordinator][archive]") {
	using namespace shuba;
	juce::ScopedJuceInitialiser_GUI juce_initialiser;
	CoordinatorHarness harness{"shuba-archive-warning"};
	const auto storage = harness.create_storage();
	const auto created =
		ui::save_item_draft({.current_session = harness.session,
							 .identifiers	  = harness.identifiers,
							 .clock			  = harness.clock},
							{.display_name		   = "Coat",
							 .category			   = "Jackets",
							 .storage_id		   = storage,
							 .warning_acknowledged = true});
	REQUIRE(created.succeeded());
	harness.session = created.session;
	harness.coordinator->open_existing_storage_form(storage);
	harness.storage_form.draft.lifecycle_status =
		domain::StorageLifecycleStatus::Archived;
	harness.editors.storage_notes_editor.setText("Moved",
												 juce::dontSendNotification);
	harness.coordinator->save_storage_form();
	CHECK(harness.route.destination == ui::RootDestination::StorageForm);
	CHECK_FALSE(domain::is_archived(
		harness.session.repository.storages.front().record));
	CHECK(harness.session.repository.storages.front().record.notes.empty());
	CHECK(harness.feedback.edit_warning);
	CHECK(harness.feedback.edit_message
		  == harness.localization.text(
			  localization::MessageId::FormsArchiveWithContents));
	harness.coordinator->save_storage_form();
	CHECK_FALSE(harness.feedback.edit_warning);
	CHECK_FALSE(harness.feedback.reveal_edit_message);
	CHECK(harness.feedback.edit_diagnostics.empty());
	CHECK(harness.route.destination == ui::RootDestination::StorageDetail);
	REQUIRE(domain::is_archived(
		harness.session.repository.storages.front().record));
	CHECK(harness.session.repository.storages.front().record.notes == "Moved");
	CHECK(harness.session.repository.items.front().record.storage_id
		  == storage);
}

TEST_CASE(
	"Saving a mixed draft counts unreadable selections and evicts only "
	"consumed previews",
	"[edit-coordinator][photos]") {
	using namespace shuba;
	juce::ScopedJuceInitialiser_GUI gui;
	CoordinatorHarness harness{"shuba-post-r14-photo-outcomes"};
	const auto storage = harness.create_storage();
	harness.coordinator->open_new_item_form(storage);
	harness.set_required_item_fields();
	harness.attach_ready_pending_photo();
	auto& sources = harness.item_form.pending_photos;
	REQUIRE(sources.front().staged_path);
	const auto original = *sources.front().staged_path;
	sources.push_back({.source_index = 1,
					   .display_name = "unreadable.jpg",
					   .status		 = ui::PendingPhotoStatus::Failed,
					   .diagnostics	 = {{.code	  = "test-read-error",
										 .message = "source unavailable"}}});
	harness.coordinator->save_item_form();
	REQUIRE(harness.operation_state.active());
	harness.blocking_point->wait_until_entered();
	harness.blocking_point->release();
	pump_messages_until([&] { return harness.completion_count == 1; });
	CHECK(harness.route.destination == ui::RootDestination::ItemDetail);
	CHECK(harness.session.repository.photos.size() == 1);
	CHECK(harness.feedback.edit_message.empty());
	CHECK(harness.feedback.photo_message
		  == "Item saved. Added 1 photo. Couldn’t add 1 photo.");
	REQUIRE_FALSE(harness.feedback.photo_diagnostics.empty());
	CHECK(harness.feedback.photo_diagnostics.front().code == "test-read-error");
	CHECK(harness.invalidated == std::vector<std::filesystem::path>{original});
	CHECK_FALSE(std::filesystem::exists(original));
	CHECK(sources.empty());

	REQUIRE(harness.route.selected_item_id);
	harness.coordinator->open_existing_item_form(
		*harness.route.selected_item_id);
	harness.editors.item_name_editor.setText("Camera body",
											 juce::dontSendNotification);
	harness.coordinator->save_item_form();
	CHECK(harness.route.destination == ui::RootDestination::ItemDetail);
	CHECK(harness.feedback.photo_message.empty());
	CHECK(harness.invalidated.size() == 1);
}

TEST_CASE(
	"An unassigned draft keeps failed selections through a warning and reports "
	"them after saving",
	"[edit-coordinator][photos]") {
	using namespace shuba;
	juce::ScopedJuceInitialiser_GUI gui;
	CoordinatorHarness harness{"shuba-post-r14-unreadable-draft"};
	harness.coordinator->open_new_item_form(std::nullopt);
	harness.set_required_item_fields();
	harness.item_form.pending_photos.push_back(
		{.display_name = "unreadable.png",
		 .status	   = ui::PendingPhotoStatus::Failed});
	harness.coordinator->save_item_form();
	pump_messages_until([&] { return harness.completion_count == 1; });
	REQUIRE(harness.feedback.edit_warning);
	REQUIRE(harness.item_form.pending_photos.size() == 1);
	REQUIRE(harness.route.destination == ui::RootDestination::ItemForm);
	harness.coordinator->save_item_form();
	pump_messages_until([&] { return harness.completion_count == 2; });
	CHECK(harness.route.destination == ui::RootDestination::ItemDetail);
	CHECK(harness.feedback.photo_message
		  == "Item saved. Couldn’t add 1 photo.");
	CHECK(harness.feedback.edit_message.empty());
	CHECK(harness.item_form.pending_photos.empty());
	CHECK(harness.invalidated.empty());
}
