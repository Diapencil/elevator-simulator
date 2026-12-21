#pragma once
#include <vector>
#include "PassengerData.h"

enum class PassengerState {
	BeforeAppear,
	Waiting,
	Moving,
	Completed
};

class Passenger {
private:
	char symbol;
	unsigned int appearanceTime;
	int initialPos;
	int targetPos;
	std::vector<unsigned int> timestamp;
	PassengerState currentState;

public:
	Passenger(PassengerData data);
	char getSymbol() const;
	unsigned int getAppearanceTime() const;
	int getInitialPos() const;
	int getTargetPos() const;
	int getDirection() const;
	const std::vector<unsigned int>& getTimeStamp() const;
	PassengerState getState() const;
	void setState(PassengerState state, unsigned int currentTime);
};