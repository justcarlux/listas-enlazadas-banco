#pragma once

#include <raylib.h>
#include <optional>
#include "integer_input_box.hpp"
#include "game_simulation.hpp"

class GameControls {
private:
	std::optional<Font> controlsFont;
	Font getControlsFont();
public:
	IntegerInputBox tellersInputBox;
	IntegerInputBox initialCustomersInputBox;
	IntegerInputBox maxCustomersInputBox;
	GameControls();
	void draw(GameSimulation* simulation);
	void unload();
};
