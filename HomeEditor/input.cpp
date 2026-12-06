#include <vector>
#include <algorithm>

#include "common.h"
#include "menu.h"

#define DEADZONE 20000
#define INPUT_STATE_COUNT 17

struct MultifireTimestamp {
	uint32_t timestamp = 0;
	uint32_t lastFire = 0;
};

SDL_Joystick* controller = NULL;

int numButtons = 0;
int numAxes = 0;

std::vector<bool> prevState;
std::vector<bool> currentState;

std::vector<MultifireTimestamp> pendingTimestamps;
std::vector<MultifireTimestamp> timestamps;

void input_init() {
	DEBUGLOG << "Opening controller...";
	SDL_JoystickEventState(SDL_ENABLE);
	controller = SDL_JoystickOpen(0);

	if (!controller) {
		DEBUGLOG << "Could not open controller: " << SDL_GetError();
		numButtons = 0;
		numAxes = 0;
	} else {
		numButtons = SDL_JoystickNumButtons(controller);
		numAxes = SDL_JoystickNumAxes(controller);
		DEBUGLOG << "Controller opened; buttons=" << numButtons << ", axes=" << numAxes;
	}

	// Directional inputs use state slots 13..16 even when the joystick
	// reports fewer physical buttons. Always allocate every logical slot.
	currentState.assign(INPUT_STATE_COUNT, false);
	prevState.assign(INPUT_STATE_COUNT, false);
	pendingTimestamps.assign(INPUT_STATE_COUNT, MultifireTimestamp{});
	timestamps.assign(INPUT_STATE_COUNT, MultifireTimestamp{});
}

void updateInputs() {
	prevState = currentState;
	timestamps = pendingTimestamps;

	if (!controller) {
		return;
	}

	SDL_JoystickUpdate();

	const int buttonsToRead = std::min(numButtons, INPUT_STATE_COUNT);
	for (int i = 0; i < buttonsToRead; i++) {
		currentState.at(i) = SDL_JoystickGetButton(controller, i) != 0;
	}

	if (numAxes > 1) {
		const Sint16 vertical = SDL_JoystickGetAxis(controller, 1);
		currentState.at(JSTICK_UP) = vertical < -DEADZONE;
		currentState.at(JSTICK_DOWN) = vertical > DEADZONE;
	}
	if (numAxes > 0) {
		const Sint16 horizontal = SDL_JoystickGetAxis(controller, 0);
		currentState.at(JSTICK_LEFT) = horizontal < -DEADZONE;
		currentState.at(JSTICK_RIGHT) = horizontal > DEADZONE;
	}
}

bool buttonPressed(int button, bool multifire) {
	if (button < 0 || button >= INPUT_STATE_COUNT) {
		return false;
	}
	if (currentState.at(button) && !prevState.at(button)) {
		pendingTimestamps.at(button).timestamp = SDL_GetTicks();
		return true;
	}
	if (multifire && currentState.at(button)) {
		if (
			SDL_GetTicks() - timestamps.at(button).timestamp >= 500 &&
			SDL_GetTicks() - timestamps.at(button).lastFire >= 100
		) {
			pendingTimestamps.at(button).lastFire = SDL_GetTicks();
			return true;
		}
	}
	return false;
}
