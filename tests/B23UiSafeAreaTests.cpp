#include "UI/AppShell/ChromeComponent.hpp"
#include "UI/View/Primitives/Palette.hpp"
#include "UI/View/SafeArea.hpp"

#include "Localization/EmbeddedCatalog.hpp"
#include "Localization/Facade.hpp"

#include <catch2/catch_test_macros.hpp>

namespace {
void require_visible_chrome_inside(shuba::ui::ChromeComponent& chrome,
								   const juce::Rectangle<int>& safe_bounds,
								   const juce::Rectangle<int>& content) {
	for (int index = 0; index < chrome.getNumChildComponents(); ++index) {
		const juce::Component* child = chrome.getChildComponent(index);
		if (child->isVisible()) {
			CAPTURE(index, child->getName(), child->getBounds().toString());
			REQUIRE_FALSE(child->getBounds().isEmpty());
			REQUIRE(safe_bounds.contains(child->getBounds()));
			REQUIRE_FALSE(content.intersects(child->getBounds()));
			if (dynamic_cast<const juce::Button*>(child) != nullptr) {
				CHECK(child->getHeight() >= 44);
				CHECK(child->getWidth() >= 44);
				CHECK(child->getTitle().isNotEmpty());
			}
			for (int other = index + 1; other < chrome.getNumChildComponents();
				 ++other) {
				const auto* sibling = chrome.getChildComponent(other);
				if (!sibling->isVisible())
					continue;
				CAPTURE(sibling->getName(), sibling->getBounds().toString());
				REQUIRE_FALSE(
					child->getBounds().intersects(sibling->getBounds()));
			}
		}
	}
}
}	 // namespace

TEST_CASE("B23 fullscreen safe area applies top and bottom in portrait") {
	const juce::Rectangle<int> fullscreen_bounds{0, 0, 720, 1512};
	const shuba::ui::FullscreenSafeAreaInsets insets =
		shuba::ui::make_fullscreen_safe_area_insets(
			juce::BorderSize<int>{32, 0, 48, 0});

	const juce::Rectangle<int> content_bounds =
		shuba::ui::apply_fullscreen_safe_area(fullscreen_bounds, insets);

	REQUIRE(content_bounds == juce::Rectangle<int>{0, 32, 720, 1432});
}

TEST_CASE("B23 fullscreen safe area applies all reported landscape insets") {
	const juce::Rectangle<int> fullscreen_bounds{0, 0, 360, 780};
	const shuba::ui::FullscreenSafeAreaInsets insets =
		shuba::ui::make_fullscreen_safe_area_insets(
			juce::BorderSize<int>{24, 6, 96, 8});

	const juce::Rectangle<int> content_bounds =
		shuba::ui::apply_fullscreen_safe_area(fullscreen_bounds, insets);

	REQUIRE(content_bounds == juce::Rectangle<int>{6, 24, 346, 660});
}

TEST_CASE("B23 fullscreen safe area clamps oversized display insets") {
	const juce::Rectangle<int> compact_bounds{10, 20, 80, 40};
	const shuba::ui::FullscreenSafeAreaInsets insets{
		.top = 100, .left = 100, .bottom = 100, .right = 100};

	const juce::Rectangle<int> content_bounds =
		shuba::ui::apply_fullscreen_safe_area(compact_bounds, insets);

	REQUIRE(content_bounds == juce::Rectangle<int>{89, 59, 1, 1});
}

TEST_CASE("B23 fullscreen safe area handles bottom edge cases") {
	const juce::Rectangle<int> fullscreen_bounds{12, 18, 360, 780};

	SECTION("zero bottom inset preserves height") {
		const juce::Rectangle<int> content_bounds =
			shuba::ui::apply_fullscreen_safe_area(
				fullscreen_bounds,
				shuba::ui::FullscreenSafeAreaInsets{.top = 24});
		REQUIRE(content_bounds == juce::Rectangle<int>{12, 42, 360, 756});
	}

	SECTION("gesture inset is subtracted exactly") {
		const juce::Rectangle<int> content_bounds =
			shuba::ui::apply_fullscreen_safe_area(
				fullscreen_bounds,
				shuba::ui::FullscreenSafeAreaInsets{.bottom = 24});
		REQUIRE(content_bounds == juce::Rectangle<int>{12, 18, 360, 756});
	}

	SECTION("three-button inset is subtracted exactly") {
		const juce::Rectangle<int> content_bounds =
			shuba::ui::apply_fullscreen_safe_area(
				fullscreen_bounds,
				shuba::ui::FullscreenSafeAreaInsets{.bottom = 96});
		REQUIRE(content_bounds == juce::Rectangle<int>{12, 18, 360, 684});
	}

	SECTION("negative insets clamp to zero") {
		const juce::Rectangle<int> content_bounds =
			shuba::ui::apply_fullscreen_safe_area(
				fullscreen_bounds,
				shuba::ui::FullscreenSafeAreaInsets{
					.top = -1, .left = -2, .bottom = -3, .right = -4});
		REQUIRE(content_bounds == fullscreen_bounds);
	}

	SECTION("empty bounds remain empty") {
		const juce::Rectangle<int> empty_bounds{12, 18, 0, 780};
		REQUIRE(shuba::ui::apply_fullscreen_safe_area(
					empty_bounds,
					shuba::ui::FullscreenSafeAreaInsets{
						.top = 1, .left = 2, .bottom = 3, .right = 4})
				== empty_bounds);
	}
}

TEST_CASE(
	"B23 shell controls stay inside insets without overlapping content or each "
	"other") {
	using namespace shuba;
	using Destination = ui::RootDestination;
	juce::ScopedJuceInitialiser_GUI juce_initialiser;
	for (const auto language :
		 {localization::Language::English, localization::Language::Russian}) {
		auto loc = localization::make_localization(
			language, localization::embedded_russian_catalog());
		ui::ChromeComponent chrome{{}, loc};
		for (const juce::Rectangle<int> safe :
			 {juce::Rectangle<int>{11, 40, 270, 492},
			  juce::Rectangle<int>{8, 24, 344, 660},
			  juce::Rectangle<int>{24, 8, 684, 328}}) {
			CAPTURE(safe.toString());
			chrome.setBounds(safe.expanded(50));
			for (auto* child : chrome.getChildren())
				if (auto* editor = dynamic_cast<juce::TextEditor*>(child))
					editor->setText("camera", juce::dontSendNotification);

			for (auto destination :
				 {Destination::Catalog, Destination::Storages, Destination::Add,
				  Destination::More, Destination::ItemDetail,
				  Destination::StorageDetail, Destination::PhotoViewer,
				  Destination::ItemForm, Destination::StorageForm,
				  Destination::BackupRecovery, Destination::Settings}) {
				CAPTURE(static_cast<int>(destination));
				for (const bool alternate : {false, true}) {
					const bool filters =
						(destination == Destination::Catalog
						 || destination == Destination::Storages)
						&& alternate;
					const bool fatal =
						destination == Destination::BackupRecovery && alternate;
					chrome.update_model(
						{.destination		  = destination,
						 .title				  = ui::juce_text(loc.text(
							   localization::MessageId::TitleBackupRecovery)),
						 .demo_catalog_active = alternate,
						 .catalog_draft_result_count =
							 ui::juce_text(loc.result_count(523)),
						 .session_fatal				   = fatal,
						 .catalog_filter_panel_visible = filters});
					const auto content = chrome.layout_shell(safe);
					REQUIRE(safe.contains(content));
					REQUIRE(content.getHeight() >= safe.getHeight() / 2);
					const bool search =
						(destination == Destination::Catalog
						 || destination == Destination::Storages)
						&& !filters;
					CHECK(content.getY() >= safe.getY() + (search ? 88 : 44));
					if (destination == Destination::PhotoViewer || fatal)
						CHECK(content.getBottom() == safe.getBottom());
					else
						CHECK(content.getBottom() <= safe.getBottom() - 48);
					require_visible_chrome_inside(chrome, safe, content);
				}
			}
		}
	}
}

TEST_CASE(
	"B23 shell has independent search resets and a single contextual back "
	"action") {
	using namespace shuba;
	using Destination = ui::RootDestination;
	using Message	  = localization::MessageId;
	juce::ScopedJuceInitialiser_GUI juce_initialiser;
	auto loc =
		localization::make_localization(localization::Language::English, {});
	int back_count	= 0;
	int close_count = 0;
	ui::ChromeComponent chrome{{.catalog_close_filters = [&] { ++close_count; },
								.back				   = [&] { ++back_count; }},
							   loc};
	const juce::Rectangle<int> bounds{10, 10, 340, 620};
	chrome.update_model({.destination = Destination::Catalog});
	(void)chrome.layout_shell(bounds);
	for (auto* child : chrome.getChildren())
		if (auto* editor = dynamic_cast<juce::TextEditor*>(child))
			editor->setText(editor->isVisible() ? "coat" : "wardrobe",
							juce::dontSendNotification);
	CHECK(chrome.catalog_query() == "coat");
	CHECK(chrome.storage_query() == "wardrobe");
	chrome.clear_catalog_query_without_notification();
	CHECK(chrome.catalog_query().empty());
	CHECK(chrome.storage_query() == "wardrobe");
	chrome.clear_storage_query_without_notification();
	CHECK(chrome.storage_query().empty());
	const auto click = [&](Message id) {
		for (auto* child : chrome.getChildren()) {
			auto* button = dynamic_cast<juce::Button*>(child);
			if (button && button->isVisible()
				&& button->getTitle() == ui::juce_text(loc.text(id))) {
				REQUIRE(button->onClick);
				button->onClick();
				return true;
			}
		}
		return false;
	};
	chrome.update_model({.destination				   = Destination::Catalog,
						 .catalog_filter_panel_visible = true});
	(void)chrome.layout_shell(bounds);
	REQUIRE(click(Message::Close));
	CHECK(close_count == 1);
	CHECK(back_count == 0);
	chrome.update_model({.destination				   = Destination::Storages,
						 .catalog_filter_panel_visible = true});
	(void)chrome.layout_shell(bounds);
	CHECK_FALSE(click(Message::NavigationCatalog));
	REQUIRE(click(Message::Close));
	CHECK(close_count == 2);
	CHECK(back_count == 0);
	chrome.update_model({.destination = Destination::ItemDetail});
	(void)chrome.layout_shell(bounds);
	REQUIRE(click(Message::Back));
	CHECK(close_count == 2);
	CHECK(back_count == 1);
	chrome.update_model(
		{.destination = Destination::BackupRecovery, .session_fatal = true});
	(void)chrome.layout_shell(bounds);
	CHECK_FALSE(click(Message::Back));
	for (bool fatal : {false, true}) {
		chrome.update_model({.destination	   = Destination::BackupRecovery,
							 .session_fatal	   = fatal,
							 .reviewing_backup = true});
		for (const auto area : {juce::Rectangle<int>{0, 0, 320, 568},
								juce::Rectangle<int>{0, 0, 640, 300}}) {
			auto content = chrome.layout_shell(area);
			require_visible_chrome_inside(chrome, area, content);
			CHECK(click(Message::Back));
			CHECK_FALSE(click(Message::NavigationCatalog));
			CHECK_FALSE(click(Message::NavigationMore));
		}
	}
	CHECK(back_count == 5);
}

TEST_CASE("A discard review keeps Back and Help without form actions",
		  "[b23][forms][discard]") {
	using namespace shuba;
	using Destination = ui::RootDestination;
	using Message	  = localization::MessageId;
	juce::ScopedJuceInitialiser_GUI juce_initialiser;
	for (auto language :
		 {localization::Language::English, localization::Language::Russian}) {
		auto loc = localization::make_localization(language, {});
		ui::ChromeComponent chrome{{}, loc};
		const juce::Rectangle<int> safe{0, 0, 320, 530};
		for (auto dest : {Destination::ItemForm, Destination::StorageForm}) {
			chrome.update_model({.destination = dest, .save_warning = true});
			const auto form = chrome.layout_shell(safe);
			CHECK(form.getBottom() <= safe.getBottom() - 48);
			const auto visible = [&](Message id) {
				return std::ranges::any_of(chrome.getChildren(),
										   [&](const auto* child) {
					return child->isVisible()
						   && child->getTitle() == ui::juce_text(loc.text(id));
				});
			};
			CHECK(visible(Message::FormsSaveAnyway));
			CHECK(visible(Message::Cancel));
			chrome.update_model({.destination		= dest,
								 .reviewing_discard = true,
								 .save_warning		= true});
			const auto review = chrome.layout_shell(safe);
			CHECK(review.getBottom() == safe.getBottom());
			CHECK(visible(Message::Back));
			CHECK(visible(Message::GuideOpen));
			CHECK_FALSE(visible(Message::Cancel));
			CHECK_FALSE(visible(Message::FormsSaveAnyway));
			require_visible_chrome_inside(chrome, safe, review);
		}
	}
}
