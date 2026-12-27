#pragma once

#include "UI/AppShell/State.hpp"
#include "UI/View/Primitives/Icons.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <string>

namespace shuba::localization {
class Localization;
}

namespace shuba::ui {
class ChromeComponent final : public juce::Component {
public:
	struct Callbacks final {
		std::function<void()> catalog_search_changed;
		std::function<void()> storage_search_changed;
		std::function<void()> catalog_clear;
		std::function<void()> catalog_filter;
		std::function<void()> catalog_apply_filters;
		std::function<void()> catalog_clear_filters;
		std::function<void()> catalog_close_filters;
		std::function<void()> storage_clear;
		std::function<void()> back;
		std::function<void()> guide;
		std::function<void()> form_cancel;
		std::function<void()> form_save;
		std::function<void()> select_catalog;
		std::function<void()> select_storages;
		std::function<void()> select_add;
		std::function<void()> select_more;
	};

	struct Model final {
		RootDestination destination{RootDestination::Catalog};
		FormMode item_form_mode{FormMode::Create};
		FormMode storage_form_mode{FormMode::Create};
		juce::String title;
		bool demo_catalog_active{};
		juce::String catalog_draft_result_count;
		bool session_fatal{};
		bool shell_operation_active{};
		bool catalog_filters_active{};
		bool catalog_filter_panel_visible{};
		bool reviewing_discard{};
		bool save_warning{};
		bool form_confirmation{};
		bool reviewing_backup{};
	};

	ChromeComponent(Callbacks callbacks,
					localization::Localization& localization_value);

	void update_model(const Model& model);
	[[nodiscard]] juce::Rectangle<int> layout_shell(
		juce::Rectangle<int> bounds);
	[[nodiscard]] std::string catalog_query() const;
	[[nodiscard]] std::string storage_query() const;
	void clear_catalog_query_without_notification();
	void clear_storage_query_without_notification();
	void use_catalog_query_for_storages();
	[[nodiscard]] bool release_search_focus();

	void paint(juce::Graphics& graphics) override;

private:
	enum class ButtonStyle : std::uint8_t { Navigation, Plain, Filter };
	class SymbolButton final : public juce::TextButton {
	public:
		SymbolButton(Icon icon_value, ButtonStyle style_value);
		void paintButton(juce::Graphics& graphics, bool highlighted,
						 bool down) override;

	private:
		Icon icon;
		ButtonStyle style;
	};
	void focusOfChildComponentChanged(FocusChangeType) override;
	void layout_search();
	void update_search(juce::TextEditor& editor,
					   const juce::String& placeholder,
					   std::function<void()> changed);

	Callbacks callbacks;
	localization::Localization& localization;
	Model current_model;
	juce::Label title_label;
	juce::Rectangle<int> search_bounds;
	juce::Rectangle<int> navigation_bounds;
	juce::Rectangle<int> demo_bounds;
	juce::String demo_label;
	juce::Label catalog_draft_count_label;
	juce::TextEditor catalog_search_editor;
	juce::TextEditor storage_search_editor;
	SymbolButton guide_button{Icon::Help, ButtonStyle::Plain};
	SymbolButton back_button{Icon::Back, ButtonStyle::Plain};
	SymbolButton catalog_clear_button{Icon::Close, ButtonStyle::Plain};
	SymbolButton storage_clear_button{Icon::Close, ButtonStyle::Plain};
	SymbolButton catalog_filter_button{Icon::Filters, ButtonStyle::Filter};
	juce::TextButton catalog_apply_filters_button;
	juce::TextButton catalog_clear_filters_button;
	juce::TextButton form_cancel_button;
	juce::TextButton form_save_button;
	SymbolButton catalog_nav_button{Icon::Catalog, ButtonStyle::Navigation};
	SymbolButton storages_nav_button{Icon::Storage, ButtonStyle::Navigation};
	SymbolButton add_nav_button{Icon::Add, ButtonStyle::Navigation};
	SymbolButton more_nav_button{Icon::More, ButtonStyle::Navigation};
};
}	 // namespace shuba::ui
