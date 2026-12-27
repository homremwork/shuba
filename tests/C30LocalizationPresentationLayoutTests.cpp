#include "Localization/EmbeddedCatalog.hpp"
#include "Localization/Facade.hpp"
#include "ScreenHarness.hpp"
#include "UI/AppShell/OperationRunner.hpp"
#include "UI/View/GuideTarget.hpp"
#include "UI/View/OperationPresentation.hpp"
#include "UI/View/Primitives/Forms.hpp"
#include "UI/View/Primitives/OperationProgress.hpp"
#include "UI/View/Primitives/Palette.hpp"
#include "UI/View/Primitives/Previews.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <limits>
#include <vector>

namespace {
TEST_CASE("C5 lays out all five localized status choices as touch targets",
		  "[c5][localization][layout][forms]") {
	using namespace shuba;
	for (auto language :
		 {localization::Language::English, localization::Language::Russian}) {
		for (int width : {280, 320, 448, 640}) {
			test_support::ScreenHarness screen{language, width};
			screen.route.destination = ui::RootDestination::ItemForm;
			screen.draw(&ui::ScreenRenderer::build_item_form_content);
			std::vector<juce::Rectangle<int>> bounds;
			for (auto status :
				 {domain::ItemStatus::Draft, domain::ItemStatus::Planned,
				  domain::ItemStatus::Listed, domain::ItemStatus::Sold,
				  domain::ItemStatus::Archived}) {
				const auto label =
					ui::juce_text(screen.loc.item_status_label(status));
				const auto buttons = screen.children<juce::TextButton>();
				const auto found =
					std::ranges::find_if(buttons, [&](auto* button) {
					return button->getButtonText() == label;
				});
				CAPTURE(width, label.toStdString());
				REQUIRE(found != buttons.end());
				auto* button = *found;
				CHECK(button->getToggleState()
					  == (status == domain::ItemStatus::Draft));
				const auto area = screen.content.getLocalArea(
					button, button->getLocalBounds());
				CHECK(area.getWidth() >= 100);
				CHECK(area.getHeight() >= 44);
				CHECK(area.getX() >= 0);
				CHECK(area.getRight() <= width);
				for (const auto& other : bounds)
					CHECK_FALSE(other.intersects(area));
				bounds.push_back(area);
				REQUIRE(button->onClick);
				button->onClick();
				CHECK(screen.item.draft.status == status);
			}
			CHECK(screen.route.destination == ui::RootDestination::ItemForm);
			CHECK(screen.session.repository.items.empty());
		}
	}
}

TEST_CASE(
	"Progress separates the current photo, transfer bytes and cancellation",
	"[ui][progress][localization]") {
	using namespace shuba;
	using Job	  = ui::ShellOperationJobType;
	using State	  = ui::ShellOperationState;
	using Phase	  = platform::ProgressMessageId;
	using Message = localization::MessageId;
	for (const auto language :
		 {localization::Language::English, localization::Language::Russian}) {
		test_support::ScreenHarness screen(language);
		auto& loc		= screen.loc;
		const auto text = [&](Message id) {
			return ui::juce_text(loc.text(id));
		};
		ui::OperationState state;
		const auto render = [&] {
			return ui::operation_progress_model(state, loc);
		};
		CHECK_FALSE(render().active);
		state.state	   = State::Running;
		state.job_type = Job::PendingItemStaging;
		CHECK(render().heading == text(Message::ProgressPhotosReady));
		CHECK_FALSE(render().cancellation_available);
		CHECK_FALSE(render().fraction);
		state.latest_progress = ui::OperationProgress{
			.event = {.operation_id =
						  core::OperationIdentifier::try_create_file_safe(
							  "test-progress")
							  .value(),
					  .operation_type =
						  platform::ProgressOperationType::PhotoImport,
					  .message_id	 = Phase::Copying,
					  .current_units = 768,
					  .total_units	 = 1024,
					  .message		 = "provider/path/private.jpg",
					  .cancellable	 = true},
			.photo = ui::PhotoBatchPosition{3, 5}};
		auto model = render();
		REQUIRE(model.cancellation_available);
		CHECK(model.summary.contains(text(Message::ProgressCopy)));
		CHECK(model.summary.contains("3 / 5"));
		CHECK_FALSE(model.summary.contains("private.jpg"));
		CHECK_FALSE(model.summary.contains("768"));
		REQUIRE(model.fraction);
		CHECK(*model.fraction == 0.4);
		ui::ShellOperationProgressComponent banner([] {});
		banner.setSize(300,
					   ui::ShellOperationProgressComponent::preferred_height);
		banner.update_model(model);
		auto* cancel =
			ui::find_guide_target(banner, ui::GuideTarget::CancelOperation);
		REQUIRE(cancel);
		CHECK(cancel->getHeight() >= 44);
		CHECK(cancel->getTitle() == text(Message::ShellOperationCancel));
		CHECK(banner.getTitle() == model.heading);
		CHECK(banner.getDescription() == model.summary);
		auto& photo	  = *state.latest_progress->photo;
		photo.current = 1;
		CHECK(render().summary.contains("1 / 5"));
		CHECK_FALSE(render().fraction);
		photo.current = 5;
		REQUIRE(render().fraction);
		CHECK(*render().fraction == 0.8);
		photo.current = 0;
		CHECK_FALSE(render().summary.contains("0 / 5"));
		photo.current = 6;
		CHECK_FALSE(render().summary.contains("6 / 5"));
		state.latest_progress->photo.reset();
		state.job_type = Job::BackupExport;
		auto& event	   = state.latest_progress->event;
		model		   = render();
		CHECK(model.heading == text(Message::ProgressBackup));
		CHECK(model.summary.contains("75%"));
		REQUIRE(model.fraction);
		CHECK(*model.fraction == 0.75);
		event.current_units = 29;
		event.total_units	= 100;
		CHECK(render().summary.contains("29%"));
		event.total_units	= std::numeric_limits<std::uint64_t>::max();
		event.current_units = *event.total_units - 1;
		CHECK(render().summary.contains("99%"));
		event.current_units = *event.total_units;
		CHECK(render().summary.contains("100%"));
		event.total_units = 0;
		CHECK_FALSE(render().fraction);
		event.total_units = 10;
		CHECK_FALSE(render().fraction);
		event.total_units.reset();
		CHECK_FALSE(render().summary.contains("%"));
		CHECK_FALSE(render().fraction);
		event.message_id  = Phase::CatalogReplacementMovingStaged;
		event.cancellable = false;
		state.job_type	  = Job::BackupImportReplacement;
		banner.update_model(render());
		CHECK_FALSE(state.can_cancel());
		CHECK_FALSE(cancel->isVisible());
		CHECK_FALSE(render().fraction);
		CHECK(render().heading == text(Message::ProgressReplace));
		state.state		  = State::CancellationRequested;
		event.cancellable = true;
		CHECK_FALSE(state.can_cancel());
		CHECK(render().heading == text(Message::ProgressStopping));
		CHECK_FALSE(render().cancellation_available);
		CHECK_FALSE(render().fraction);
		state.state = State::Applying;
		CHECK_FALSE(state.can_cancel());
		CHECK(render().summary == text(Message::ProgressFinish));
		state.state = State::Running;
		for (int n = 0; n < static_cast<int>(Phase::Count); ++n) {
			event.message_id = static_cast<Phase>(n);
			const auto step	 = render();
			CHECK(step.summary.isNotEmpty());
			CHECK_FALSE(step.summary.contains("private.jpg"));
		}
	}
}

TEST_CASE("R13 photo operation progress surface updates without reconstruction",
		  "[r13][ui][progress][stable-surface]") {
	juce::ScopedJuceInitialiser_GUI juce_initialiser;
	std::atomic_uint32_t cancellation_count{};
	shuba::ui::ShellOperationProgressComponent progress{
		[&] { cancellation_count.fetch_add(1U, std::memory_order_acq_rel); }};
	progress.setBounds(0, 0, 448, 82);
	progress.update_model(shuba::ui::ShellOperationProgressModel{
		.heading				= "Storing photos",
		.summary				= "Copying content - 1 / 10000",
		.cancel_label			= "Cancel",
		.active					= true,
		.cancellation_available = true});
	REQUIRE(progress.isVisible());
	REQUIRE(progress.getNumChildComponents() == 3);
	juce::Component* const first_heading = progress.getChildComponent(0);
	juce::Component* const first_summary = progress.getChildComponent(1);
	juce::Component* const first_cancel	 = progress.getChildComponent(2);
	REQUIRE(first_cancel->isVisible());
	CHECK(first_cancel->getHeight() >= 44);
	CHECK_FALSE(
		first_cancel->getBounds().intersects(first_heading->getBounds()));
	CHECK_FALSE(
		first_cancel->getBounds().intersects(first_summary->getBounds()));

	for (std::size_t index = 0U; index < 10000U; ++index) {
		progress.update_model(shuba::ui::ShellOperationProgressModel{
			.heading	  = "Storing photos",
			.summary	  = "Copying content - "
							+ juce::String(static_cast<int>(index + 1U))
							+ " / 10000",
			.cancel_label = "Cancel",
			.active		  = true,
			.cancellation_available = true});
	}
	REQUIRE(progress.getNumChildComponents() == 3);
	REQUIRE(progress.getChildComponent(0) == first_heading);
	REQUIRE(progress.getChildComponent(1) == first_summary);
	REQUIRE(progress.getChildComponent(2) == first_cancel);
	REQUIRE(progress.isVisible());
	REQUIRE(first_cancel->isVisible());

	juce::Button* const cancel_button =
		dynamic_cast<juce::Button*>(first_cancel);
	REQUIRE(cancel_button != nullptr);
	REQUIRE(static_cast<bool>(cancel_button->onClick));
	cancel_button->onClick();
	REQUIRE(cancellation_count.load(std::memory_order_acquire) == 1U);
	progress.update_model(shuba::ui::ShellOperationProgressModel{});
	REQUIRE_FALSE(progress.isVisible());
}

TEST_CASE("JI3 preview badges use shaped localized text widths within bounds",
		  "[ji3][localization][layout][preview-badge]") {
	juce::ScopedJuceInitialiser_GUI juce_initialiser;
	const shuba::localization::Localization english_localization =
		shuba::localization::make_localization(
			shuba::localization::Language::English, {});
	const shuba::localization::Localization russian_localization =
		shuba::localization::make_localization(
			shuba::localization::Language::Russian,
			shuba::localization::embedded_russian_catalog());
	const juce::FontOptions badge_font{11.5f, juce::Font::bold};
	const juce::String english_text =
		shuba::ui::juce_text(english_localization.text(
			shuba::localization::MessageId::PreviewStateStaged));
	const juce::String russian_text =
		shuba::ui::juce_text(russian_localization.text(
			shuba::localization::MessageId::PreviewStateStaged));
	const juce::String long_english_text{"Staged preview label"};
	const juce::String long_russian_text =
		shuba::ui::juce_text("Подготовленный предпросмотр");
	const float english_width =
		shuba::ui::shaped_text_width(english_text, badge_font);
	const float russian_width =
		shuba::ui::shaped_text_width(russian_text, badge_font);
	const float long_english_width =
		shuba::ui::shaped_text_width(long_english_text, badge_font);
	const float long_russian_width =
		shuba::ui::shaped_text_width(long_russian_text, badge_font);
	REQUIRE(english_width > 0.0f);
	REQUIRE(russian_width > 0.0f);
	REQUIRE(long_english_width > english_width);
	REQUIRE(long_russian_width > russian_width);

	const int wide_container_width = 448;
	const int expected_english_width =
		static_cast<int>(std::ceil(long_english_width)) + 18;
	const int expected_russian_width =
		static_cast<int>(std::ceil(long_russian_width)) + 18;
	REQUIRE(
		shuba::ui::preview_badge_width(long_english_text, wide_container_width)
		== std::max(68, expected_english_width));
	REQUIRE(
		shuba::ui::preview_badge_width(long_russian_text, wide_container_width)
		== std::max(68, expected_russian_width));

	const int narrow_container_width = 40;
	const int narrow_badge_width	 = shuba::ui::preview_badge_width(
		long_russian_text, narrow_container_width);
	REQUIRE(narrow_badge_width == narrow_container_width - 12);
	const juce::Rectangle<int> container{0, 0, narrow_container_width, 25};
	juce::Rectangle<int> badge_source = container;
	const juce::Rectangle<int> narrow_badge =
		badge_source.removeFromRight(narrow_badge_width).reduced(4, 3);
	REQUIRE(container.contains(narrow_badge));
}

}	 // namespace
