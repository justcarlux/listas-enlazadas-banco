#include "game_simulation.hpp"
#include <algorithm>
#include <utility>
#include "../game_globals.hpp"

constexpr const int LABEL_TEXT_SIZE = 18;
constexpr const int TELLER_TEXT_SIZE = 16;
constexpr const int CUSTOMER_TEXT_SIZE = 12;
constexpr const float SIMULATION_MARGIN_X = 10.0f;
constexpr const float COLUMN_GAP = 8.0f;
constexpr const float BOOTH_TOP = GameLayout::SIMULATION_TOP + 10.0f;
constexpr const float BOOTH_HEIGHT = 66.0f;
constexpr const float BOOTH_ACCENT_HEIGHT = 4.0f;
constexpr const float QUEUE_TOP = BOOTH_TOP + BOOTH_HEIGHT + 8.0f;
constexpr const float CUSTOMER_HEIGHT = 13.0f;
constexpr const float CUSTOMER_GAP = 1.0f;
constexpr const float CUSTOMER_PADDING = 4.0f;
constexpr const float COUNTER_DOT_RADIUS = 3.5f;
constexpr const float COUNTER_DOT_SPACING = 10.0f;
constexpr const float OUTSIDE_DOTS_X = 210.0f;
constexpr const float OUTSIDE_DOT_RADIUS = 5.0f;
constexpr const float OUTSIDE_DOT_SPACING = 13.0f;
constexpr const float OUTSIDE_ROW_HEIGHT = 28.0f;
constexpr const float POPUP_DURATION = 1.2f;
constexpr const float POPUP_RISE = 14.0f;
constexpr const float POPUP_PADDING = 6.0f;
constexpr const float REPORT_ROW_HEIGHT = 22.0f;
constexpr const float BASE_TURN_DURATION = 0.6f;
constexpr const float MIN_PLAYBACK_SPEED = 0.5f;
constexpr const float MAX_PLAYBACK_SPEED = 10.0f;
constexpr const Color BOOTH_COLOR = { 60, 60, 60, 255 };
constexpr const Color BOOTH_BORDER_COLOR = { 110, 110, 110, 255 };
constexpr const Color SECONDARY_TEXT_COLOR = { 180, 180, 180, 255 };
constexpr const Color PREFERENTIAL_TEXT_COLOR = { 30, 30, 30, 255 };
constexpr const Color POPUP_COLOR = { 25, 25, 25, 230 };
constexpr const Color REPORT_COLOR = { 35, 35, 35, 255 };
constexpr const Color TOOLTIP_COLOR = { 25, 25, 25, 240 };
constexpr const float TOOLTIP_PADDING = 8.0f;
constexpr const float TOOLTIP_OFFSET = 14.0f;

GameSimulation::GameSimulation() :
	turnTimer(0), simulatedAtLeastOnce(false), paused(false), playbackSpeed(1.0f) {}

Font GameSimulation::getLabelFont() {
	if (!this->labelFont.has_value()) {
		this->labelFont = LoadFontFromMemory(".ttf", GameFonts::UBUNTU_LIGHT->data, GameFonts::UBUNTU_LIGHT->size, LABEL_TEXT_SIZE, nullptr, 250);
	}
	return *this->labelFont;
}

Font GameSimulation::getTellerFont() {
	if (!this->tellerFont.has_value()) {
		this->tellerFont = LoadFontFromMemory(".ttf", GameFonts::UBUNTU_LIGHT->data, GameFonts::UBUNTU_LIGHT->size, TELLER_TEXT_SIZE, nullptr, 250);
	}
	return *this->tellerFont;
}

Font GameSimulation::getCustomerFont() {
	if (!this->customerFont.has_value()) {
		this->customerFont = LoadFontFromMemory(".ttf", GameFonts::UBUNTU_LIGHT->data, GameFonts::UBUNTU_LIGHT->size, CUSTOMER_TEXT_SIZE, nullptr, 250);
	}
	return *this->customerFont;
}

bool GameSimulation::isRunning() {
	return this->simulatedAtLeastOnce && !this->bank.isFinished();
}

bool GameSimulation::isFinished() {
	return this->simulatedAtLeastOnce && this->bank.isFinished();
}

void GameSimulation::begin(int tellerCount, int initialCustomers, int maxCustomers) {
	this->simulatedAtLeastOnce = true;
	this->paused = false;
	this->turnTimer = 0.0f;
	this->popups.clear();
	this->bank.begin(tellerCount, initialCustomers, maxCustomers);
}

void GameSimulation::togglePause() {
	this->paused = !this->paused;
}

void GameSimulation::skipToEnd() {
	while (!this->bank.isFinished()) {
		this->bank.step();
	}
	this->popups.clear();
	this->paused = false;
}

void GameSimulation::increaseSpeed() {
	this->playbackSpeed = std::min(MAX_PLAYBACK_SPEED, this->playbackSpeed + 0.5f);
}

void GameSimulation::decreaseSpeed() {
	this->playbackSpeed = std::max(MIN_PLAYBACK_SPEED, this->playbackSpeed - 0.5f);
}

float GameSimulation::getTurnDuration() {
	return BASE_TURN_DURATION / this->playbackSpeed;
}

Rectangle GameSimulation::getTellerColumn(int index) {
	int count = (int)this->bank.tellers.size();
	float available = GetRenderWidth() - SIMULATION_MARGIN_X * 2.0f - COLUMN_GAP * (count - 1);
	float width = available / count;
	float x = SIMULATION_MARGIN_X + index * (width + COLUMN_GAP);
	return { x, BOOTH_TOP, width, BankRules::MAX_QUEUE_SIZE * (CUSTOMER_HEIGHT + CUSTOMER_GAP) };
}

Rectangle GameSimulation::getBoothRect(int index) {
	Rectangle column = this->getTellerColumn(index);
	return { column.x, BOOTH_TOP, column.width, BOOTH_HEIGHT };
}

const TellerPopup* GameSimulation::findPopup(int tellerIndex) {
	for (const TellerPopup& popup : this->popups) {
		if (popup.tellerIndex == tellerIndex) return &popup;
	}
	return nullptr;
}

void GameSimulation::applyTurn(const TurnResult& result) {
	if (result.outcome == TurnOutcome::Idle) return;

	TellerPopup popup;
	popup.tellerIndex = result.tellerIndex;
	popup.age = 0.0f;

	if (result.outcome == TurnOutcome::Rejected) {
		popup.text = TextFormat("Rechazado -$%.2f", result.amount);
		popup.color = GameColors::REJECTED;
	}
	else if (result.operation == OperationType::Deposit) {
		popup.text = TextFormat("+$%.2f", result.amount);
		popup.color = GameColors::DEPOSIT;
	}
	else {
		popup.text = TextFormat("-$%.2f", result.amount);
		popup.color = GameColors::WITHDRAWAL;
	}

	popup.detail = TextFormat("#%d (%s)", result.customerId, result.customerPreferential ? "P" : "N");
	if (result.sourceTellerIndex != result.tellerIndex) {
		popup.detail += TextFormat(" de la caja %d", result.sourceTellerIndex + 1);
	}
	if (result.postponedCustomerId >= 0) {
		popup.detail += TextFormat(", adelantado a #%d", result.postponedCustomerId);
	}

	this->popups.erase(
		std::remove_if(this->popups.begin(), this->popups.end(), [&](const TellerPopup& other) { return other.tellerIndex == popup.tellerIndex; }),
		this->popups.end()
	);
	this->popups.push_back(popup);
}

void GameSimulation::drawTeller(const Teller& teller) {
	Rectangle booth = this->getBoothRect(teller.index);
	Color accent = teller.preferential ? GameColors::PREFERENTIAL : GameColors::REGULAR;

	DrawRectangleRec(booth, BOOTH_COLOR);
	DrawRectangleRec({ booth.x, booth.y, booth.width, BOOTH_ACCENT_HEIGHT }, accent);

	const TellerPopup* popup = this->isRunning() ? this->findPopup(teller.index) : nullptr;
	if (popup) {
		DrawRectangleLinesEx(booth, 2, Fade(popup->color, 1.0f - popup->age / POPUP_DURATION));
	}
	else {
		DrawRectangleLinesEx(booth, 1, BOOTH_BORDER_COLOR);
	}

	Font font = this->getTellerFont();
	DrawTextEx(font, TextFormat("Caja %d (%s)", teller.index + 1, teller.preferential ? "P" : "N"), { booth.x + 6, booth.y + 8 }, TELLER_TEXT_SIZE, 0, WHITE);
	DrawTextEx(font, TextFormat("$%.2f", teller.cash), { booth.x + 6, booth.y + 27 }, TELLER_TEXT_SIZE, 0, WHITE);
	DrawTextEx(font, TextFormat("D:%d R:%d X:%d", teller.deposits, teller.withdrawals, teller.rejections), { booth.x + 6, booth.y + 46 }, TELLER_TEXT_SIZE, 0, SECONDARY_TEXT_COLOR);

	if (teller.preferential) return;

	int filled = std::min(teller.servedSincePreferential, BankRules::REGULAR_TURNS_PER_PREFERENTIAL);
	for (int k = 0; k < BankRules::REGULAR_TURNS_PER_PREFERENTIAL; ++k) {
		float x = booth.x + booth.width - 10 - (BankRules::REGULAR_TURNS_PER_PREFERENTIAL - 1 - k) * COUNTER_DOT_SPACING;
		float y = booth.y + 16;
		if (k < filled) DrawCircleV({ x, y }, COUNTER_DOT_RADIUS, GameColors::PREFERENTIAL);
		else DrawCircleLinesV({ x, y }, COUNTER_DOT_RADIUS, SECONDARY_TEXT_COLOR);
	}
}

void GameSimulation::drawQueue(const Teller& teller) {
	Rectangle column = this->getTellerColumn(teller.index);
	Font font = this->getCustomerFont();

	float y = QUEUE_TOP;
	for (Customer* customer = teller.queue.head; customer; customer = customer->next) {
		Rectangle chip = { column.x + CUSTOMER_PADDING, y, column.width - CUSTOMER_PADDING * 2, CUSTOMER_HEIGHT };
		Color textColor = customer->preferential ? PREFERENTIAL_TEXT_COLOR : WHITE;
		DrawRectangleRec(chip, customer->preferential ? GameColors::PREFERENTIAL : GameColors::REGULAR);
		if (customer == teller.queue.head) {
			DrawRectangleLinesEx(chip, 1, WHITE);
		}

		DrawTextEx(font, TextFormat("#%d", customer->id), { chip.x + 4, chip.y + 0.5f }, CUSTOMER_TEXT_SIZE, 0, textColor);
		const char* amount = TextFormat("%s%.0f", customer->operation == OperationType::Deposit ? "+" : "-", customer->amount);
		Vector2 amountSize = MeasureTextEx(font, amount, CUSTOMER_TEXT_SIZE, 0);
		DrawTextEx(font, amount, { chip.x + chip.width - 4 - amountSize.x, chip.y + 0.5f }, CUSTOMER_TEXT_SIZE, 0, textColor);

		y += CUSTOMER_HEIGHT + CUSTOMER_GAP;
	}

	Font countFont = this->getTellerFont();
	const char* count = TextFormat("%d/%d", teller.queue.size, BankRules::MAX_QUEUE_SIZE);
	Vector2 countSize = MeasureTextEx(countFont, count, TELLER_TEXT_SIZE, 0);
	float countY = QUEUE_TOP + column.height + 2;
	DrawTextEx(countFont, count, { column.x + (column.width - countSize.x) / 2.0f, countY }, TELLER_TEXT_SIZE, 0, SECONDARY_TEXT_COLOR);
}

void GameSimulation::drawOutsideRow(const char* label, const CustomerQueue& queue, Color color, float y) {
	Font font = this->getTellerFont();
	DrawTextEx(font, TextFormat("%s: %d", label, queue.size), { SIMULATION_MARGIN_X, y }, TELLER_TEXT_SIZE, 0, WHITE);

	float x = OUTSIDE_DOTS_X;
	float maxX = GetRenderWidth() - 60.0f;
	int drawn = 0;
	for (Customer* customer = queue.head; customer && x <= maxX; customer = customer->next) {
		DrawCircleV({ x, y + TELLER_TEXT_SIZE / 2.0f }, OUTSIDE_DOT_RADIUS, color);
		x += OUTSIDE_DOT_SPACING;
		drawn++;
	}
	if (drawn < queue.size) {
		DrawTextEx(font, TextFormat("+%d", queue.size - drawn), { x, y }, TELLER_TEXT_SIZE, 0, SECONDARY_TEXT_COLOR);
	}
}

void GameSimulation::drawPopups() {
	Font font = this->getTellerFont();
	Font detailFont = this->getCustomerFont();
	int renderWidth = GetRenderWidth();

	for (const TellerPopup& popup : this->popups) {
		float t = std::clamp(popup.age / POPUP_DURATION, 0.0f, 1.0f);
		float alpha = 1.0f - t * t;

		Vector2 textSize = MeasureTextEx(font, popup.text.c_str(), TELLER_TEXT_SIZE, 0);
		Vector2 detailSize = MeasureTextEx(detailFont, popup.detail.c_str(), CUSTOMER_TEXT_SIZE, 0);
		float width = std::max(textSize.x, detailSize.x) + POPUP_PADDING * 2;
		float height = TELLER_TEXT_SIZE + CUSTOMER_TEXT_SIZE + POPUP_PADDING * 2;

		Rectangle column = this->getTellerColumn(popup.tellerIndex);
		float x = std::clamp(column.x + (column.width - width) / 2.0f, 2.0f, renderWidth - width - 2.0f);
		float y = QUEUE_TOP + POPUP_RISE * (1.0f - t);

		DrawRectangleRounded({ x, y, width, height }, 0.3f, 6, Fade(POPUP_COLOR, alpha));
		DrawTextEx(font, popup.text.c_str(), { x + (width - textSize.x) / 2.0f, y + POPUP_PADDING }, TELLER_TEXT_SIZE, 0, Fade(popup.color, alpha));
		DrawTextEx(detailFont, popup.detail.c_str(), { x + (width - detailSize.x) / 2.0f, y + POPUP_PADDING + TELLER_TEXT_SIZE }, CUSTOMER_TEXT_SIZE, 0, Fade(WHITE, alpha));
	}
}

void GameSimulation::drawReport() {
	Font font = this->getLabelFont();
	int renderWidth = GetRenderWidth();
	int tellerCount = (int)this->bank.tellers.size();

	float height = 50 + (tellerCount + 1) * REPORT_ROW_HEIGHT + 16 + 4 * (REPORT_ROW_HEIGHT + 2) + 10;
	Rectangle panel = { SIMULATION_MARGIN_X, QUEUE_TOP, renderWidth - SIMULATION_MARGIN_X * 2, height };
	DrawRectangleRec(panel, REPORT_COLOR);
	DrawRectangleLinesEx(panel, 1, BOOTH_BORDER_COLOR);

	float x = panel.x + 16;
	float y = panel.y + 12;
	DrawTextEx(font, "Reporte final", { x, y }, LABEL_TEXT_SIZE, 0, WHITE);
	y += 32;

	const char* headers[] = { "Caja", "Tipo", "#Dep", "Depositado", "#Ret", "Retirado", "#Rech", "En caja" };
	const float columns[] = { 0, 70, 160, 240, 400, 480, 640, 730 };
	for (int i = 0; i < 8; ++i) {
		DrawTextEx(font, headers[i], { x + columns[i], y }, LABEL_TEXT_SIZE, 0, SECONDARY_TEXT_COLOR);
	}
	y += REPORT_ROW_HEIGHT;

	for (const Teller& teller : this->bank.tellers) {
		DrawTextEx(font, TextFormat("%d", teller.index + 1), { x + columns[0], y }, LABEL_TEXT_SIZE, 0, WHITE);
		DrawTextEx(font, teller.preferential ? "PREF" : "NORM", { x + columns[1], y }, LABEL_TEXT_SIZE, 0, teller.preferential ? GameColors::PREFERENTIAL : WHITE);
		DrawTextEx(font, TextFormat("%d", teller.deposits), { x + columns[2], y }, LABEL_TEXT_SIZE, 0, WHITE);
		DrawTextEx(font, TextFormat("%.2f", teller.totalDeposited), { x + columns[3], y }, LABEL_TEXT_SIZE, 0, GameColors::DEPOSIT);
		DrawTextEx(font, TextFormat("%d", teller.withdrawals), { x + columns[4], y }, LABEL_TEXT_SIZE, 0, WHITE);
		DrawTextEx(font, TextFormat("%.2f", teller.totalWithdrawn), { x + columns[5], y }, LABEL_TEXT_SIZE, 0, GameColors::WITHDRAWAL);
		DrawTextEx(font, TextFormat("%d", teller.rejections), { x + columns[6], y }, LABEL_TEXT_SIZE, 0, teller.rejections > 0 ? GameColors::REJECTED : WHITE);
		DrawTextEx(font, TextFormat("%.2f", teller.cash), { x + columns[7], y }, LABEL_TEXT_SIZE, 0, WHITE);
		y += REPORT_ROW_HEIGHT;
	}

	y += 6;
	DrawRectangle((int)x, (int)y, (int)(panel.width - 32), 1, BOOTH_BORDER_COLOR);
	y += 10;

	double deposited = this->bank.totalDeposited();
	double withdrawn = this->bank.totalWithdrawn();
	double cash = this->bank.totalCash();

	DrawTextEx(font, TextFormat("Clientes generados: %d | Atendidos: %d | Rechazados: %d | Rondas: %d",
		this->bank.generatedCustomers, this->bank.servedCustomers, this->bank.rejectedCustomers, this->bank.round),
		{ x, y }, LABEL_TEXT_SIZE, 0, WHITE);
	y += REPORT_ROW_HEIGHT + 2;
	DrawTextEx(font, TextFormat("Total depositado: $%.2f | Total retirado: $%.2f", deposited, withdrawn), { x, y }, LABEL_TEXT_SIZE, 0, WHITE);
	y += REPORT_ROW_HEIGHT + 2;
	DrawTextEx(font, TextFormat("Dinero en cajas: $%.2f | Dinero en bóveda: $%.2f (inicial $%.2f)", cash, this->bank.vault, BankRules::INITIAL_VAULT), { x, y }, LABEL_TEXT_SIZE, 0, WHITE);
	y += REPORT_ROW_HEIGHT + 2;
	DrawTextEx(font, TextFormat("Comprobación: bóveda inicial + depósitos - retiros = $%.2f (bóveda + cajas = $%.2f)",
		BankRules::INITIAL_VAULT + deposited - withdrawn, this->bank.vault + cash),
		{ x, y }, LABEL_TEXT_SIZE, 0, SECONDARY_TEXT_COLOR);
}

void GameSimulation::drawTellerTooltip() {
	Vector2 mousePos = GetMousePosition();
	const Teller* hovered = nullptr;
	for (const Teller& teller : this->bank.tellers) {
		if (CheckCollisionPointRec(mousePos, this->getBoothRect(teller.index))) {
			hovered = &teller;
			break;
		}
	}
	if (!hovered) return;

	std::vector<std::pair<std::string, Color>> lines;
	lines.push_back({ TextFormat("Caja %d - %s", hovered->index + 1, hovered->preferential ? "Preferencial" : "Normal"), WHITE });
	lines.push_back({ TextFormat("D - Depósitos: %d ($%.2f)", hovered->deposits, hovered->totalDeposited), GameColors::DEPOSIT });
	lines.push_back({ TextFormat("R - Retiros: %d ($%.2f)", hovered->withdrawals, hovered->totalWithdrawn), GameColors::WITHDRAWAL });
	lines.push_back({ TextFormat("X - Retiros rechazados: %d", hovered->rejections), hovered->rejections > 0 ? GameColors::REJECTED : WHITE });
	lines.push_back({ TextFormat("Dinero en caja: $%.2f", hovered->cash), WHITE });
	lines.push_back({ TextFormat("Personas en fila: %d/%d", hovered->queue.size, BankRules::MAX_QUEUE_SIZE), SECONDARY_TEXT_COLOR });
	if (!hovered->preferential) {
		lines.push_back({
			TextFormat("Atendidos desde el último preferencial: %d/%d",
				std::min(hovered->servedSincePreferential, BankRules::REGULAR_TURNS_PER_PREFERENTIAL),
				BankRules::REGULAR_TURNS_PER_PREFERENTIAL),
			SECONDARY_TEXT_COLOR
		});
	}

	Font font = this->getTellerFont();
	float lineHeight = TELLER_TEXT_SIZE + 4.0f;
	float width = 0;
	for (const auto& line : lines) {
		width = std::max(width, MeasureTextEx(font, line.first.c_str(), TELLER_TEXT_SIZE, 0).x);
	}
	width += TOOLTIP_PADDING * 2;
	float height = lines.size() * lineHeight + TOOLTIP_PADDING * 2 - 4.0f;

	float x = std::clamp(mousePos.x + TOOLTIP_OFFSET, 2.0f, GetRenderWidth() - width - 2.0f);
	float y = std::clamp(mousePos.y + TOOLTIP_OFFSET, 2.0f, GetRenderHeight() - GameLayout::STATUS_BAR_HEIGHT - height - 2.0f);

	Rectangle bounds = { x, y, width, height };
	DrawRectangleRec(bounds, TOOLTIP_COLOR);
	DrawRectangleLinesEx(bounds, 1, BOOTH_BORDER_COLOR);
	for (size_t i = 0; i < lines.size(); ++i) {
		DrawTextEx(font, lines[i].first.c_str(), { x + TOOLTIP_PADDING, y + TOOLTIP_PADDING + i * lineHeight }, TELLER_TEXT_SIZE, 0, lines[i].second);
	}
}

void GameSimulation::draw() {
	if (!this->simulatedAtLeastOnce) return;

	for (const Teller& teller : this->bank.tellers) {
		this->drawTeller(teller);
	}

	if (this->bank.isFinished()) {
		this->drawReport();
		this->drawTellerTooltip();
		return;
	}

	for (const Teller& teller : this->bank.tellers) {
		this->drawQueue(teller);
	}

	float outsideTop = GetRenderHeight() - GameLayout::STATUS_BAR_HEIGHT - OUTSIDE_ROW_HEIGHT * 2 - 6;
	this->drawOutsideRow("Afuera preferencial", this->bank.outsidePreferential, GameColors::PREFERENTIAL, outsideTop);
	this->drawOutsideRow("Afuera normal", this->bank.outsideRegular, GameColors::REGULAR, outsideTop + OUTSIDE_ROW_HEIGHT);

	this->drawPopups();
	this->drawTellerTooltip();
}

void GameSimulation::update(float dt) {
	float popupStep = dt * std::max(1.0f, this->playbackSpeed / 2.0f);
	for (TellerPopup& popup : this->popups) {
		popup.age += popupStep;
	}
	this->popups.erase(
		std::remove_if(this->popups.begin(), this->popups.end(), [](const TellerPopup& popup) { return popup.age >= POPUP_DURATION; }),
		this->popups.end()
	);

	if (!this->isRunning() || this->paused) return;

	this->turnTimer += dt;
	float duration = this->getTurnDuration();
	while (this->turnTimer >= duration && !this->bank.isFinished()) {
		this->turnTimer -= duration;
		TurnResult result;
		do {
			result = this->bank.step();
		} while (result.outcome == TurnOutcome::Idle && !this->bank.isFinished());
		this->applyTurn(result);
	}
}

void GameSimulation::unload() {
	if (this->labelFont.has_value()) {
		UnloadFont(*this->labelFont);
	}
	if (this->tellerFont.has_value()) {
		UnloadFont(*this->tellerFont);
	}
	if (this->customerFont.has_value()) {
		UnloadFont(*this->customerFont);
	}
}
