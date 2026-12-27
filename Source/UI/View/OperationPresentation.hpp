#pragma once

#include "UI/View/Primitives/OperationProgress.hpp"

namespace shuba::localization {
class Localization;
}

namespace shuba::ui {
struct OperationState;

[[nodiscard]] ShellOperationProgressModel operation_progress_model(
	const OperationState& operation,
	const localization::Localization& localization);
}	 // namespace shuba::ui
