#pragma once

#include <raylib.h>
#include "embedded_resources.hpp"

namespace GameFonts {
	inline const EmbeddedResource* const UBUNTU_LIGHT = FindEmbeddedResource("fonts/Ubuntu-Light.ttf");
}

namespace GameGuiStyles {
	inline const EmbeddedResource* const DARK = FindEmbeddedResource("guistyles/style_dark.rgs");
}

namespace GameLayout {
	constexpr const int STATUS_BAR_HEIGHT = 32;
	constexpr const int SIMULATION_TOP = 222;
}

namespace GameColors {
	constexpr const Color BACKGROUND = { 45, 45, 45, 255 };
	constexpr const Color PREFERENTIAL = { 196, 150, 40, 255 };
	constexpr const Color REGULAR = { 55, 105, 165, 255 };
	constexpr const Color DEPOSIT = { 100, 205, 120, 255 };
	constexpr const Color WITHDRAWAL = { 235, 120, 95, 255 };
	constexpr const Color REJECTED = { 230, 60, 60, 255 };
}
