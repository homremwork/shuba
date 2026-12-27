#pragma once

#include <juce_graphics/juce_graphics.h>

#include <cstdint>

namespace shuba::ui {
enum class Icon : std::uint8_t {
	None,
	Help,
	Focus,
	Catalog,
	Storage,
	Add,
	More,
	Search,
	Close,
	Filters,
	Sort,
	Back,
	Forward,
	Down,
	Up,
	Check,
	Item,
	Camera,
	Photo,
	BrokenPhoto,
	Edit,
	Archive,
	Warning,
	Export,
	Import,
	Backup,
	Location,
	Tag,
	ZoomIn,
	ZoomOut,
	Fit,
	RotateLeft,
	RotateRight,
	Delete,
	Star,
	Retry,
	History,
	Progress,
	Settings,
};

// Coordinates are in a square 24-unit view box. Rectangular touch targets
// never stretch the symbol.
void draw_icon(juce::Graphics& graphics, Icon icon, juce::Rectangle<float> area,
			   juce::Colour colour);
}	 // namespace shuba::ui
