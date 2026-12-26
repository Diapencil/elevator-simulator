#pragma once
#include <vector>
#include <deque>
#include <optional>
#include <cstddef>
#include <set>
#include "Passenger.h"

enum class ElevatorState {
	MovingUp,
	MovingDown,
	StoppedUp,
	StoppedDown,
	Stopped,
	Idle
};

class Elevator {
private:
	int currentFloor;
	std::set<int> nextFloors;
	std::vector<Passenger*> currentPassengers;
	std::deque<Passenger*> alightingPassengers;
	std::deque<Passenger*> boardingPassengers;
	std::deque<Passenger*> assignedPassengers;
	std::vector<Passenger*> rejectedPassengers;
	ElevatorState currentState;
	int stoppedSeconds;
	int moveDistance;
	int capacity;
	bool mustDepart = false;

	void moveCurrentFloor();
	void addNextFloors(int newFloor);
	void refreshNextFloors();
	bool movePassengers(unsigned int currentTime);
	void addPassenger(Passenger& p, unsigned int currentTime);
	void removePassenger(Passenger& p, unsigned int currentTime);
	void rejectPassenger();
	void prepareStop();
	void processStop(unsigned int currentTime);
	void updateDirection();
	void setState(ElevatorState state);

public:
	Elevator(int initialFloor, int capacity);
	Elevator(const Elevator&) = delete;
	Elevator& operator=(const Elevator&) = delete;
	Elevator(Elevator&&) = default;
	Elevator& operator=(Elevator&&) = default;
	void update(unsigned int currentTime);
	void assignPassenger(Passenger& p);
	std::optional<unsigned int> estimateWaitingTime(const Passenger& passenger) const;
	std::vector<Passenger*> takeRejectedPassengers();
	int getCurrentFloor() const;
	int getDirection() const;
	ElevatorState getState() const;
	int getCapacity() const;
	int getMoveDistance() const;
	std::size_t getCurrentPassengerCount() const;
	const Passenger& getCurrentPassenger(std::size_t index) const;
	std::size_t getAssignedPassengerCount() const;
	const Passenger& getAssignedPassenger(std::size_t index) const;
	bool isStopped() const;
	bool canBoard() const;
};
