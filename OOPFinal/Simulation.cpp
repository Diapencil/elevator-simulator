#include <algorithm>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>
#include "ConsoleRenderer.h"
#include "Simulation.h"

Simulation::Simulation(
	const std::vector<PassengerData>& data, 
	const std::vector<int>& initFloor, 
	int capacity,
	ElevatorAssigner& assigner,
	int floorCount
) : assigner(assigner), floorCount(floorCount), time(0) {
	if (floorCount < 1 || capacity < 1 || initFloor.empty())
		throw std::invalid_argument("The building needs floors, elevators and positive capacity.");

	const auto isValidFloor = [floorCount](int floor) {
		return floor >= 1 && floor <= floorCount;
	};
	elevators.reserve(initFloor.size());
	for (int f : initFloor) {
		if (!isValidFloor(f))
			throw std::invalid_argument("Elevator starting floor is outside the building.");
		elevators.emplace_back(f, capacity);
	}
	passengers.reserve(data.size());
	for (const PassengerData& p : data) {
		if (!isValidFloor(p.initialPos) || !isValidFloor(p.targetPos)
			|| p.initialPos == p.targetPos)
			throw std::invalid_argument("Passenger needs two different floors within the building.");
		passengers.emplace_back(p);
	}
}

bool Simulation::run(bool trace) {
	return run(trace, nullptr);
}

bool Simulation::run(ConsoleRenderer& renderer) {
	return run(false, &renderer);
}

bool Simulation::run(bool trace, ConsoleRenderer* renderer) {
	const auto isComplete = [this] {
		return std::all_of(passengers.begin(), passengers.end(), [](const Passenger& p) {
			return p.getState() == PassengerState::Completed;
		});
	};
	if (renderer)
		renderer->render(*this);

	while (time < timeLimit && !isComplete()) {
		if (renderer)
			std::this_thread::sleep_for(std::chrono::seconds(1));
		updateTime();
		if (renderer)
			renderer->render(*this);
		if (trace) {
			for (const Elevator& e : elevators)
				std::cout << e.getCurrentFloor() << " ";
			std::cout << "\n";
		}
	}

	const bool completed = isComplete();
	if (renderer)
		renderer->finish(*this);
	if (trace) {
		if (!completed)
			std::cerr << "Simulation timed out.\n";
		for (const Passenger& p : passengers) {
			for (unsigned int stamp : p.getTimeStamp())
				std::cout << stamp << " ";
			std::cout << "\n";
		}
	}
	return completed;
}

int Simulation::getFloorCount() const { return floorCount; }

unsigned int Simulation::getTime() const { return time; }

const std::vector<Elevator>& Simulation::getElevators() const { return elevators; }

const std::vector<Passenger>& Simulation::getPassengers() const {
	return passengers;
}

SimulationStatistics Simulation::getStatistics() const {
	return StatisticsAnalyzer::analyze(*this).summary;
}

void Simulation::updateTime() {
	const int elevatorCount = static_cast<int>(elevators.size());
	for (Passenger& p : passengers) {
		if (p.getAppearanceTime() == time) {
			p.setState(PassengerState::Waiting, time);
			int index = assigner.assignElevator(p, elevators);
			if (index < 0 || index >= elevatorCount)
				throw std::logic_error("Assigner returned an invalid initial elevator index.");
			elevators[index].assignPassenger(p);
		}
	}

	for (Elevator& e : elevators)
		e.update(time);

	for (int i = 0; i < elevatorCount; i++) {
		for (Passenger* p : elevators[i].takeRejectedPassengers()) {
			int index = assigner.assignElevator(
				*p, elevators, i
			);

			if (index == -1)
				index = i;
			else if (index < 0 || index >= elevatorCount || index == i)
				throw std::logic_error("Assigner returned an invalid replacement elevator index.");
			elevators[index].assignPassenger(*p);
		}
	}
	time++;
}
