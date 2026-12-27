#include "UI/View/Primitives/Icons.hpp"

#include <algorithm>

namespace shuba::ui {
namespace {
void trace_symbol(juce::Path& path, juce::Path& solid, Icon icon) {
	const auto line = [&path](float x1, float y1, float x2, float y2) {
		path.startNewSubPath(x1, y1);
		path.lineTo(x2, y2);
	};
	const auto dot = [&solid](float x, float y, float radius) {
		solid.addEllipse(x - radius, y - radius, radius * 2, radius * 2);
	};
	switch (icon) {
		case Icon::Settings:
			path.addEllipse(8.5f, 8.5f, 7.0f, 7.0f);
			// Eight teeth with a flat tip and rounded stroke joins.
			for (int i = 0; i < 8; ++i) {
				const auto angle = static_cast<float>(i)
								   * juce::MathConstants<float>::pi / 4.0f;
				const auto vertex = [&](float offset, float radius) {
					return juce::Point<float>{12, 12}.getPointOnCircumference(
						radius, angle + offset);
				};
				if (i == 0)
					path.startNewSubPath(vertex(-0.26f, 8));
				else
					path.lineTo(vertex(-0.26f, 8));
				path.lineTo(vertex(-0.14f, 10.5f));
				path.lineTo(vertex(0.14f, 10.5f));
				path.lineTo(vertex(0.26f, 8));
			}
			path.closeSubPath();
			break;
		case Icon::Progress:
			path.addRoundedRectangle(2, 8, 20, 8, 4);
			solid.addRoundedRectangle(4.5f, 10.5f, 9.0f, 3.0f, 1.5f);
			break;
		case Icon::History:
		case Icon::Retry:
		case Icon::RotateLeft:
		case Icon::RotateRight:
			line(4, 4, 4, 10);
			path.lineTo(10, 10);
			path.startNewSubPath(4, 10);
			path.cubicTo(5, 5, 10, 2, 15, 4);
			path.cubicTo(22, 6, 23, 16, 17, 20);
			path.cubicTo(12, 23, 6, 21, 4, 16);
			if (icon == Icon::History) {
				line(12, 8, 12, 13);
				path.lineTo(15, 15);
			}
			if (icon == Icon::RotateRight)
				path.applyTransform(
					juce::AffineTransform::scale(-1, 1).translated(24, 0));
			break;
		case Icon::Star:
			path.addStar({12, 12}, 5, 5.2f, 10.5f);
			break;
		case Icon::Delete:
			line(3, 6, 21, 6);
			line(9, 6, 9, 3);
			path.lineTo(15, 3);
			path.lineTo(15, 6);
			line(5, 6, 6.5f, 21);
			path.lineTo(17.5f, 21);
			path.lineTo(19, 6);
			line(10, 10, 10, 17);
			line(14, 10, 14, 17);
			break;
		case Icon::None:
			break;
		case Icon::Focus:
			line(8, 3, 3, 3);
			path.lineTo(3, 8);
			line(16, 3, 21, 3);
			path.lineTo(21, 8);
			line(8, 21, 3, 21);
			path.lineTo(3, 16);
			line(16, 21, 21, 21);
			path.lineTo(21, 16);
			dot(12, 12, 3);
			break;
		case Icon::Help:
			path.addEllipse(2.5f, 2.5f, 19, 19);
			path.startNewSubPath(9, 9);
			path.cubicTo(9.3f, 5.6f, 15.2f, 5.7f, 15.2f, 9.1f);
			path.cubicTo(15.2f, 11.3f, 12, 11.3f, 12, 13.3f);
			dot(12, 16.9f, 1.1f);
			break;
		case Icon::Catalog:
			for (float x : {3.0f, 13.5f})
				for (float y : {3.0f, 13.5f})
					path.addRoundedRectangle(x, y, 7.5f, 7.5f, 1.8f);
			break;
		case Icon::Storage:
			line(12, 2, 21, 7);
			path.lineTo(21, 17);
			path.lineTo(12, 22);
			path.lineTo(3, 17);
			path.lineTo(3, 7);
			path.closeSubPath();
			line(3, 7, 12, 12);
			path.lineTo(21, 7);
			line(12, 12, 12, 22);
			line(7.5f, 4.5f, 16.5f, 9.5f);
			path.lineTo(16.5f, 13);
			break;
		case Icon::Add:
			line(4, 12, 20, 12);
			line(12, 4, 12, 20);
			break;
		case Icon::More:
			for (float x : {4.5f, 12.0f, 19.5f})
				dot(x, 12, 1.8f);
			break;
		case Icon::Search:
		case Icon::ZoomIn:
		case Icon::ZoomOut:
			path.addEllipse(3, 3, 14.5f, 14.5f);
			line(15.5f, 15.5f, 21, 21);
			if (icon != Icon::Search)
				line(7.25f, 10.25f, 13.25f, 10.25f);
			if (icon == Icon::ZoomIn)
				line(10.25f, 7.25f, 10.25f, 13.25f);
			break;
		case Icon::Close:
			line(5, 5, 19, 19);
			line(19, 5, 5, 19);
			break;
		case Icon::Filters:
			line(2.5f, 7, 12, 7);
			line(17, 7, 21.5f, 7);
			path.addEllipse(12, 4.5f, 5, 5);
			line(2.5f, 17, 7, 17);
			line(12, 17, 21.5f, 17);
			path.addEllipse(7, 14.5f, 5, 5);
			break;
		case Icon::Sort:
			line(3, 5, 16, 5);
			line(3, 11, 12, 11);
			line(3, 17, 8, 17);
			line(17, 10, 17, 21);
			line(13, 17, 17, 21);
			path.lineTo(21, 17);
			break;
		case Icon::Back:
			line(20, 12, 4, 12);
			line(11, 5, 4, 12);
			path.lineTo(11, 19);
			break;
		case Icon::Forward:
			line(9, 5, 16, 12);
			path.lineTo(9, 19);
			break;
		case Icon::Down:
			line(5, 9, 12, 16);
			path.lineTo(19, 9);
			break;
		case Icon::Up:
			line(5, 15, 12, 8);
			path.lineTo(19, 15);
			break;
		case Icon::Check:
			line(4, 12, 9, 17);
			path.lineTo(20, 6);
			break;
		case Icon::Item:
			path.startNewSubPath(9, 6);
			path.cubicTo(9, 1.8f, 15, 1.8f, 15, 6);
			path.quadraticTo(15, 8, 12, 9.5f);
			path.lineTo(12, 11);
			path.lineTo(21, 17);
			path.quadraticTo(23, 19, 20, 19);
			path.lineTo(4, 19);
			path.quadraticTo(1, 19, 3, 17);
			path.lineTo(12, 11);
			break;
		case Icon::Camera:
			line(2, 9, 2, 17.5f);
			path.quadraticTo(2, 20, 4.5f, 20);
			path.lineTo(19.5f, 20);
			path.quadraticTo(22, 20, 22, 17.5f);
			path.lineTo(22, 9);
			path.quadraticTo(22, 7, 20, 7);
			path.lineTo(17, 7);
			path.lineTo(15, 4);
			path.lineTo(9, 4);
			path.lineTo(7, 7);
			path.lineTo(4, 7);
			path.quadraticTo(2, 7, 2, 9);
			path.addEllipse(8, 9, 8, 8);
			break;
		case Icon::Photo:
		case Icon::BrokenPhoto:
			path.addRoundedRectangle(3, 4, 18, 16, 2.5f);
			line(4, 18, 9, 13);
			path.lineTo(12, 16);
			path.lineTo(17, 11);
			path.lineTo(21, 15);
			dot(8, 9, 1.55f);
			if (icon == Icon::BrokenPhoto)
				line(2, 2, 22, 22);
			break;
		case Icon::Edit:
			line(4, 15, 16.5f, 2.5f);
			path.lineTo(21.5f, 7.5f);
			path.lineTo(9, 20);
			path.lineTo(3, 21);
			path.closeSubPath();
			line(13.5f, 5.5f, 18.5f, 10.5f);
			break;
		case Icon::Archive:
			path.addRoundedRectangle(2, 4, 20, 5, 1.25f);
			line(4, 9, 4, 20);
			path.lineTo(20, 20);
			path.lineTo(20, 9);
			line(9, 13, 15, 13);
			break;
		case Icon::Warning:
			path.addEllipse(2.5f, 2.5f, 19, 19);
			line(12, 7, 12, 13);
			dot(12, 16.5f, 1.2f);
			break;
		case Icon::Export:
		case Icon::Import:
			line(3, 15, 3, 20);
			path.lineTo(21, 20);
			path.lineTo(21, 15);
			line(12, 3, 12, 15);
			if (icon == Icon::Export) {
				line(7, 8, 12, 3);
				path.lineTo(17, 8);
			} else {
				line(7, 10, 12, 15);
				path.lineTo(17, 10);
			}
			break;
		case Icon::Backup:
			line(12, 2, 20, 5);
			path.lineTo(20, 11);
			path.quadraticTo(20, 18, 12, 22);
			path.quadraticTo(4, 18, 4, 11);
			path.lineTo(4, 5);
			path.closeSubPath();
			line(8.5f, 11.5f, 11, 14);
			path.lineTo(15.5f, 9.5f);
			break;
		case Icon::Location:
			path.startNewSubPath(12, 22);
			path.cubicTo(9, 19, 4, 14, 4, 10);
			path.cubicTo(4, -0.5f, 20, -0.5f, 20, 10);
			path.quadraticTo(20, 14, 12, 22);
			path.addEllipse(9, 7, 6, 6);
			break;
		case Icon::Tag:
			line(3, 3, 12, 3);
			path.lineTo(22, 13);
			path.lineTo(13, 22);
			path.lineTo(3, 12);
			path.closeSubPath();
			dot(8, 8, 1.5f);
			break;
		case Icon::Fit:
			for (float x : {4.0f, 20.0f})
				for (float y : {4.0f, 20.0f}) {
					line(x, y < 12 ? 9 : 15, x, y);
					path.lineTo(x < 12 ? 9 : 15, y);
				}
			break;
	}
}
}	 // namespace

void draw_icon(juce::Graphics& graphics, Icon icon, juce::Rectangle<float> area,
			   juce::Colour colour) {
	if (area.isEmpty() || icon == Icon::None)
		return;
	const float side	 = std::min(area.getWidth(), area.getHeight());
	const float scale	 = side / 24.0f;
	const auto transform = juce::AffineTransform::scale(scale).translated(
		area.getCentreX() - side * 0.5f, area.getCentreY() - side * 0.5f);
	juce::Path path;
	juce::Path solid;
	trace_symbol(path, solid, icon);
	graphics.setColour(colour);
	if (!path.isEmpty()) {
		path.applyTransform(transform);
		graphics.strokePath(
			path, juce::PathStrokeType{std::max(1.35f, 1.85f * scale),
									   juce::PathStrokeType::curved,
									   juce::PathStrokeType::rounded});
	}
	if (!solid.isEmpty())
		graphics.fillPath(solid, transform);
}
}	 // namespace shuba::ui
