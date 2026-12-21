#pragma once
#include <vector>
#include "Elevator.h"

class ElevatorAssigner {
public:
	virtual int assignElevator(
		const Passenger& passenger,
		const std::vector<Elevator>& elevators,
		int excludedIndex = -1
	) = 0;

	virtual ~ElevatorAssigner() = default;
};