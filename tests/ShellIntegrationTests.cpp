#include "B02TestSupport.hpp"
#include "Localization/EmbeddedCatalog.hpp"
#include "Platform/LinuxFakes.hpp"
#include "UI/AppShell/Component.hpp"
#include "UI/Guide/GuideOverlay.hpp"
#include "UI/Session/CatalogStartupSession.hpp"
#include "UI/View/Primitives/Palette.hpp"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <utility>

namespace {
using namespace shuba;
using Message = localization::MessageId;

struct ShellFixture final {
	juce::ScopedJuceInitialiser_GUI gui;
	core::RandomIdentifierSource identifiers;
	core::ManualClock clock{core::EpochMilliseconds{10000}};
	test_support::b02::FakePathProvider files =
		test_support::b02::FakePathProvider::create_under_system_temp(
			"shuba-guide-" + identifiers.next_stable_identifier().value());
	platform::LinuxFakePathProvider paths{files.root()};
	platform::NoOpAndroidPreviousExitService previous;
	platform::MarkerInternalPhotoCodec codec;
	localization::Localization loc = localization::make_localization(
		localization::Language::English,
		localization::embedded_russian_catalog());
	ui::Component::PlatformServices services{
		.internal_photo_codec		   = codec,
		.path_provider				   = paths,
		.android_previous_exit_service = previous,
		.localization				   = loc,
		.app_version				   = "test",
		.platform_name				   = "host"};

	ui::CatalogSessionState load() {
		return ui::load_catalog_session({paths, identifiers, clock, false});
	}

	[[nodiscard]] std::map<std::string, std::string> snapshot() const {
		std::map<std::string, std::string> result;
		for (const auto& entry :
			 std::filesystem::recursive_directory_iterator(files.root())) {
			if (!entry.is_regular_file())
				continue;
			std::ifstream input(entry.path(), std::ios::binary);
			result.emplace(
				entry.path().string(),
				std::string{std::istreambuf_iterator<char>(input), {}});
		}
		return result;
	}

	void press(juce::Component& parent, Message message) {
		const auto text	 = ui::juce_text(loc.text(message));
		const auto visit = [&](auto&& self,
							   juce::Component& component) -> juce::Button* {
			for (auto* child : component.getChildren()) {
				if (!child->isVisible())
					continue;
				if (auto* button = dynamic_cast<juce::Button*>(child);
					button && button->getButtonText() == text)
					return button;
				if (auto* match = self(self, *child))
					return match;
			}
			return nullptr;
		};
		CAPTURE(text.toStdString());
		auto* button = visit(visit, parent);
		REQUIRE(button);
		REQUIRE(button->isEnabled());
		const auto action = button->onClick;
		REQUIRE(action);
		action();
	}
};

ui::GuideOverlay* active_guide(ui::Component& shell) {
	for (auto* child : shell.getChildren())
		if (auto* guide = dynamic_cast<ui::GuideOverlay*>(child);
			guide && guide->isVisible())
			return guide;
	return nullptr;
}

TEST_CASE(
	"A new catalog gets one automatic tour and every topic is safe to replay "
	"from More",
	"[ui][shell][guide]") {
	ShellFixture fixture;
	{
		auto session = fixture.load();
		REQUIRE(session.initialized_empty_catalog);
		ui::Component shell(std::move(session), fixture.services);
		shell.setSize(360, 680);
		auto* guide = active_guide(shell);
		REQUIRE(guide != nullptr);
		const auto original = fixture.snapshot();
		REQUIRE_FALSE(original.empty());
		const auto count =
			ui::guide_chapter(ui::GuideTopic::Overview).steps.size();
		for (std::size_t step = 0; step < count; ++step) {
			CAPTURE(step);
			CHECK(guide->position()
				  == ui::GuidePosition{ui::GuideTopic::Overview, step});
			CHECK_FALSE(guide->current_layout().example);
			fixture.press(*guide, step + 1 == count ? Message::GuideDone
													: Message::GuideNext);
		}
		CHECK_FALSE(active_guide(shell));
		CHECK(fixture.snapshot() == original);
	}
	auto session = fixture.load();
	CHECK_FALSE(session.initialized_empty_catalog);
	REQUIRE(session.repository.items.empty());
	REQUIRE(session.repository.storages.empty());
	ui::Component shell(std::move(session), fixture.services);
	shell.setSize(320, 568);
	REQUIRE_FALSE(active_guide(shell));
	fixture.press(shell, Message::NavigationMore);
	fixture.press(shell, Message::GuideIndex);
	auto* guide = active_guide(shell);
	REQUIRE(guide != nullptr);
	REQUIRE(guide->showing_index());
	const auto original = fixture.snapshot();
	for (const auto& chapter : ui::guide_chapters()) {
		CAPTURE(fixture.loc.text(chapter.title));
		fixture.press(*guide, chapter.title);
		CHECK(guide->position() == ui::GuidePosition{chapter.topic, 0});
		for (std::size_t step = 1; step < chapter.steps.size(); ++step)
			fixture.press(*guide, Message::GuideNext);
		CHECK(guide->position().step == chapter.steps.size() - 1);
		fixture.press(*guide, Message::GuideIndex);
	}
	REQUIRE(shell.handle_system_back());
	CHECK_FALSE(guide->showing_index());
	REQUIRE(shell.handle_system_back());
	CHECK_FALSE(active_guide(shell));
	CHECK(fixture.snapshot() == original);
}

TEST_CASE(
	"Back closes contextual help before it can cancel an edit or leave a "
	"filter panel",
	"[ui][shell][guide]") {
	ShellFixture fixture;
	ui::Component shell(fixture.load(), fixture.services);
	shell.setSize(360, 680);
	REQUIRE(shell.handle_system_back());
	fixture.press(shell, Message::Filters);
	fixture.press(shell, Message::GuideOpen);
	REQUIRE(active_guide(shell) != nullptr);
	CHECK(active_guide(shell)->position().topic == ui::GuideTopic::Find);
	REQUIRE(shell.handle_system_back());
	CHECK_FALSE(active_guide(shell));
	fixture.press(shell, Message::Close);
	fixture.press(shell, Message::NavigationAdd);
	fixture.press(shell, Message::TitleAddItem);
	auto* field = ui::find_guide_target(shell, ui::GuideTarget::Name);
	REQUIRE(field);
	juce::Component* editor = nullptr;
	for (auto* control : field->getChildren())
		if (dynamic_cast<juce::TextEditor*>(control))
			editor = control;
	auto* name = dynamic_cast<juce::TextEditor*>(editor);
	REQUIRE(name);
	name->setText("My unsaved jacket", false);
	fixture.press(shell, Message::GuideOpen);
	REQUIRE(active_guide(shell) != nullptr);
	CHECK(active_guide(shell)->position().topic == ui::GuideTopic::NewItem);
	shell.setSize(670, 330);
	shell.handle_application_suspended();
	shell.handle_application_resumed();
	REQUIRE(active_guide(shell) != nullptr);
	REQUIRE(shell.handle_system_back());
	CHECK_FALSE(active_guide(shell));
	REQUIRE(shell.handle_system_back());
	fixture.press(shell, Message::FormsContinue);
	CHECK(name->getText() == "My unsaved jacket");
}
}	 // namespace
