#include <vector>

#include "common.h"
#include "menu.h"

#define DEADZONE	20000

struct MultifireTimestamp {
	uint32_t timestamp;
	uint32_t lastFire;
};

SDL_Joystick* controller;

int numButtons;
int numAxes;

std::vector<bool> prevState;
std::vector<bool> currentState;

std::vector<MultifireTimestamp> pendingTimestamps;
std::vector<MultifireTimestamp> timestamps;

void input_init() {
	DEBUGLOG << "Opening controller...";
	controller = SDL_JoystickOpen(0);
	if (!controller) {
		DEBUGLOG << "Could not open controller: " << SDL_GetError();
		for(;;);
	}

	numButtons = SDL_JoystickNumButtons(controller);

	currentState.resize(numButtons);
	prevState.resize(numButtons);

	pendingTimestamps.resize(numButtons);
	timestamps.resize(numButtons);
}

void updateInputs() {
	SDL_JoystickUpdate();

	prevState = currentState;
	timestamps = pendingTimestamps;

	for (int i = 0; i < numButtons; i++) {
		currentState.at(i) = SDL_JoystickGetButton(controller, i);
	}

	if (SDL_JoystickGetAxis(controller, 1) < -DEADZONE) currentState.at(JSTICK_UP) = true;
	if (SDL_JoystickGetAxis(controller, 1) > DEADZONE) currentState.at(JSTICK_DOWN) = true;
	if (SDL_JoystickGetAxis(controller, 0) < -DEADZONE) currentState.at(JSTICK_LEFT) = true;
	if (SDL_JoystickGetAxis(controller, 0) > DEADZONE) currentState.at(JSTICK_RIGHT) = true;
}

bool buttonPressed(int button, bool multifire) {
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