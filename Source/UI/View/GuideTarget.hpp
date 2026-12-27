#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <cstdint>

namespace shuba::ui {
// Stable, language-independent anchors. Never resolve a highlight by comparing
// user text (names, tags, notes) to translated labels.
enum class GuideTarget : std::uint8_t {
	Help,
	Add,
	Storages,
	Search,
	More,
	NewItem,
	StartWithPhotos,
	AddLocation,
	Name,
	Classification,
	AddPhotos,
	AssignStorage,
	Status,
	Tags,
	Save,
	NewStorage,
	Location,
	Sort,
	Filters,
	Categories,
	Statuses,
	FilterStorage,
	PhotoFilter,
	Apply,
	StorageFilters,
	Record,
	AddHere,
	AddNested,
	Scope,
	Edit,
	StorageLink,
	Notes,
	Cancel,
	Pending,
	PhotoResult,
	DraftMain,
	DraftRemove,
	DraftClear,
	Carousel,
	Zoom,
	Rotate,
	SetMain,
	PhotoExport,
	PhotoInfo,
	PhotoDelete,
	KeepPhoto,
	Listing,
	ListedDate,
	AskingPrice,
	Finance,
	SalePrice,
	Profit,
	Archive,
	Archived,
	Recovery,
	Export,
	Import,
	Review,
	CancelImport,
	AcknowledgeImport,
	Replace,
	Warning,
	Report,
	Diagnostics,
	Retry,
	FindLocal,
	LocalCopy,
	EmptyLocal,
};

inline void mark_guide_target(juce::Component& component, GuideTarget target) {
	component.setComponentID("guide." + juce::String(static_cast<int>(target)));
}

[[nodiscard]] juce::Component* find_guide_target(juce::Component& root,
												 GuideTarget target);
}	 // namespace shuba::ui
