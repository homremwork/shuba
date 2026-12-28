#include "ScreenHarness.hpp"
#include "UI/AppShell/ChromeComponent.hpp"
#include "UI/Guide/GuideBook.hpp"
#include "UI/Guide/GuideExample.hpp"
#include "UI/Guide/GuideOverlay.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <set>

namespace {
using namespace shuba;
using namespace shuba::ui;
using Page	   = GuidePage;
using Topic	   = GuideTopic;
using Message  = localization::MessageId;
using Language = localization::Language;

TEST_CASE(
	"Only the first launch of a new, usable, empty catalog starts the "
	"walkthrough",
	"[ui][guide]") {
	CatalogSessionState session{
		.source = CatalogSessionStartupSource::InitializedEmptyCatalog,
		.paths	= platform::AppPrivatePaths{},
		.initialized_empty_catalog = true,
		.load_status			   = persistence::CatalogLoadStatus::Normal};
	REQUIRE(show_first_run_guide(session));
	SECTION("Returning to an empty catalog does not replay the walkthrough") {
		session.source = CatalogSessionStartupSource::ExistingCatalog;
	}
	SECTION("A demo catalog keeps its existing welcome path") {
		session.demo_catalog_active = true;
	}
	SECTION("Startup recovery takes priority") {
		session.load_status = persistence::CatalogLoadStatus::Fatal;
	}
	SECTION("Warnings take priority") {
		session.load_status = persistence::CatalogLoadStatus::Degraded;
	}
	SECTION("No app-private paths") {
		session.paths.reset();
	}
	SECTION("A populated catalog stays usable") {
		session.repository.items.push_back(
			{.record = {.id =
							core::StableIdentifier::try_create_file_safe("test")
								.value()}});
	}
	CHECK_FALSE(show_first_run_guide(session));
}

TEST_CASE(
	"All destinations have contextual help including filters, confirmations "
	"and recovery",
	"[ui][guide]") {
	test_support::ScreenHarness screen;
	const auto context = [&] {
		return guide_page(screen.session, screen.route, screen.filters,
						  screen.item, screen.storage, screen.display,
						  screen.backup);
	};
	using D = RootDestination;
	for (const auto [destination, expected] :
		 std::array{std::pair{D::Catalog, Topic::Overview},
					std::pair{D::Storages, Topic::StorageFind},
					std::pair{D::Add, Topic::NewItem},
					std::pair{D::More, Topic::Backup},
					std::pair{D::ItemForm, Topic::NewItem},
					std::pair{D::StorageForm, Topic::NewStorage},
					std::pair{D::ItemDetail, Topic::Edit},
					std::pair{D::StorageDetail, Topic::Organize},
					std::pair{D::PhotoViewer, Topic::Photos},
					std::pair{D::BackupRecovery, Topic::Backup}}) {
		screen.route.destination = destination;
		const auto current		 = guide_entry(context());
		CHECK(current.topic == expected);
		const auto& chapter = guide_chapter(current.topic);
		REQUIRE(current.step < chapter.steps.size());
		CHECK(same_guide_screen(chapter.steps[current.step].page, context()));
	}
	screen.route.destination	 = D::Catalog;
	screen.filters.panel_visible = true;
	CHECK(guide_entry(context()).topic == Topic::Find);
	screen.route.destination = D::Storages;
	CHECK(context() == Page::StorageFilters);
	CHECK(guide_entry(context()).topic == Topic::StorageFind);
	CHECK_FALSE(same_guide_screen(Page::Filters, context()));
	screen.route.destination = D::ItemForm;
	screen.item.mode		 = FormMode::Edit;
	CHECK(guide_entry(context()).topic == Topic::Edit);
	screen.item.finance_expanded = true;
	CHECK(guide_entry(context()).topic == Topic::Sell);
	screen.route.destination = D::StorageForm;
	screen.storage.mode		 = FormMode::Edit;
	CHECK(context() == Page::EditStorage);
	screen.storage.pending_photos.emplace_back();
	screen.storage.photo_deck.staged_selected = true;
	CHECK(context() == Page::PendingStorage);
	CHECK(same_guide_screen(Page::Pending, context()));
	CHECK(same_guide_screen(Page::StorageForm, context()));
	CHECK_FALSE(same_guide_screen(Page::ItemForm, context()));
	CHECK_FALSE(same_guide_screen(Page::Listing, context()));
	CHECK(guide_entry(context()).topic == Topic::Photos);
	screen.storage.photo_deck.confirming_clear = true;
	CHECK(context() == Page::ClearDraft);
	screen.storage.photo_deck.confirming_clear = false;
	screen.storage.confirm_clear_tags		   = true;
	CHECK(context() == Page::ClearTags);
	screen.route.reviewing_discard = true;
	CHECK(context() == Page::Discard);
	screen.route.reviewing_discard = false;
	screen.route.destination	   = D::PhotoViewer;
	screen.route.selected_photo_id =
		core::StableIdentifier::try_create_file_safe("test").value();
	screen.display.displayed_photo_id = screen.route.selected_photo_id;
	CHECK(context() == Page::PhotoUnavailable);
	screen.display.pending_delete_photo_id = screen.route.selected_photo_id;
	CHECK(context() == Page::DeletePhoto);
	screen.route.destination = D::BackupRecovery;
	screen.backup.pending_import_staging.emplace();
	CHECK(context() == Page::Review);
	screen.backup.pending_import_staging.reset();
	screen.session.source = CatalogSessionStartupSource::StartupCrashSafeMode;
	CHECK(context() == Page::SafeMode);
	CHECK(guide_entry(context()).topic == Topic::Recovery);
	screen.backup.history.emplace();
	CHECK(context() == Page::HistoryEmpty);
	CHECK(guide_entry(context()).topic == Topic::Earlier);
	screen.backup.history->copies.emplace_back();
	CHECK(context() == Page::History);
	screen.backup.pending_import_staging.emplace().validation.load_status =
		persistence::CatalogLoadStatus::Degraded;
	CHECK(context() == Page::ReviewLocalRisk);
	CHECK(guide_entry(context()).topic == Topic::Earlier);
	screen.backup.import_warning_acknowledged = true;
	CHECK(context() == Page::ReviewLocal);
	CHECK(same_guide_screen(Page::ReviewLocalRisk, context()));
	CHECK_FALSE(same_guide_screen(Page::Review, context()));
	CHECK(same_guide_screen(Page::Backup, Page::SafeMode));
	CHECK(same_guide_screen(Page::Backup, Page::Damaged));
	screen.route.destination = D::Settings;
	CHECK(context() == Page::Settings);
	CHECK(guide_entry(context()).topic == Topic::Settings);
	screen.route.settings_issue = CatalogSettingsIssue::Quality;
	CHECK(context() == Page::Quality);
	CHECK(same_guide_screen(Page::Settings, context()));
	screen.route.reviewing_discard = true;
	CHECK(context() == Page::SettingsDiscard);
	CHECK_FALSE(same_guide_screen(Page::Settings, context()));
}

TEST_CASE(
	"Every step resolves a visible control in the actual screen renderer in "
	"both languages",
	"[ui][guide]") {
	juce::ScopedJuceInitialiser_GUI gui;
	for (const auto language : {Language::English, Language::Russian}) {
		auto loc = localization::make_localization(
			language, localization::embedded_russian_catalog());
		REQUIRE(loc.initialization().active_language == language);
		std::set<Topic> covered;
		for (const auto& chapter : guide_chapters()) {
			CAPTURE(loc.text(chapter.title));
			CHECK(covered.insert(chapter.topic).second);
			REQUIRE_FALSE(chapter.steps.empty());
			for (const auto& step : chapter.steps) {
				CAPTURE(loc.text(step.title), loc.text(step.body));
				REQUIRE_FALSE(loc.text(step.title).empty());
				REQUIRE_FALSE(loc.text(step.body).empty());
				const auto bounds = language == Language::Russian
										? juce::Rectangle<int>{0, 0, 320, 568}
										: juce::Rectangle<int>{0, 0, 392, 730};
				const auto safe	  = bounds.reduced(10, 18);
				const auto frame  = make_guide_example(step, loc, bounds, safe);
				CAPTURE(frame.highlight.toString().toStdString());
				REQUIRE(frame.image.isValid());
				CHECK(frame.image.getBounds() == bounds);
				CHECK(frame.highlight.getWidth() >= 44);
				CHECK(frame.highlight.getHeight() >= 36);
				CHECK(safe.contains(frame.highlight));
			}
		}
		CHECK(covered.size() == static_cast<std::size_t>(Topic::Count));
	}
}

TEST_CASE("Guide anchors are independent of labels and ignore hidden controls",
		  "[ui][guide]") {
	juce::ScopedJuceInitialiser_GUI gui;
	juce::Component parent;
	juce::TextButton hidden("Save"), impostor("Save"),
		real(juce_text("Сохранить"));
	mark_guide_target(hidden, GuideTarget::Save);
	mark_guide_target(real, GuideTarget::Save);
	parent.addChildComponent(hidden);
	parent.addAndMakeVisible(impostor);
	parent.addAndMakeVisible(real);
	CHECK(find_guide_target(parent, GuideTarget::Save) == &real);
	real.setVisible(false);
	CHECK_FALSE(find_guide_target(parent, GuideTarget::Save));
}
}	 // namespace
namespace {
using namespace shuba;
using namespace shuba::ui;

juce::Button* guide_button(GuideOverlay& overlay, const juce::String& text) {
	auto find = [&](auto&& self, juce::Component& parent) -> juce::Button* {
		for (auto* child : parent.getChildren()) {
			if (!child->isVisible())
				continue;
			if (auto* button = dynamic_cast<juce::Button*>(child);
				button && button->getButtonText() == text)
				return button;
			if (auto* found = self(self, *child))
				return found;
		}
		return nullptr;
	};
	return find(find, overlay);
}

void press_guide_label(GuideOverlay& overlay, const juce::String& text) {
	CAPTURE(text.toStdString());
	auto* button = guide_button(overlay, text);
	REQUIRE(button != nullptr);
	REQUIRE(button->isEnabled());
	auto action = button->onClick;
	REQUIRE(static_cast<bool>(action));
	action();
}

void press_guide_button(GuideOverlay& overlay, localization::Localization& loc,
						localization::MessageId id) {
	const auto text = juce_text(loc.text(id));
	press_guide_label(overlay, text);
}

TEST_CASE(
	"Contextual help prefers a real control without moving the screen behind "
	"the index",
	"[ui][guide][context]") {
	test_support::ScreenHarness screen;
	juce::Component root;
	int reveals = 0;
	GuideOverlay overlay(screen.loc, {.locate = [&](GuideTarget target) {
		++reveals;
		return target == GuideTarget::Edit
				   ? juce::Rectangle<int>{32, 90, 260, 56}
				   : juce::Rectangle<int>{};
	}, .control = [&](GuideTarget target) -> juce::Component* {
		return target == GuideTarget::Edit ? &screen.content : nullptr;
	}});
	root.addChildComponent(overlay);
	root.setSize(340, 620);
	overlay.layout(root.getLocalBounds(), root.getLocalBounds().reduced(10));
	overlay.open(Page::Item, true);
	REQUIRE(overlay.showing_index());
	CHECK(reveals == 0);
	press_guide_button(overlay, screen.loc, Message::GuideHere);
	const auto edit = overlay.position();
	CHECK(edit.topic == Topic::Edit);
	CHECK(guide_chapter(edit.topic).steps[edit.step].target
		  == GuideTarget::Edit);
	CHECK_FALSE(overlay.current_layout().example);
	overlay.show_step(guide_entry(Page::Item));
	CHECK(overlay.current_layout().example);
	overlay.close();
	overlay.open(Page::Item);
	CHECK(overlay.position() == edit);
	CHECK_FALSE(overlay.current_layout().example);
	for (const auto& [page, target] :
		 {std::pair{Page::StorageFilters, GuideTarget::StorageParents},
		  std::pair{Page::Filters, GuideTarget::Statuses},
		  std::pair{Page::PendingStorage, GuideTarget::DraftRemove},
		  std::pair{Page::Pending, GuideTarget::DraftRemove},
		  std::pair{Page::Catalog, GuideTarget::AppliedFilters},
		  std::pair{Page::Storages, GuideTarget::AppliedFilters},
		  std::pair{Page::Catalog, GuideTarget::ResetSearch},
		  std::pair{Page::Storages, GuideTarget::ResetSearch}}) {
		const auto position = guide_entry(
			page,
			[target](GuideTarget available) { return available == target; });
		const auto& step = guide_chapter(position.topic).steps[position.step];
		CHECK(step.target == target);
		CHECK(same_guide_screen(step.page, page));
		CHECK(guide_entry(page, [](GuideTarget) { return false; })
			  == guide_entry(page));
	}
}

TEST_CASE(
	"Guide search covers every step title in both languages and keeps precise "
	"results first",
	"[ui][guide][search]") {
	for (auto language : {Language::English, Language::Russian}) {
		test_support::ScreenHarness screen(language);
		CHECK(find_guide_steps(screen.loc, "   - !").empty());
		CHECK(find_guide_steps(screen.loc, "missing-98242694").empty());
		for (const auto& group : guide_chapters()) {
			for (std::size_t n = 0; n < group.steps.size(); ++n) {
				const auto& step = group.steps[n];
				const auto label = screen.loc.text(step.title);
				CAPTURE(label, n);
				const auto results = find_guide_steps(screen.loc, label);
				REQUIRE_FALSE(results.empty());
				CHECK(std::ranges::find(results, GuidePosition{group.topic, n})
					  != results.end());
				const auto best = results.front();
				CHECK(screen.loc.text(
						  guide_chapter(best.topic).steps[best.step].title)
					  == label);
			}
		}
		const auto results = find_guide_steps(
			screen.loc, language == Language::English ? "  jPeG / COPY "
													  : "  КОПИ / jPeG  ");
		REQUIRE_FALSE(results.empty());
		const auto first = results.front();
		CHECK(first.topic == Topic::Photos);
		CHECK(guide_chapter(first.topic).steps[first.step].target
			  == GuideTarget::PhotoExport);
		const auto first_title_for = [&](std::string_view input) {
			CAPTURE(input);
			const auto list = find_guide_steps(screen.loc, input);
			REQUIRE_FALSE(list.empty());
			const auto top = list.front();
			return guide_chapter(top.topic).steps[top.step].title;
		};
		if (language == Language::Russian) {
			CHECK(first_title_for("как удалить фото")
				  == Message::GuideTitlePhotoDelete);
			CHECK(first_title_for("восстановить")
				  == Message::GuideTitleBackupImport);
			CHECK(first_title_for("продать") == Message::GuideTitleSaleStart);
			for (auto match : find_guide_steps(screen.loc, "тег"))
				CHECK(guide_chapter(match.topic).steps[match.step].target
					  != GuideTarget::Categories);
		} else {
			CHECK(first_title_for("photo jpg")
				  == Message::GuideTitlePhotoExport);
			CHECK(first_title_for("how to sell")
				  == Message::GuideTitleSaleStart);
			CHECK(first_title_for("remove tags")
				  == Message::GuideTitleEditTags);
		}
	}
}

juce::TextEditor* visible_search(juce::Component& parent) {
	for (auto* child : parent.getChildren()) {
		if (!child->isVisible())
			continue;
		if (auto* editor = dynamic_cast<juce::TextEditor*>(child))
			return editor;
		if (auto* found = visible_search(*child))
			return found;
	}
	return nullptr;
}

TEST_CASE(
	"A guide can resume, jump to a step and search without changing the "
	"catalog",
	"[ui][guide][search]") {
	for (auto language : {Language::English, Language::Russian}) {
		test_support::ScreenHarness screen(language);
		GuideOverlay overlay(screen.loc, {});
		const juce::Rectangle<int> bounds{0, 0, 320, 568};
		overlay.layout(bounds, bounds.reduced(10));
		overlay.open(Page::More, true);
		REQUIRE(overlay.showing_index());
		auto* search = visible_search(overlay);
		REQUIRE(search);
		auto edit = [&](const juce::String& value) {
			search->setText(value, juce::dontSendNotification);
			search->onTextChange();
		};
		edit("nonexistent678901");
		REQUIRE(overlay.handle_back());
		CHECK(overlay.showing_index());
		CHECK(search->isEmpty());
		edit("jpeg");
		press_guide_button(overlay, screen.loc, Message::GuideSearchClear);
		REQUIRE(search->isEmpty());
		CHECK(overlay.showing_index());
		edit("jpeg");
		press_guide_button(overlay, screen.loc, Message::GuideTitlePhotoExport);
		const auto position = overlay.position();
		CHECK_FALSE(overlay.showing_index());
		REQUIRE(position.topic == Topic::Photos);
		const auto& photos = guide_chapter(position.topic);
		CHECK(photos.steps[position.step].target == GuideTarget::PhotoExport);
		press_guide_button(overlay, screen.loc, Message::GuideSteps);
		CHECK(overlay.showing_index());
		CHECK_FALSE(visible_search(overlay));
		const auto first_title =
			juce_text(screen.loc.text(photos.steps.front().title));
		press_guide_label(overlay, "1.  " + first_title);
		CHECK(overlay.position() == GuidePosition{Topic::Photos, 0});
		overlay.show_step(position);
		press_guide_button(overlay, screen.loc, Message::GuideSteps);
		overlay.layout({0, 0, 640, 300}, {12, 10, 616, 280});
		press_guide_button(overlay, screen.loc, Message::GuideReturn);
		CHECK_FALSE(overlay.showing_index());
		CHECK(overlay.position() == position);
		press_guide_button(overlay, screen.loc, Message::GuideSteps);
		REQUIRE(overlay.handle_back());
		CHECK(overlay.position() == position);
		press_guide_button(overlay, screen.loc, Message::GuideClose);
		overlay.open(Page::Other, true);
		press_guide_button(overlay, screen.loc, Message::GuideResume);
		CHECK(overlay.position() == position);
		press_guide_button(overlay, screen.loc, Message::GuideIndex);
		REQUIRE(search->isEmpty());
		edit("jpeg");
		REQUIRE(overlay.handle_back());
		CHECK(overlay.showing_index());
		REQUIRE(overlay.handle_back());
		CHECK_FALSE(overlay.showing_index());
		CHECK(overlay.position() == position);
		overlay.close();
	}
}

TEST_CASE(
	"A guide highlights only a live matching page and the full layer consumes "
	"background touches",
	"[ui][guide]") {
	test_support::ScreenHarness screen;
	juce::Component root;
	root.setSize(360, 680);
	root.setVisible(true);
	int dismissals = 0;
	int lookups	   = 0;
	GuideOverlay overlay(screen.loc, {.locate = [&](GuideTarget target) {
		++lookups;
		if (target == GuideTarget::Help)
			return juce::Rectangle<int>{290, 12, 44, 48};
		return juce::Rectangle<int>{};
	}, .dismissed = [&](GuideExit exit) {
		CHECK(exit == GuideExit::RestorePosition);
		++dismissals;
	}});
	root.addChildComponent(overlay);
	overlay.layout(root.getLocalBounds(), root.getLocalBounds().reduced(10));
	CHECK_FALSE(overlay.handle_back());
	overlay.open(Page::Catalog);
	REQUIRE(overlay.isVisible());
	CHECK(lookups == 1);
	auto layout = overlay.current_layout();
	CHECK_FALSE(layout.example);
	CHECK(layout.highlight.contains(310, 36));
	CHECK(root.getComponentAt(layout.highlight.getCentre()) == &overlay);
	CHECK(root.getComponentAt(1, 1) == &overlay);
	press_guide_button(overlay, screen.loc, Message::GuideNext);
	CHECK(overlay.position() == GuidePosition{Topic::Overview, 1});
	CHECK(overlay.current_layout().example);
	press_guide_button(overlay, screen.loc, Message::GuideBack);
	CHECK(overlay.position() == GuidePosition{Topic::Overview, 0});
	press_guide_button(overlay, screen.loc, Message::GuideIndex);
	CHECK(overlay.showing_index());
	CHECK(overlay.handle_back());
	CHECK(overlay.isVisible());
	CHECK_FALSE(overlay.showing_index());
	press_guide_button(overlay, screen.loc, Message::GuideIndex);
	const int prior = lookups;
	press_guide_button(overlay, screen.loc, Message::GuideTopicPhotos);
	CHECK(overlay.position() == GuidePosition{Topic::Photos, 0});
	CHECK(overlay.current_layout().example);
	CHECK(lookups == prior);
	CHECK(overlay.handle_back());
	CHECK_FALSE(overlay.isVisible());
	CHECK_FALSE(overlay.handle_back());
	CHECK(dismissals == 1);
	overlay.open(Page::More, true);
	REQUIRE(overlay.showing_index());
	press_guide_button(overlay, screen.loc, Message::GuideHere);
	CHECK(overlay.position() == guide_entry(Page::More));
	press_guide_button(overlay, screen.loc, Message::GuideClose);
	CHECK(dismissals == 2);
	overlay.open(Page::Catalog);
	overlay.show_step(
		{Topic::Backup, guide_chapter(Topic::Backup).steps.size() - 1});
	press_guide_button(overlay, screen.loc, Message::GuideDone);
	CHECK_FALSE(overlay.isVisible());
	CHECK(dismissals == 3);
}

TEST_CASE(
	"Overlay cards clear the spotlight on narrow, landscape and inset displays",
	"[ui][guide]") {
	test_support::ScreenHarness screen(Language::Russian);
	GuideOverlay overlay(screen.loc, {});
	juce::Component root;
	root.addChildComponent(overlay);
	for (const auto bounds : {juce::Rectangle<int>{0, 0, 320, 568},
							  juce::Rectangle<int>{0, 0, 480, 300},
							  juce::Rectangle<int>{0, 0, 676, 338},
							  juce::Rectangle<int>{0, 0, 390, 844}}) {
		const auto safe = bounds.withTrimmedTop(24).reduced(10, 12);
		root.setSize(bounds.getWidth(), bounds.getHeight());
		overlay.layout(bounds, safe);
		overlay.open(Page::Other);
		for (const auto& group : guide_chapters()) {
			for (std::size_t n = 0; n < group.steps.size(); ++n) {
				CAPTURE(bounds.toString().toStdString(),
						screen.loc.text(group.title), n);
				overlay.show_step({group.topic, n});
				const auto [card, highlight, example] =
					overlay.current_layout();
				CAPTURE(card.toString().toStdString(),
						highlight.toString().toStdString());
				CHECK(example);
				CHECK(safe.contains(card));
				CHECK(safe.contains(highlight));
				CHECK(highlight.getWidth() >= 32);
				CHECK(highlight.getHeight() >= 30);
				CHECK_FALSE(card.intersects(highlight));
				std::vector<juce::Rectangle<int>> buttons;
				for (auto* control : overlay.getChildren()) {
					if (!control->isVisible())
						continue;
					CHECK(card.contains(control->getBounds()));
					if (dynamic_cast<juce::Button*>(control)) {
						CHECK(control->getWidth() >= 44);
						CHECK(control->getHeight() >= 44);
						for (auto previous : buttons)
							CHECK_FALSE(
								previous.intersects(control->getBounds()));
						buttons.push_back(control->getBounds());
					} else if (auto* viewport =
								   dynamic_cast<juce::Viewport*>(control)) {
						CHECK(viewport->getHeight() >= 50);
						REQUIRE(viewport->getViewedComponent() != nullptr);
						CHECK(viewport->getViewedComponent()->getWidth()
							  <= viewport->getViewWidth());
						if (bounds.getHeight() >= 568)
							CHECK(viewport->getViewedComponent()->getHeight()
								  <= viewport->getViewHeight());
					}
				}
				CHECK(buttons.size() == 5);
			}
		}
		overlay.close();
	}
}

TEST_CASE("Show me points at live controls without pressing or blocking them",
		  "[ui][guide][locate]") {
	for (const auto language : {Language::English, Language::Russian}) {
		test_support::ScreenHarness screen(language, 320);
		juce::Component root;
		root.setSize(320, 568);
		root.setVisible(true);
		auto button = std::make_unique<juce::TextButton>("Help");
		root.addAndMakeVisible(*button);
		button->setBounds(256, 12, 44, 48);
		int clicks			= 0;
		button->onClick		= [&] { ++clicks; };
		const auto children = button->getNumChildComponents();
		bool available		= true;
		auto resolve		= [&](GuideTarget target) -> juce::Component* {
			   return target == GuideTarget::Help && available ? button.get()
																   : nullptr;
		};
		auto exit = GuideExit::RestorePosition;
		GuideOverlay overlay(screen.loc, {.locate = [&](GuideTarget target) {
			if (auto* control = resolve(target))
				return control->getBounds();
			return juce::Rectangle<int>{};
		}, .dismissed = [&](GuideExit reason) {
			exit = reason;
		}, .control = resolve});
		root.addChildComponent(overlay);
		overlay.layout(root.getLocalBounds(),
					   root.getLocalBounds().reduced(10));
		overlay.open(Page::Catalog);
		const auto title = juce_text(screen.loc.text(Message::GuideLocate));
		auto* locate	 = guide_button(overlay, title);
		REQUIRE(locate);
		CHECK(locate->getHeight() >= 44);
		CHECK(locate->getWidth() >= 44);
		CHECK(locate->getDescription()
			  == juce_text(screen.loc.text(Message::GuideLocateHint)));
		const auto action = locate->onClick;
		REQUIRE(action);
		action();
		CHECK_FALSE(overlay.isVisible());
		CHECK(exit == GuideExit::KeepHighlight);
		CHECK(clicks == 0);
		REQUIRE(button->getNumChildComponents() == children + 1);
		auto* frame = button->getChildComponent(children);
		CHECK_FALSE(frame->isAccessible());
		CHECK(frame->getBounds() == button->getLocalBounds());
		CHECK(root.getComponentAt(button->getBounds().getCentre())
			  == button.get());
		overlay.open(Page::Catalog);
		CHECK(button->getNumChildComponents() == children);
		press_guide_button(overlay, screen.loc, Message::GuideNext);
		CHECK(overlay.current_layout().example);
		CHECK_FALSE(guide_button(overlay, title));
		action();
		REQUIRE(overlay.isVisible());
		press_guide_button(overlay, screen.loc, Message::GuideIndex);
		CHECK_FALSE(guide_button(overlay, title));
		action();
		CHECK(overlay.isVisible());
		overlay.open(Page::Catalog);
		available = false;
		action();
		REQUIRE(overlay.isVisible());
		CHECK(overlay.current_layout().example);
		CHECK_FALSE(guide_button(overlay, title));
		available = true;
		overlay.open(Page::Catalog);
		action();
		REQUIRE_FALSE(overlay.isVisible());
		CHECK(clicks == 0);
		button.reset();
		overlay.refresh_target();
		overlay.open(Page::Catalog);
		CHECK(overlay.current_layout().example);
	}
}

TEST_CASE(
	"Revealing a long form row can be undone without losing changes to the "
	"draft",
	"[ui][guide]") {
	test_support::ScreenHarness screen(Language::English, 300);
	screen.load({});
	screen.route.destination = RootDestination::ItemForm;
	screen.editors.item_name_editor.setText("Unsaved winter coat", false);
	screen.item.finance_expanded = true;
	screen.draw(&ScreenRenderer::build_item_form_content);
	ChromeComponent chrome({}, screen.loc);
	juce::Viewport viewport;
	viewport.setBounds(10, 65, 300, 440);
	viewport.setViewedComponent(&screen.content, false);
	viewport.setViewPosition(0, 35);
	const auto before = viewport.getViewPositionY();
	GuideOverlay overlay(screen.loc, {.locate = [&](GuideTarget target) {
		return reveal_guide_target(chrome, viewport, target);
	}, .dismissed = [&](GuideExit exit) {
		if (exit == GuideExit::RestorePosition)
			viewport.setViewPosition(0, before);
	}, .control = [&](GuideTarget target) {
		return find_guide_target(screen.content, target);
	}});
	overlay.layout({0, 0, 320, 580}, {10, 10, 300, 560});
	overlay.open(Page::Finance);
	CHECK(viewport.getViewPositionY() > before);
	CHECK_FALSE(overlay.current_layout().example);
	overlay.refresh_target();
	overlay.close();
	CHECK(viewport.getViewPositionY() == before);
	overlay.open(Page::Finance);
	const auto revealed = viewport.getViewPositionY();
	REQUIRE(revealed > before);
	press_guide_button(overlay, screen.loc, Message::GuideLocate);
	REQUIRE_FALSE(overlay.isVisible());
	CHECK(viewport.getViewPositionY() == revealed);
	CHECK(screen.editors.item_name_editor.getText() == "Unsaved winter coat");
	CHECK(screen.item.finance_expanded);
	viewport.setViewedComponent(nullptr, false);
}
}	 // namespace
