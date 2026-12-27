#pragma once

#include "Localization/EmbeddedCatalog.hpp"
#include "Localization/Facade.hpp"
#include "Platform/LinuxFakes.hpp"
#include "UI/AppShell/ContentComponent.hpp"
#include "UI/AppShell/ScreenRenderer.hpp"
#include "UI/View/Primitives/Theme.hpp"

#include <catch2/catch_test_macros.hpp>

#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace shuba::test_support {
struct ScreenHarness final {
	explicit ScreenHarness(
		localization::Language language = localization::Language::English,
		int width						= 300)
		: loc(localization::make_localization(
			  language, localization::embedded_russian_catalog())) {
		content.setLookAndFeel(&theme);
		content.setSize(width, 1);
		session.paths		= platform::AppPrivatePaths{};
		session.load_status = persistence::CatalogLoadStatus::Normal;
	}

	void load(catalog::CatalogRepositoryInput input) {
		session.repository =
			catalog::build_catalog_repository(std::move(input));
		session.search_index = catalog::build_search_index(session.repository);
	}

	void draw(void (ui::ScreenRenderer::*build)()) {
		content.begin_rebuild();
		content.clear_rows();
		renderer.emplace(ui::ScreenRenderer::Dependencies{
			session,
			route,
			filters,
			item,
			storage,
			feedback,
			backup,
			display,
			detail,
			cache,
			ids,
			clock,
			operation,
			loc,
			content,
			editors,
			{[this] { return query; }, [this] { return query; }},
			actions});
		((*renderer).*build)();
		content.end_rebuild();
	}

	template<typename T>
	[[nodiscard]] std::vector<T*> children() {
		std::vector<T*> matches;
		auto visit = [&](auto&& recurse, juce::Component& parent) -> void {
			for (auto* child : parent.getChildren()) {
				if (!child->isVisible())
					continue;
				if (auto* match = dynamic_cast<T*>(child))
					matches.push_back(match);
				recurse(recurse, *child);
			}
		};
		visit(visit, content);
		return matches;
	}

	[[nodiscard]] juce::Button* find(localization::MessageId id) {
		const auto text = ui::juce_text(loc.text(id));
		for (auto* button : children<juce::Button>())
			if (button->getButtonText() == text)
				return button;
		return nullptr;
	}

	void press(localization::MessageId id) {
		CAPTURE(loc.text(id));
		auto* button = find(id);
		REQUIRE(button != nullptr);
		REQUIRE(button->isEnabled());
		REQUIRE(static_cast<bool>(button->onClick));
		const auto action = button->onClick;
		action();
	}

	juce::ScopedJuceInitialiser_GUI gui;
	localization::Localization loc;
	ui::Theme theme;
	platform::ScriptedIdentifierSource ids;
	core::ManualClock clock{core::EpochMilliseconds{10000}};
	ui::CatalogSessionState session;
	ui::RouteState route;
	ui::CatalogFilterState filters;
	ui::ItemFormState item;
	ui::StorageFormState storage;
	ui::FeedbackState feedback;
	ui::BackupState backup;
	ui::PhotoDisplayState display;
	ui::StorageDetailState detail;
	ui::ImagePreviewCache cache;
	ui::OperationState operation;
	ui::FormEditors editors;
	std::string query;
	ui::ScreenRenderer::Actions actions;
	std::optional<ui::ScreenRenderer> renderer;
	ui::ContentComponent content;
};
}	 // namespace shuba::test_support
