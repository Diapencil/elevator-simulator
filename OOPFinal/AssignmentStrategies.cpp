#include <climits>
#include <cstdlib>
#include "AssignmentStrategies.h"

int RoundRobinAssigner::assignElevator(
	const Passenger&,
	const std::vector<Elevator>& elevators, 
	int excludedIndex
) {
	int count = static_cast<int>(elevators.size());

	for (int i = 0; i < count; i++) {
		index = (index + 1) % count;
		if (index != excludedIndex)
			return index;
	}
	return -1;
}

int NearestCarAssigner::assignElevator(
	const Passenger& passenger, 
	const std::vector<Elevator>& elevators, 
	int excludedIndex
) {
	int index = -1, minDistance = INT_MAX;
	const int count = static_cast<int>(elevators.size());
	for (int i = 0; i < count; i++) {
		if (i == excludedIndex) 
			continue;
		int distance = std::abs(elevators[i].getCurrentFloor() - passenger.getInitialPos());
		if (minDistance > distance) {
			index = i;
			minDistance = distance;
		}
	}
	return index;
}

int DirectionAwareAssigner::assignElevator(
	const Passenger& passenger, 
	const std::vector<Elevator>& elevators, 
	int excludedIndex
) {
	int index = -1, priority = INT_MAX, distance = INT_MAX;
	const int count = static_cast<int>(elevators.size());
	for (int i = 0; i < count; i++) {
		if (i == excludedIndex)
			continue;

		const Elevator& e = elevators[i];
		int direction = e.getDirection();
		int delta = passenger.getInitialPos() - e.getCurrentFloor();
		int p = 2, d = std::abs(delta);

		if (direction == 0)
			p = 1;
		else if (direction == passenger.getDirection() && direction * delta >= 0)
			p = 0;

		if (p < priority ||
			(p == priority && d < distance)) {
			index = i;
			priority = p;
			distance = d;
		}
	}
	return index;
}

int EstimatedWaitingTimeAssigner::assignElevator(
	const Passenger& passenger,
	const std::vector<Elevator>& elevators,
	int excludedIndex
) {
	int index = -1;
	unsigned int shortestWait = UINT_MAX;
	const int count = static_cast<int>(elevators.size());
	for (int i = 0; i < count; ++i) {
		if (i == excludedIndex)
			continue;

		const auto wait = elevators[i].estimateWaitingTime(passenger);
		if (wait && *wait < shortestWait) {
			index = i;
			shortestWait = *wait;
		}
	}

	// Keep the request in service if all forecasts reject it or reach the limit.
	if (index == -1)
		return NearestCarAssigner{}.assignElevator(passenger, elevators, excludedIndex);
	return index;
}
