#pragma once

#include <raylib.h>
#include <optional>
#include <string>
#include <vector>
#include "../../bank_simulator.h"

struct TellerPopup {
	int tellerIndex;
	std::string text;
	std::string detail;
	Color color;
	float age;
};

class GameSimulation {
private:
	std::optional<Font> labelFont;
	std::optional<Font> tellerFont;
	std::optional<Font> customerFont;
	float turnTimer;
	std::vector<TellerPopup> popups;
	Font getLabelFont();
	Font getTellerFont();
	Font getCustomerFont();
	Rectangle getTellerColumn(int index);
	float getTurnDuration();
	void applyTurn(const TurnResult& result);
	void drawTeller(const Teller& teller);
	void drawQueue(const Teller& teller);
	void drawOutsideRow(const char* label, const CustomerQueue& queue, Color color, float y);
	void drawPopups();
	void drawReport();
	void drawTellerTooltip();
	Rectangle getBoothRect(int index);
	const TellerPopup* findPopup(int tellerIndex);
public:
	BankSimulator bank;
	bool simulatedAtLeastOnce;
	bool paused;
	float playbackSpeed;
	GameSimulation();
	bool isRunning();
	bool isFinished();
	void begin(int tellerCount, int initialCustomers, int maxCustomers);
	void togglePause();
	void skipToEnd();
	void increaseSpeed();
	void decreaseSpeed();
	void draw();
	void update(float dt);
	void unload();
};
