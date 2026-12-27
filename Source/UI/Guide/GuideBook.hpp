#pragma once

#include "Localization/MessageId.hpp"
#include "UI/AppShell/State.hpp"
#include "UI/Session/CatalogSessionState.hpp"
#include "UI/View/GuideTarget.hpp"
#include "UI/View/Primitives/Icons.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
#include <string_view>
#include <vector>

namespace shuba::localization {
class Localization;
}

namespace shuba::ui {
enum class GuideTopic : std::uint8_t {
	Overview,
	NewItem,
	NewStorage,
	Find,
	Organize,
	Edit,
	Photos,
	Sell,
	Archive,
	Backup,
	Recovery,
	Earlier,
	Fix,
	Work,
	StorageFind,
	Settings,
	Count,
};

enum class GuidePage : std::uint8_t {
	Catalog,
	Add,
	ItemForm,
	StorageForm,
	Filters,
	StorageFilters,
	Storages,
	Storage,
	Item,
	EditItem,
	Pending,
	PendingStorage,
	Viewer,
	DeletePhoto,
	Listing,
	Finance,
	EditStorage,
	More,
	Backup,
	Review,
	ReviewRisk,
	Warning,
	Damaged,
	IssueList,
	SafeMode,
	History,
	HistoryEmpty,
	ReviewLocal,
	ReviewLocalRisk,
	Discard,
	ClearTags,
	ClearDraft,
	PhotoUnavailable,
	MissingName,
	MissingClass,
	MissingTag,
	InvalidDate,
	CurrencyError,
	AmountError,
	OptionalWarning,
	ArchiveWarning,
	WorkingPhotos,
	WorkingZip,
	Installing,
	Settings,
	Quality,
	SettingsDiscard,
	Other,
};

struct GuideStep final {
	GuidePage page;
	GuideTarget target;
	localization::MessageId title;
	localization::MessageId body;
};

struct GuideChapter final {
	GuideTopic topic{};
	Icon icon{};
	localization::MessageId title{};
	std::span<const GuideStep> steps;
};

struct GuidePosition final {
	GuideTopic topic{GuideTopic::Overview};
	std::size_t step{};
	friend bool operator==(const GuidePosition&,
						   const GuidePosition&) = default;
};

[[nodiscard]] std::span<const GuideChapter> guide_chapters();
[[nodiscard]] const GuideChapter& guide_chapter(GuideTopic topic);
[[nodiscard]] GuidePosition guide_entry(
	GuidePage page, const std::function<bool(GuideTarget)>& available = {});
[[nodiscard]] std::vector<GuidePosition> find_guide_steps(
	const localization::Localization& localization, std::string_view query);
[[nodiscard]] bool show_first_run_guide(
	const CatalogSessionState& session) noexcept;
[[nodiscard]] GuidePage guide_page(const CatalogSessionState& session,
								   const RouteState& route,
								   const CatalogFilterState& filters,
								   const ItemFormState& item_form,
								   const StorageFormState& storage_form,
								   const PhotoDisplayState& photo_display,
								   const BackupState& backup,
								   bool save_warning = false) noexcept;
[[nodiscard]] bool same_guide_screen(GuidePage step, GuidePage live) noexcept;
}	 // namespace shuba::ui
