#include "game_controls.hpp"
#include <raygui.h>
#include "../game_globals.hpp"

constexpr const int STROKE_WIDTH = 2;
constexpr const int CONTROLS_TEXT_SIZE = 18;
constexpr const float INPUT_X = 350;
constexpr const float INPUT_WIDTH = 130;
constexpr const float INPUT_HEIGHT = 25;
constexpr const float BUTTONS_Y = 180;

GameControls::GameControls() :
	tellersInputBox({ INPUT_X, 85, INPUT_WIDTH, INPUT_HEIGHT }, CONTROLS_TEXT_SIZE, 5, 2, 8),
	initialCustomersInputBox({ INPUT_X, 115, INPUT_WIDTH, INPUT_HEIGHT }, CONTROLS_TEXT_SIZE, 60, 1, 200),
	maxCustomersInputBox({ INPUT_X, 145, INPUT_WIDTH, INPUT_HEIGHT }, CONTROLS_TEXT_SIZE, 200, 1, 2000) {
}

Font GameControls::getControlsFont() {
	if (!this->controlsFont.has_value()) {
		this->controlsFont = LoadFontFromMemory(".ttf", GameFonts::UBUNTU_LIGHT->data, GameFonts::UBUNTU_LIGHT->size, CONTROLS_TEXT_SIZE, nullptr, 250);
	}
	return *this->controlsFont;
}

void GameControls::draw(GameSimulation* simulation) {
	int renderWidth = GetRenderWidth();
	Font controlsFont = this->getControlsFont();

	DrawRectangle(0, 75, renderWidth, STROKE_WIDTH, WHITE);

	DrawTextEx(controlsFont, "Ingrese la cantidad de cajas: ", { 10, 85 + 3 }, CONTROLS_TEXT_SIZE, 0, WHITE);
	this->tellersInputBox.draw();

	DrawTextEx(controlsFont, "Ingrese la cantidad de clientes iniciales: ", { 10, 115 + 3 }, CONTROLS_TEXT_SIZE, 0, WHITE);
	this->initialCustomersInputBox.draw();

	DrawTextEx(controlsFont, "Ingrese el total máximo de clientes: ", { 10, 145 + 3 }, CONTROLS_TEXT_SIZE, 0, WHITE);
	this->maxCustomersInputBox.draw();

	bool customersInOrder = this->maxCustomersInputBox.value >= this->initialCustomersInputBox.value;
	if (this->maxCustomersInputBox.currentValueValid && this->initialCustomersInputBox.currentValueValid && !customersInOrder) {
		DrawTextEx(controlsFont, "Debe ser mayor o igual a los clientes iniciales.", { INPUT_X + INPUT_WIDTH + 10, 145 + 4 }, CONTROLS_TEXT_SIZE, 0, RED);
	}

	bool canSimulate = this->tellersInputBox.currentValueValid &&
		this->initialCustomersInputBox.currentValueValid &&
		this->maxCustomersInputBox.currentValueValid &&
		customersInOrder;

	GuiSetFont(controlsFont);
	GuiSetStyle(DEFAULT, TEXT_SIZE, CONTROLS_TEXT_SIZE);

	if (!canSimulate) GuiDisable();
	if (GuiButton({ 10, BUTTONS_Y, 190, 30 }, "Empezar simulación")) {
		simulation->begin(
			this->tellersInputBox.value,
			this->initialCustomersInputBox.value,
			this->maxCustomersInputBox.value
		);
	}
	if (!canSimulate) GuiEnable();

	bool running = simulation->isRunning();
	if (!running) GuiDisable();
	if (GuiButton({ 210, BUTTONS_Y, 130, 30 }, simulation->paused ? "Reanudar" : "Pausar")) {
		simulation->togglePause();
	}
	if (GuiButton({ 350, BUTTONS_Y, 130, 30 }, "Ir al final")) {
		simulation->skipToEnd();
	}
	if (!running) GuiEnable();

	if (this->tellersInputBox.currentValueValid) {
		int tellers = this->tellersInputBox.value;
		DrawTextEx(
			controlsFont,
			TextFormat("Cajas preferenciales (30%%): %d | Normales: %d", BankSimulator::preferentialTellerCount(tellers), tellers - BankSimulator::preferentialTellerCount(tellers)),
			{ 500, BUTTONS_Y + 6 }, CONTROLS_TEXT_SIZE, 0, WHITE
		);
	}

	DrawRectangle(0, GameLayout::SIMULATION_TOP - STROKE_WIDTH, renderWidth, STROKE_WIDTH, WHITE);
}

void GameControls::unload() {
	this->tellersInputBox.unload();
	this->initialCustomersInputBox.unload();
	this->maxCustomersInputBox.unload();
	if (this->controlsFont.has_value()) {
		UnloadFont(*this->controlsFont);
	}
}
