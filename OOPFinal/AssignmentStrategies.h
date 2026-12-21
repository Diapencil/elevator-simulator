#pragma once
#include "ElevatorAssigner.h"

class RoundRobinAssigner : public ElevatorAssigner {
private:
	int index = -1;
public:
	int assignElevator(
		const Passenger& passenger, 
		const std::vector<Elevator>& elevators, 
		int excludedIndex
	) override;
};

class NearestCarAssigner : public ElevatorAssigner {
public:
	int assignElevator(
		const Passenger& passenger, 
		const std::vector<Elevator>& elevators, 
		int excludedIndex
	) override;
};

class DirectionAwareAssigner : public ElevatorAssigner {
public:
	int assignElevator(
		const Passenger& passenger, 
		const std::vector<Elevator>& elevators, 
		int excludedIndex
	) override;
};

class EstimatedWaitingTimeAssigner : public ElevatorAssigner {
public:
	int assignElevator(
		const Passenger& passenger, 
		const std::vector<Elevator>& elevators, 
		int excludedIndex
	) override;
};
