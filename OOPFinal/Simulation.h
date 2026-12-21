#pragma once
#include <vector>
#include "Elevator.h"
#include "ElevatorAssigner.h"
#include "Passenger.h"
#include "StatisticsAnalyzer.h"

class ConsoleRenderer;

class Simulation {
private:
	std::vector<Elevator> elevators;
	ElevatorAssigner& assigner;
	std::vector<Passenger> passengers;
	const int floorCount;

	unsigned int time;
	void updateTime();
	bool run(bool trace, ConsoleRenderer* renderer);

public:
	static constexpr unsigned int timeLimit = 10000;

	Simulation(const std::vector<PassengerData>& data, const std::vector<int>& initFloor,
		int capacity, ElevatorAssigner& assigner, int floorCount = 20);
	Simulation(const Simulation&) = delete;
	Simulation& operator=(const Simulation&) = delete;
	bool run(bool trace = true);
	bool run(ConsoleRenderer& renderer);
	int getFloorCount() const;
	unsigned int getTime() const;
	const std::vector<Elevator>& getElevators() const;
	const std::vector<Passenger>& getPassengers() const;
	SimulationStatistics getStatistics() const;
};
