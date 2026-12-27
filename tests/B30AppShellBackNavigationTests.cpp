#include "UI/AppShell/BackHandler.hpp"
#include "UI/AppShell/BackNavigation.hpp"
#include "UI/AppShell/LifecycleHandler.hpp"
#include "UI/AppShell/RouteCoordinator.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <string>

namespace {
class FakeBackHandler final : public shuba::ui::BackHandler {
public:
	explicit FakeBackHandler(bool handled_value) : handled(handled_value) {}

	[[nodiscard]] bool handle_system_back() override {
		++calls;
		return handled;
	}

	bool handled{};
	std::uint32_t calls{};
};

class FakeLifecycleHandler final : public shuba::ui::LifecycleHandler {
public:
	void handle_application_suspended() override { ++suspended_calls; }
	void handle_application_resumed() override { ++resumed_calls; }

	std::uint32_t suspended_calls{};
	std::uint32_t resumed_calls{};
};

[[nodiscard]] shuba::core::StableIdentifier make_identifier(std::string text) {
	return *shuba::core::StableIdentifier::try_create(std::move(text));
}

[[nodiscard]] shuba::ui::BackNavigationState make_state(
	shuba::ui::RootDestination destination) {
	return shuba::ui::BackNavigationState{.destination = destination};
}

void require_action(const shuba::ui::BackDecision& decision,
					shuba::ui::BackAction action) {
	REQUIRE(decision.action == action);
}

struct RouteCoordinatorFixture final {
	shuba::ui::CatalogSessionState session;
	shuba::ui::RouteState route;
	shuba::ui::BackupState backup;
	shuba::ui::FeedbackState feedback;
	shuba::ui::PhotoDisplayState photo_display;
	std::uint32_t refresh_count{};
	std::uint32_t item_cleanup_count{};
	std::uint32_t storage_cleanup_count{};
	shuba::ui::RouteCoordinator coordinator{
		shuba::ui::RouteCoordinator::Dependencies{
			.session					 = session,
			.route						 = route,
			.backup						 = backup,
			.feedback					 = feedback,
			.photo_display				 = photo_display,
			.cleanup_item_pending_photos = [this] { ++item_cleanup_count; },
			.cleanup_storage_pending_photos =
				[this] { ++storage_cleanup_count; },
			.refresh_all = [this] { ++refresh_count; }}};
};

[[nodiscard]] bool restore_contextual_location(
	RouteCoordinatorFixture& fixture) {
	const shuba::ui::BackDecision decision =
		shuba::ui::decide_back_navigation(
			shuba::ui::BackNavigationState{
				.destination = fixture.route.destination,
				.contextual_return_available =
					!fixture.route.contextual_return_locations.empty()});
	return fixture.coordinator.handle_system_back(decision);
}
}	 // namespace

TEST_CASE("Back from an affected record restores the report and its position",
		  "[b30][back-navigation][recovery]") {
	using namespace shuba;
	using D = ui::RootDestination;
	RouteCoordinatorFixture f;
	f.session.load_status = persistence::CatalogLoadStatus::Degraded;
	f.session.paths		  = platform::AppPrivatePaths{};
	const auto owner	  = domain::PhotoOwner{.id = make_identifier("coat")};
	const auto photo	  = make_identifier("missing-photo");
	f.session.repository  = catalog::build_catalog_repository(
		 {.items  = {{.record = {.id = owner.id, .display_name = "Coat"}}},
		  .photos = {{.record = {.id = photo, .owner_id = owner.id}}}});
	f.coordinator.select_root(D::BackupRecovery);
	f.backup.report = {
		.expanded = true, .technical = true, .page = 1, .records_page = 2};
	const auto report = f.backup.report;
	ui::ScreenScrollHistory history;
	CHECK(history.transition(f.route, false, 0) == 0);
	f.backup.history.emplace();
	f.coordinator.open_report_record(owner, photo);
	REQUIRE(f.route.destination == D::BackupRecovery);
	f.backup.history.reset();
	f.coordinator.open_report_record(owner, make_identifier("unrelated"));
	REQUIRE(f.route.destination == D::BackupRecovery);
	f.coordinator.open_report_record(owner, photo);
	REQUIRE(f.route.destination == D::ItemDetail);
	CHECK(history.transition(f.route, false, 432) == 0);
	CHECK(f.route.selected_item_id == owner.id);
	CHECK(f.route.selected_photo_id == photo);
	CHECK(f.route.selected_photo_owner == owner);
	REQUIRE(restore_contextual_location(f));
	CHECK(f.route.destination == D::BackupRecovery);
	CHECK(f.backup.report == report);
	CHECK(history.transition(f.route, false, 119) == 432);
	CHECK_FALSE(f.route.selected_item_id);
	CHECK_FALSE(f.route.selected_photo_id);
	f.coordinator.select_root(D::More);
	CHECK(history.transition(f.route, false, 455) == 0);
	f.coordinator.select_root(D::BackupRecovery);
	CHECK(history.transition(f.route, false, 100) == 0);
	CHECK_FALSE(f.backup.report.expanded);
}

TEST_CASE(
	"B30 Back policy preserves Android defaults only at Catalog and guarded "
	"states",
	"[b30][back-navigation]") {
	SECTION("active operation and fatal recovery are unhandled") {
		shuba::ui::BackNavigationState active =
			make_state(shuba::ui::RootDestination::ItemDetail);
		active.shell_operation_active = true;
		REQUIRE_FALSE(
			shuba::ui::decide_back_navigation(active).consumed());

		shuba::ui::BackNavigationState fatal =
			make_state(shuba::ui::RootDestination::BackupRecovery);
		fatal.session_fatal = true;
		REQUIRE_FALSE(
			shuba::ui::decide_back_navigation(fatal).consumed());
	}

	SECTION("Catalog is unhandled and other bottom roots select Catalog") {
		REQUIRE_FALSE(shuba::ui::decide_back_navigation(
						  make_state(shuba::ui::RootDestination::Catalog))
						  .consumed());
		for (const shuba::ui::RootDestination root :
			 {shuba::ui::RootDestination::Storages,
			  shuba::ui::RootDestination::Add,
			  shuba::ui::RootDestination::More}) {
			CAPTURE(static_cast<int>(root));
			require_action(
				shuba::ui::decide_back_navigation(make_state(root)),
				shuba::ui::BackAction::SelectCatalog);
		}
	}
}

TEST_CASE(
	"JI.9 application lifecycle delegate forwards only while a shell exists",
	"[ji9][b30][lifecycle]") {
	shuba::ui::LifecycleDelegate delegate;
	delegate.handle_application_suspended();
	delegate.handle_application_resumed();

	FakeLifecycleHandler handler;
	delegate.set_handler(&handler);
	delegate.handle_application_suspended();
	delegate.handle_application_resumed();
	delegate.handle_application_suspended();
	REQUIRE(handler.suspended_calls == 2U);
	REQUIRE(handler.resumed_calls == 1U);

	delegate.set_handler(nullptr);
	delegate.handle_application_suspended();
	delegate.handle_application_resumed();
	REQUIRE(handler.suspended_calls == 2U);
	REQUIRE(handler.resumed_calls == 1U);
}

TEST_CASE(
	"B30 Back policy preserves confirmation precedence and safe destination "
	"actions",
	"[b30][back-navigation]") {
	SECTION("each filter panel discards its draft before root fallback") {
		using namespace shuba::ui;
		for (auto destination :
			 {RootDestination::Catalog, RootDestination::Storages}) {
			auto state						   = make_state(destination);
			state.catalog_filter_panel_visible = true;
			require_action(decide_back_navigation(state),
						   BackAction::CloseCatalogFilterPanel);
		}
	}

	SECTION("a photo confirmation takes precedence over leaving a dirty form") {
		using namespace shuba::ui;
		for (auto destination :
			 {RootDestination::ItemForm, RootDestination::StorageForm}) {
			auto state								  = make_state(destination);
			state.photo_deletion_confirmation_pending = true;
			state.form_has_changes					  = true;
			require_action(decide_back_navigation(state),
						   BackAction::CancelPhotoDeletion);
			state.shell_operation_active = true;
			CHECK_FALSE(decide_back_navigation(state).consumed());
		}
	}

	SECTION("keep tags with Back before leaving a dirty item or storage") {
		using namespace shuba::ui;
		for (auto destination :
			 {RootDestination::ItemForm, RootDestination::StorageForm}) {
			auto state							 = make_state(destination);
			state.tag_clear_confirmation_pending = true;
			state.form_has_changes				 = true;
			require_action(decide_back_navigation(state),
						   BackAction::CancelTagClear);
			state.shell_operation_active = true;
			CHECK_FALSE(decide_back_navigation(state).consumed());
			state.shell_operation_active		 = false;
			state.tag_clear_confirmation_pending = false;
			require_action(decide_back_navigation(state),
						   BackAction::ReviewFormDiscard);
		}
	}

	SECTION("photo deletion confirmation cancels before viewer return") {
		shuba::ui::BackNavigationState state =
			make_state(shuba::ui::RootDestination::PhotoViewer);
		state.photo_deletion_confirmation_pending = true;
		state.selected_viewer_owner_is_item		  = true;
		require_action(shuba::ui::decide_back_navigation(state),
					   shuba::ui::BackAction::CancelPhotoDeletion);
	}

	SECTION(
		"detail restore, form return, viewer owner, and recovery actions are "
		"explicit") {
		shuba::ui::BackNavigationState detail =
			make_state(shuba::ui::RootDestination::ItemDetail);
		detail.contextual_return_available = true;
		require_action(
			shuba::ui::decide_back_navigation(detail),
			shuba::ui::BackAction::RestoreContextualLocation);
		detail.contextual_return_available = false;
		REQUIRE_FALSE(
			shuba::ui::decide_back_navigation(detail).consumed());

		require_action(shuba::ui::decide_back_navigation(
						   make_state(shuba::ui::RootDestination::ItemForm)),
					   shuba::ui::BackAction::ReturnToFormDestination);

		shuba::ui::BackNavigationState viewer =
			make_state(shuba::ui::RootDestination::PhotoViewer);
		viewer.selected_viewer_owner_is_storage = true;
		require_action(shuba::ui::decide_back_navigation(viewer),
					   shuba::ui::BackAction::ReturnPhotoViewerToOwner);

		shuba::ui::BackNavigationState recovery =
			make_state(shuba::ui::RootDestination::BackupRecovery);
		require_action(shuba::ui::decide_back_navigation(recovery),
					   shuba::ui::BackAction::ReturnFromBackupRecovery);
		recovery.viewing_local_copies = true;
		require_action(shuba::ui::decide_back_navigation(recovery),
					   shuba::ui::BackAction::CloseBackupHistory);
		recovery.staged_import_confirmation_pending = true;
		require_action(shuba::ui::decide_back_navigation(recovery),
					   shuba::ui::BackAction::CancelBackupReview);
		recovery.session_fatal = true;
		require_action(shuba::ui::decide_back_navigation(recovery),
					   shuba::ui::BackAction::CancelBackupReview);
		recovery.shell_operation_active = true;
		REQUIRE_FALSE(shuba::ui::decide_back_navigation(recovery).consumed());
		recovery.staged_import_confirmation_pending = false;
		REQUIRE_FALSE(shuba::ui::decide_back_navigation(recovery).consumed());
		recovery.shell_operation_active = false;
		require_action(shuba::ui::decide_back_navigation(recovery),
					   shuba::ui::BackAction::CloseBackupHistory);
	}
}

TEST_CASE(
	"B30 contextual detail chain restores exact locations and clears on tab "
	"selection",
	"[b30][back-navigation][route-context]") {
	RouteCoordinatorFixture fixture;
	const shuba::core::StableIdentifier storage_one =
		make_identifier("storage-one");
	const shuba::core::StableIdentifier storage_two =
		make_identifier("storage-two");
	const shuba::core::StableIdentifier item_one = make_identifier("item-one");

	fixture.coordinator.open_storage_detail(storage_one);
	fixture.coordinator.open_storage_detail(storage_two);
	fixture.coordinator.open_item_detail(item_one);
	REQUIRE(fixture.route.contextual_return_locations.size() == 3U);

	const std::uint32_t refresh_count_before_back = fixture.refresh_count;
	REQUIRE(restore_contextual_location(fixture));
	REQUIRE(fixture.refresh_count == refresh_count_before_back + 1U);
	REQUIRE(fixture.item_cleanup_count == 0U);
	REQUIRE(fixture.storage_cleanup_count == 0U);
	REQUIRE(fixture.route.destination
			== shuba::ui::RootDestination::StorageDetail);
	REQUIRE(fixture.route.selected_storage_id == storage_two);
	REQUIRE(restore_contextual_location(fixture));
	REQUIRE(fixture.route.destination
			== shuba::ui::RootDestination::StorageDetail);
	REQUIRE(fixture.route.selected_storage_id == storage_one);
	REQUIRE(restore_contextual_location(fixture));
	REQUIRE(fixture.route.destination == shuba::ui::RootDestination::Catalog);
	REQUIRE_FALSE(fixture.route.selected_item_id.has_value());
	REQUIRE_FALSE(fixture.route.selected_storage_id.has_value());

	fixture.coordinator.open_storage_detail(storage_one);
	fixture.coordinator.select_root(shuba::ui::RootDestination::More);
	REQUIRE(fixture.route.contextual_return_locations.empty());
	require_action(shuba::ui::decide_back_navigation(
					   make_state(shuba::ui::RootDestination::More)),
				   shuba::ui::BackAction::SelectCatalog);
}

TEST_CASE(
	"B30 viewer and form Back paths preserve their established owners and "
	"cleanup",
	"[b30][back-navigation][route-context]") {
	RouteCoordinatorFixture fixture;
	const shuba::core::StableIdentifier storage_id =
		make_identifier("viewer-storage");
	fixture.coordinator.open_storage_detail(storage_id);
	fixture.coordinator.open_photo_viewer(
		shuba::domain::PhotoOwner{
			.type = shuba::domain::PhotoOwnerType::Storage, .id = storage_id},
		std::nullopt);

	REQUIRE(
		fixture.coordinator.handle_system_back(shuba::ui::BackDecision{
			.action =
				shuba::ui::BackAction::ReturnPhotoViewerToOwner}));
	REQUIRE(fixture.route.destination
			== shuba::ui::RootDestination::StorageDetail);
	REQUIRE(fixture.route.selected_storage_id == storage_id);
	REQUIRE(fixture.route.contextual_return_locations.size() == 1U);
	REQUIRE(restore_contextual_location(fixture));
	REQUIRE(fixture.route.destination == shuba::ui::RootDestination::Catalog);

	fixture.route.destination		  = shuba::ui::RootDestination::ItemForm;
	fixture.route.selected_storage_id = storage_id;
	fixture.route.form_return_destination =
		shuba::ui::RootDestination::StorageDetail;
	fixture.coordinator.return_from_form(
		shuba::ui::RootDestination::StorageDetail);
	REQUIRE(fixture.item_cleanup_count == 1U);
	REQUIRE(fixture.route.destination
			== shuba::ui::RootDestination::StorageDetail);
	REQUIRE(fixture.route.selected_storage_id == storage_id);

	fixture.route.destination = shuba::ui::RootDestination::StorageForm;
	fixture.route.form_return_destination = shuba::ui::RootDestination::Add;
	fixture.coordinator.return_from_form(shuba::ui::RootDestination::Add);
	REQUIRE(fixture.storage_cleanup_count == 1U);
	REQUIRE(fixture.route.destination == shuba::ui::RootDestination::Add);
}

TEST_CASE("B30 contextual chain retains its root anchor at the bounded maximum",
		  "[b30][back-navigation][route-context]") {
	RouteCoordinatorFixture fixture;
	for (std::size_t index = 0U;
		 index
		 < shuba::ui::RouteState::maximum_contextual_return_locations
			   + 32U;
		 ++index) {
		fixture.coordinator.open_storage_detail(
			make_identifier("storage-" + std::to_string(index)));
	}

	REQUIRE(
		fixture.route.contextual_return_locations.size()
		== shuba::ui::RouteState::maximum_contextual_return_locations);
	REQUIRE(fixture.route.contextual_return_locations.front().destination
			== shuba::ui::RootDestination::Catalog);
	while (!fixture.route.contextual_return_locations.empty())
		REQUIRE(restore_contextual_location(fixture));
	REQUIRE(fixture.route.destination == shuba::ui::RootDestination::Catalog);
}

TEST_CASE("B30 application back delegate preserves handler consumption",
		  "[b30][back-navigation][delegate]") {
	shuba::ui::BackDelegate delegate;
	FakeBackHandler handled{true};
	FakeBackHandler unhandled{false};

	REQUIRE_FALSE(delegate.handle_system_back());
	delegate.set_handler(&handled);
	REQUIRE(delegate.handle_system_back());
	REQUIRE(handled.calls == 1U);
	delegate.set_handler(&unhandled);
	REQUIRE_FALSE(delegate.handle_system_back());
	REQUIRE(unhandled.calls == 1U);
}

TEST_CASE(
	"B30 scroll positions survive detail, filters and transient refreshes "
	"independently",
	"[b30][back-navigation][scroll]") {
	using namespace shuba::ui;
	ScreenScrollHistory history;
	RouteState route;
	CHECK(history.transition(route, false, 0) == 0);
	CHECK_FALSE(history.transition(route, false, 362));
	CHECK(history.transition(route, true, 362) == 0);
	CHECK_FALSE(history.transition(route, true, 74));
	CHECK(history.transition(route, false, 74) == 362);
	route.destination = RootDestination::Storages;
	CHECK(history.transition(route, false, 674) == 0);
	CHECK(history.transition(route, true, 271) == 0);
	CHECK_FALSE(history.transition(route, true, 300));
	CHECK(history.transition(route, false, 300) == 271);
	route.destination		  = RootDestination::StorageDetail;
	route.selected_storage_id = make_identifier("parent");
	CHECK(history.transition(route, false, 271) == 0);
	route.selected_storage_id = make_identifier("child");
	CHECK(history.transition(route, false, 193) == 0);
	route.destination = RootDestination::ItemForm;
	CHECK(history.transition(route, false, 247) == 0);
	route.destination = RootDestination::StorageDetail;
	CHECK(history.transition(route, false, 536) == 247);
	route.selected_storage_id = make_identifier("parent");
	CHECK(history.transition(route, false, 247) == 193);
	route.destination = RootDestination::Storages;
	CHECK(history.transition(route, false, 193) == 271);
	history.forget(RootDestination::Storages);
	CHECK(history.transition(route, false, 271) == 0);
	route.destination = RootDestination::Catalog;
	CHECK(history.transition(route, false, 0) == 674);
}

TEST_CASE("B30 long detail history retains both list scroll anchors",
		  "[b30][back-navigation][scroll]") {
	using namespace shuba::ui;
	ScreenScrollHistory history;
	RouteState route;
	REQUIRE(history.transition(route, false, 0) == 0);
	route.destination = RootDestination::Storages;
	REQUIRE(history.transition(route, false, 805) == 0);
	route.destination = RootDestination::ItemDetail;
	for (std::size_t n = 0;
		 n < RouteState::maximum_contextual_return_locations + 15U; ++n) {
		route.selected_item_id = make_identifier("record-" + std::to_string(n));
		REQUIRE(history.transition(route, false, n == 0 ? 240 : 12) == 0);
	}
	route.destination = RootDestination::Storages;
	CHECK(history.transition(route, false, 0) == 240);
	route.destination = RootDestination::Catalog;
	CHECK(history.transition(route, false, 240) == 805);
}

TEST_CASE(
	"B30 selected media and storage scope follow their owner through Back",
	"[b30][back-navigation]") {
	using namespace shuba::ui;
	RouteCoordinatorFixture fixture;
	const auto parent = make_identifier("parent");
	const auto photo  = make_identifier("box-cover");
	const shuba::domain::PhotoOwner owner{
		.type = shuba::domain::PhotoOwnerType::Storage, .id = parent};
	fixture.coordinator.open_storage_detail(parent);
	fixture.route.storage_detail.include_nested = false;
	fixture.route.storage_detail.items.visible	= 72;
	fixture.coordinator.open_photo_viewer(owner, photo);
	REQUIRE(fixture.coordinator.handle_system_back(
		{.action = BackAction::ReturnPhotoViewerToOwner}));
	REQUIRE(fixture.route.selected_photo_owner == owner);
	REQUIRE(fixture.route.selected_photo_id == photo);
	fixture.coordinator.open_storage_detail(make_identifier("child"));
	CHECK(fixture.route.storage_detail.include_nested);
	CHECK_FALSE(fixture.route.selected_photo_id);
	REQUIRE(restore_contextual_location(fixture));
	CHECK(fixture.route.selected_photo_owner == owner);
	CHECK(fixture.route.selected_photo_id == photo);
	CHECK_FALSE(fixture.route.storage_detail.include_nested);
	CHECK(fixture.route.storage_detail.items.visible == 72);
}

TEST_CASE(
	"B30 saving a new record adds its origin once and editing keeps that "
	"origin",
	"[b30][back-navigation]") {
	using namespace shuba::ui;
	RouteCoordinatorFixture fixture;
	const auto parent = make_identifier("parent");
	const auto item	  = make_identifier("sweater");
	const auto photo  = make_identifier("photo");
	const auto other  = make_identifier("box-photo");
	fixture.coordinator.open_storage_detail(parent);
	fixture.route.storage_detail.include_nested = false;
	fixture.route.selected_photo_owner			= shuba::domain::PhotoOwner{
				 .type = shuba::domain::PhotoOwnerType::Storage, .id = parent};
	fixture.route.selected_photo_id		  = other;
	fixture.route.form_return_destination = RootDestination::StorageDetail;
	fixture.route.destination			  = RootDestination::ItemForm;
	fixture.route.finish_form_save(item, FormMode::Create, photo);
	REQUIRE(fixture.route.destination == RootDestination::ItemDetail);
	CHECK(fixture.route.selected_item_id == item);
	CHECK(fixture.route.selected_photo_id == photo);
	REQUIRE(fixture.route.selected_photo_owner);
	CHECK(fixture.route.selected_photo_owner->id == item);
	REQUIRE(fixture.route.contextual_return_locations.size() == 2);
	fixture.route.form_return_destination = RootDestination::ItemDetail;
	fixture.route.destination			  = RootDestination::ItemForm;
	fixture.route.finish_form_save(item, FormMode::Edit);
	CHECK(fixture.route.contextual_return_locations.size() == 2);
	REQUIRE(restore_contextual_location(fixture));
	CHECK(fixture.route.selected_storage_id == parent);
	CHECK(fixture.route.selected_photo_id == other);
	CHECK_FALSE(fixture.route.storage_detail.include_nested);
	REQUIRE(restore_contextual_location(fixture));
	CHECK(fixture.route.destination == RootDestination::Catalog);
}

TEST_CASE("B30 a warning link returns to its source after recovery review",
		  "[b30][back-navigation]") {
	using namespace shuba::ui;
	RouteCoordinatorFixture fixture;
	for (auto root : {RootDestination::Catalog, RootDestination::More,
					  RootDestination::Storages}) {
		fixture.coordinator.select_root(root);
		fixture.coordinator.select_root(RootDestination::BackupRecovery);
		fixture.coordinator.select_root(RootDestination::BackupRecovery);
		REQUIRE(fixture.coordinator.handle_system_back(
			{.action = BackAction::ReturnFromBackupRecovery}));
		CHECK(fixture.route.destination == root);
	}
}

TEST_CASE(
	"Back from an unfinished form asks once and preserves changes and scroll "
	"on a second Back",
	"[b30][discard]") {
	using namespace shuba::ui;
	for (const auto destination :
		 {RootDestination::ItemForm, RootDestination::StorageForm}) {
		RouteCoordinatorFixture fixture;
		auto& route					  = fixture.route;
		route.destination			  = destination;
		route.form_return_destination = RootDestination::Add;
		ScreenScrollHistory history;
		CHECK(history.transition(route, false, 0) == 0);
		auto state = make_state(destination);
		REQUIRE(decide_back_navigation(state).action
				== BackAction::ReturnToFormDestination);
		state.form_has_changes = true;
		const auto review	   = decide_back_navigation(state);
		REQUIRE(review.action == BackAction::ReviewFormDiscard);
		REQUIRE(fixture.coordinator.handle_system_back(review));
		CHECK(route.destination == destination);
		CHECK(route.reviewing_discard);
		CHECK(history.transition(route, false, 730) == 0);
		CHECK_FALSE(history.transition(route, false, 80));
		state.reviewing_discard = true;
		const auto keep			= decide_back_navigation(state);
		CHECK(keep.action == BackAction::KeepEditing);
		REQUIRE(fixture.coordinator.handle_system_back(keep));
		CHECK_FALSE(route.reviewing_discard);
		CHECK(route.destination == destination);
		CHECK(history.transition(route, false, 80) == 730);
		CHECK(fixture.item_cleanup_count == 0);
		CHECK(fixture.storage_cleanup_count == 0);
		REQUIRE(fixture.coordinator.handle_system_back(review));
		CHECK(history.transition(route, false, 801) == 0);
		fixture.coordinator.return_from_form(RootDestination::Add);
		CHECK(route.destination == RootDestination::Add);
		CHECK_FALSE(route.reviewing_discard);
		CHECK(fixture.item_cleanup_count
			  == (destination == RootDestination::ItemForm ? 1U : 0U));
		CHECK(fixture.storage_cleanup_count
			  == (destination == RootDestination::StorageForm ? 1U : 0U));
		CHECK(history.transition(route, false, 10) == 0);
		route.destination = destination;
		CHECK(history.transition(route, false, 75) == 0);
	}
}

TEST_CASE(
	"Leaving a form returns to the same owner's selected photo and clears "
	"form-only feedback",
	"[b30][ui][back][photos]") {
	using namespace shuba;
	using ui::RootDestination;
	for (bool item : {true, false}) {
		RouteCoordinatorFixture fixture;
		const auto id		= make_identifier("owner");
		const auto selected = make_identifier("viewed");
		const domain::PhotoOwner owner{
			.type = item ? domain::PhotoOwnerType::Item
						 : domain::PhotoOwnerType::Storage,
			.id	  = id};
		const auto target =
			item ? RootDestination::ItemDetail : RootDestination::StorageDetail;
		if (item)
			fixture.coordinator.open_item_detail(id);
		else
			fixture.coordinator.open_storage_detail(id);
		fixture.route.selected_photo_owner = owner;
		fixture.route.selected_photo_id	   = selected;
		fixture.route.destination =
			item ? RootDestination::ItemForm : RootDestination::StorageForm;
		fixture.route.form_return_destination = target;
		fixture.feedback.photo_message		  = "Temporary photo removed";
		fixture.coordinator.return_from_form(target);
		CHECK(fixture.route.selected_photo_owner == owner);
		CHECK(fixture.route.selected_photo_id == selected);
		CHECK(fixture.feedback.photo_message.empty());
		fixture.feedback.photo_message = "Saved JPEG";
		fixture.coordinator.open_item_detail(make_identifier("different"));
		CHECK_FALSE(fixture.route.selected_photo_owner);
		CHECK_FALSE(fixture.route.selected_photo_id);
		CHECK(fixture.feedback.photo_message.empty());
	}
}
