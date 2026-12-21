#include <vector>
#include "Passenger.h"
#include "PassengerData.h"

Passenger::Passenger(PassengerData data) {
	symbol = data.symbol;
	appearanceTime = data.appearanceTime;
	initialPos = data.initialPos;
	targetPos = data.targetPos;
	currentState = PassengerState::BeforeAppear;
}

char Passenger::getSymbol() const { return symbol; }

unsigned int Passenger::getAppearanceTime() const { return appearanceTime; }

int Passenger::getInitialPos() const { return initialPos; }

int Passenger::getTargetPos() const { return targetPos; }

const std::vector<unsigned int>& Passenger::getTimeStamp() const { return timestamp; }

PassengerState Passenger::getState() const { return currentState; }

int Passenger::getDirection() const {
	return (targetPos > initialPos) - (targetPos < initialPos);
}

void Passenger::setState(PassengerState state, unsigned int currentTime) {
	if (currentState == state)
		return;

	currentState = state;
	timestamp.push_back(currentTime);
}
