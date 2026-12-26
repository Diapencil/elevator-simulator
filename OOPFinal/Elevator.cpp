#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <unordered_map>
#include "Elevator.h"

Elevator::Elevator(int initialFloor, int capacity)
	: currentFloor(initialFloor), currentState(ElevatorState::Idle),
	  stoppedSeconds(0), moveDistance(0), capacity(capacity) {
	if (initialFloor < 1 || capacity < 1)
		throw std::invalid_argument("Elevator floor and capacity must be positive.");
}

void Elevator::update(unsigned int currentTime) {
	switch (currentState) {
	case ElevatorState::MovingUp:
	case ElevatorState::MovingDown:
		if (!mustDepart && nextFloors.contains(currentFloor))
			prepareStop();
		if (isStopped())
			processStop(currentTime);
		else
			moveCurrentFloor();
		break;
	case ElevatorState::StoppedUp:
	case ElevatorState::StoppedDown:
	case ElevatorState::Stopped:
		processStop(currentTime);
		break;
	case ElevatorState::Idle:
		if (!nextFloors.empty()) {
			if (nextFloors.contains(currentFloor)) {
				prepareStop();
				if (isStopped())
					processStop(currentTime);
			}
			else {
				updateDirection();
				moveCurrentFloor();
			}
		}
	}
}

void Elevator::moveCurrentFloor() {
	if (currentState != ElevatorState::MovingUp
		&& currentState != ElevatorState::MovingDown)
		return;

	currentFloor += getDirection();
	moveDistance++;
	mustDepart = false;

	if (nextFloors.contains(currentFloor))
		prepareStop();
}

bool Elevator::movePassengers(unsigned int currentTime) {
	if (!alightingPassengers.empty()) {
		removePassenger(*alightingPassengers.front(), currentTime);
		alightingPassengers.pop_front();
		return true;
	}
	else if (!boardingPassengers.empty()) {
		if (canBoard()) {
			addPassenger(*boardingPassengers.front(), currentTime);
			boardingPassengers.pop_front();
			return true;
		}
		while (!boardingPassengers.empty())
			rejectPassenger();
	}
	return false;
}

void Elevator::addNextFloors(int newFloor) {
	nextFloors.insert(newFloor);
}

void Elevator::refreshNextFloors() {
	nextFloors.clear();

	for (const Passenger* p : currentPassengers)
		nextFloors.insert(p->getTargetPos());
	for (const Passenger* p : assignedPassengers)
		nextFloors.insert(p->getInitialPos());
}

int Elevator::getCurrentFloor() const { return currentFloor; }

ElevatorState Elevator::getState() const { return currentState; }

int Elevator::getCapacity() const { return capacity; }

int Elevator::getMoveDistance() const { return moveDistance; }

std::size_t Elevator::getCurrentPassengerCount() const { return currentPassengers.size(); }

const Passenger& Elevator::getCurrentPassenger(std::size_t index) const {
	return *currentPassengers.at(index);
}

std::size_t Elevator::getAssignedPassengerCount() const { return assignedPassengers.size(); }

const Passenger& Elevator::getAssignedPassenger(std::size_t index) const {
	return *assignedPassengers.at(index);
}

void Elevator::setState(ElevatorState state) { currentState = state; }

bool Elevator::isStopped() const {
	return currentState == ElevatorState::StoppedUp
		|| currentState == ElevatorState::StoppedDown
		|| currentState == ElevatorState::Stopped;
}

bool Elevator::canBoard() const {
	return currentPassengers.size() < static_cast<std::size_t>(capacity);
}

void Elevator::assignPassenger(Passenger& p) {
	assignedPassengers.push_back(&p);
	addNextFloors(p.getInitialPos());

	if (isStopped() && stoppedSeconds >= 2 && p.getInitialPos() == currentFloor) {
		if (getDirection() == 0)
			setState(p.getDirection() > 0 ? ElevatorState::StoppedUp : ElevatorState::StoppedDown);

		if (p.getDirection() == getDirection())
			boardingPassengers.push_back(&p);
	}
}

std::optional<unsigned int> Elevator::estimateWaitingTime(const Passenger& passenger) const {
	Passenger candidate = passenger;
	candidate.setState(PassengerState::Waiting, 0);
	std::unordered_map<const Passenger*, Passenger> passengerCopies;
	Elevator forecast(currentFloor, capacity);
	forecast.currentState = currentState;
	forecast.stoppedSeconds = stoppedSeconds;
	forecast.mustDepart = mustDepart;
	forecast.nextFloors = nextFloors;

	// The same passenger can appear in both a stop queue and a passenger list.
	const auto copyPassengers = [&passengerCopies](const auto& source, auto& destination) {
		for (const Passenger* p : source)
			destination.push_back(&passengerCopies.try_emplace(p, *p).first->second);
	};
	copyPassengers(currentPassengers, forecast.currentPassengers);
	copyPassengers(assignedPassengers, forecast.assignedPassengers);
	copyPassengers(alightingPassengers, forecast.alightingPassengers);
	copyPassengers(boardingPassengers, forecast.boardingPassengers);
	forecast.assignPassenger(candidate);

	// Bound the forecast to the simulation's 10,000-update run length.
	constexpr unsigned int forecastLimit = 10000;
	for (unsigned int elapsed = 0; elapsed < forecastLimit; ++elapsed) {
		forecast.update(elapsed);
		if (candidate.getState() == PassengerState::Moving)
			return elapsed;
		if (std::ranges::find(forecast.rejectedPassengers, &candidate)
			!= forecast.rejectedPassengers.end())
			break;
		forecast.rejectedPassengers.clear();
	}
	return std::nullopt;
}

void Elevator::addPassenger(Passenger& p, unsigned int currentTime) {
	if (p.getState() == PassengerState::Waiting && std::erase(assignedPassengers, &p)) {
		currentPassengers.push_back(&p);
		p.setState(PassengerState::Moving, currentTime);
		addNextFloors(p.getTargetPos());
	}
}

void Elevator::removePassenger(Passenger& p, unsigned int currentTime) {
	if (p.getState() == PassengerState::Moving && std::erase(currentPassengers, &p))
		p.setState(PassengerState::Completed, currentTime);
}

void Elevator::rejectPassenger() {
	if (boardingPassengers.empty())
		return;

	Passenger* p = boardingPassengers.front();
	boardingPassengers.pop_front();

	if (std::erase(assignedPassengers, p))
		rejectedPassengers.push_back(p);
}

std::vector<Passenger*> Elevator::takeRejectedPassengers() {
	std::vector<Passenger*> result;
	result.swap(rejectedPassengers);
	return result;
}

void Elevator::prepareStop() {
	stoppedSeconds = 3;

	for (Passenger* p : currentPassengers)
		if (p->getState() == PassengerState::Moving && p->getTargetPos() == currentFloor)
			alightingPassengers.push_back(p);

	updateDirection();
	const int direction = getDirection();

	for (Passenger* p : assignedPassengers) {
		if (p->getState() == PassengerState::Waiting
			&& p->getInitialPos() == currentFloor && p->getDirection() == direction)
			boardingPassengers.push_back(p);
	}

	if (alightingPassengers.empty() && boardingPassengers.empty()) {
		stoppedSeconds = 0;
		updateDirection();
		return;
	}
	nextFloors.erase(currentFloor);
}

void Elevator::processStop(unsigned int currentTime) {
	if (stoppedSeconds == 2 && movePassengers(currentTime))
		return;

	stoppedSeconds--;

	if (stoppedSeconds == 0) {
		const int stopDirection = getDirection();
		refreshNextFloors();
		updateDirection();
		mustDepart = true;

		// A reversal can serve the other direction at this floor before moving away.
		// A full car must leave first so a reassigned passenger cannot reopen the stop.
		if (canBoard() && getDirection() != stopDirection && nextFloors.contains(currentFloor))
			prepareStop();
	}
}

int Elevator::getDirection() const {
	switch (currentState) {
	case ElevatorState::MovingUp:
	case ElevatorState::StoppedUp:
		return 1;

	case ElevatorState::MovingDown:
	case ElevatorState::StoppedDown:
		return -1;

	default:
		return 0;
	}
}

void Elevator::updateDirection() {
	const auto above = nextFloors.upper_bound(currentFloor);
	const auto lower = nextFloors.lower_bound(currentFloor);
	bool hasAbove = above != nextFloors.end();
	bool hasBelow = lower != nextFloors.begin();
	int firstLocalDirection = 0;

	if (stoppedSeconds > 0) {
		for (const Passenger* p : assignedPassengers) {
			if (p->getState() != PassengerState::Waiting || p->getInitialPos() != currentFloor)
				continue;

			const int direction = p->getDirection();
			if (firstLocalDirection == 0)
				firstLocalDirection = direction;
			if (direction > 0)
				hasAbove = true;
			else if (direction < 0)
				hasBelow = true;
		}
	}

	if (!hasAbove && !hasBelow) {
		setState(stoppedSeconds > 0
			? ElevatorState::Stopped
			: ElevatorState::Idle);
		return;
	}

	bool goUp;
	if (getDirection() > 0)
		goUp = hasAbove;
	else if (getDirection() < 0)
		goUp = !hasBelow;
	else if (firstLocalDirection != 0)
		goUp = firstLocalDirection > 0;
	else if (hasAbove && hasBelow)
		goUp = (*above - currentFloor) <= (currentFloor - *std::prev(lower));
	else
		goUp = hasAbove;

	if (goUp)
		setState(stoppedSeconds > 0
			? ElevatorState::StoppedUp
			: ElevatorState::MovingUp);
	else
		setState(stoppedSeconds > 0
			? ElevatorState::StoppedDown
			: ElevatorState::MovingDown);
}
