#include <array>
#include <cassert>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include "AssignmentStrategies.h"
#include "ConsoleRenderer.h"
#include "InputHandler.h"
#include "Simulation.h"
#include "StatisticsAnalyzer.h"

static_assert(!std::is_copy_constructible_v<Simulation>);
static_assert(!std::is_copy_constructible_v<Elevator>);

namespace {
void consoleInputDefaults() {
	std::istringstream input("\n\n\n\n\n\n1\nA 0 1 10\n");
	std::ostringstream output;
	const auto settings = InputHandler::read(input, output);
	assert(settings);
	assert(settings->floorCount == 20 && settings->capacity == 10);
	assert((settings->initialFloors == std::vector<int>{1, 1, 1}));
	assert(settings->passengers.size() == 1);
	const auto& passenger = settings->passengers.front();
	assert(passenger.symbol == 'A' && passenger.appearanceTime == 0);
	assert(passenger.initialPos == 1 && passenger.targetPos == 10);
}

void consoleInputRetries() {
	std::istringstream input(
		"0\n5\nbad\n2\n0\n1\n6\n1\n0\n5\n95\n2\n"
		"AA 0 1 2\nA -1 1 2\nA 10000 1 2\nA 0 1 6\nA 0 1 1\nA 0+1+2\n"
		"A 2147483648 1 2\nA 0 1 2 extra\nA 0 1 2\nA 1 2 1\nB 9999 5 1\n");
	std::ostringstream output;
	const auto settings = InputHandler::read(input, output);
	assert(settings);
	assert(settings->floorCount == 5 && settings->capacity == 1);
	assert((settings->initialFloors == std::vector<int>{1, 5}));
	assert(settings->passengers.size() == 2);
	assert(settings->passengers[0].symbol == 'A');
	assert(settings->passengers[1].symbol == 'B' && settings->passengers[1].appearanceTime == 9999);
	const auto messages = output.str();
	assert(messages.find("from 0 to 94") != std::string::npos);
	assert(messages.find("from 0 to 9999") != std::string::npos);
	assert(messages.find("floors must be different") != std::string::npos);
	assert(messages.find("symbol is already in use") != std::string::npos);
}

void consoleInputEndsEarlyOrHasNoPassengers() {
	std::istringstream truncated("\n1\n\n\n2\nA 0 1 2\n");
	std::ostringstream output;
	assert(!InputHandler::read(truncated, output));

	std::istringstream emptyBuilding("1\n1\n1\n1\n1\n0\n");
	const auto settings = InputHandler::read(emptyBuilding, output);
	assert(settings && settings->passengers.empty());
	assert(output.str().find("from 0 to 0") != std::string::npos);
}

void checkCompleted(Simulation& simulation) {
	assert(simulation.run(false));
	for (const Passenger& passenger : simulation.getPassengers()) {
		const auto& times = passenger.getTimeStamp();
		assert(passenger.getState() == PassengerState::Completed);
		assert(times.size() == 3);
		assert(times[0] == passenger.getAppearanceTime());
		assert(times[0] <= times[1] && times[1] < times[2]);
	}
}

void basicTrip() {
	NearestCarAssigner assigner;
	Simulation simulation({{'A', 0, 1, 5}}, {1}, 10, assigner);
	checkCompleted(simulation);
	assert((simulation.getPassengers()[0].getTimeStamp() == std::vector<unsigned int>{0, 1, 9}));
}

void statisticsAfterTimeout() {
	NearestCarAssigner assigner;
	Simulation simulation({{'A', 0, 1, 5}, {'B', Simulation::timeLimit - 2, 5, 4},
		{'C', Simulation::timeLimit, 1, 2}}, {1, 20}, 10, assigner);
	assert(!simulation.run(false));
	const auto report = StatisticsAnalyzer::analyze(simulation);
	assert(!report.summary.completed && report.summary.completedPassengers == 1);
	assert(report.summary.averageWaitingTime() == 1.0);
	assert(report.summary.averageRidingTime() == 8.0);
	assert(report.summary.averageTripTime() == 9.0);
	assert(report.summary.totalDistance == 4);
	assert((report.elevatorDistances == std::vector<int>{4, 0}));
	assert(report.passengers.size() == 3);
	const auto& first = report.passengers[0];
	assert(first.symbol == 'A' && first.appearanceTime == 0 && first.boardingTime == 1 && first.alightingTime == 9);
	assert(first.waitingTime() == 1 && first.ridingTime() == 8 && first.tripTime() == 9);
	const auto& second = report.passengers[1];
	assert(second.waitingTime() == 1 && !second.alightingTime && !second.ridingTime() && !second.tripTime());
	assert(!report.passengers[2].appearanceTime && !report.passengers[2].waitingTime());

	std::ostringstream output;
	ConsoleRenderer renderer(output, "Nearest Car", ConsoleRenderer::Mode::Detailed);
	renderer.finish(simulation);
	const auto text = output.str();
	assert(text.find("Completed: 1/3") != std::string::npos);
	assert(text.find("Average ride: 8.00 s") != std::string::npos);
	assert(text.find("Passenger times (s)") != std::string::npos);
	assert(text.find("N/A") != std::string::npos);
	assert(text.find("E1: 4\nE2: 0\n") != std::string::npos);
}

void statisticsRanking() {
	const std::array results{
		SimulationStatistics{true, 2, 5, 10, 3},
		SimulationStatistics{true, 2, 4, 21, 3},
		SimulationStatistics{true, 2, 4, 20, 9},
		SimulationStatistics{true, 2, 4, 20, 8},
		SimulationStatistics{false, 1, 1, 2, 1},
		SimulationStatistics{true, 2, 4, 20, 8}
	};
	assert((StatisticsAnalyzer::bestRuns(results) == std::vector<std::size_t>{3, 5}));
	const std::array noEligible{SimulationStatistics{true}, SimulationStatistics{false, 1, 1, 2, 1}};
	assert(StatisticsAnalyzer::bestRuns(noEligible).empty());
}

void oppositeDirections() {
	NearestCarAssigner assigner;
	Simulation simulation({{'A', 0, 1, 10}, {'B', 1, 5, 15}, {'C', 1, 5, 2}}, {1}, 10, assigner);
	checkCompleted(simulation);
	const auto& passengers = simulation.getPassengers();
	assert(passengers[1].getTimeStamp()[1] == 9);
	assert(passengers[2].getTimeStamp()[1] > passengers[1].getTimeStamp()[2]);

	Simulation sameFloor({{'D', 0, 5, 1}, {'U', 0, 5, 10}}, {5}, 10, assigner);
	checkCompleted(sameFloor);
	assert(sameFloor.getPassengers()[0].getTimeStamp()[1] == 1);
}

class ObservedNearestCar : public NearestCarAssigner {
public:
	std::vector<std::pair<char, int>> reassignments;

	int assignElevator(const Passenger& passenger, const std::vector<Elevator>& elevators,
		int excludedIndex) override {
		if (excludedIndex >= 0)
			reassignments.emplace_back(passenger.getSymbol(), excludedIndex);
		return NearestCarAssigner::assignElevator(passenger, elevators, excludedIndex);
	}
};

void capacityAndReassignment() {
	ObservedNearestCar assigner;
	Simulation simulation(
		{{'A', 0, 1, 10}, {'B', 0, 1, 11}, {'C', 0, 1, 12}, {'D', 0, 1, 13}, {'E', 0, 1, 14}},
		{1, 5, 10}, 2, assigner);
	checkCompleted(simulation);
	const auto& rejected = assigner.reassignments;
	assert(rejected.size() >= 3);
	assert((rejected[0] == std::pair{'C', 0}));
	assert((rejected[1] == std::pair{'D', 0}));
	assert((rejected[2] == std::pair{'E', 0}));
	const auto& passengers = simulation.getPassengers();
	assert(passengers[0].getTimeStamp()[1] == 1);
	assert(passengers[1].getTimeStamp()[1] == 2);
	assert(passengers[2].getTimeStamp()[1] == 9);
}

void callsDuringStop() {
	NearestCarAssigner assigner;
	Simulation simulation({{'A', 0, 1, 10}, {'B', 1, 1, 8}, {'C', 2, 1, 7}}, {1}, 10, assigner);
	checkCompleted(simulation);
	for (unsigned int i = 0; i < 3; ++i)
		assert(simulation.getPassengers()[i].getTimeStamp()[1] == i + 1);

	Simulation afterBoarding({{'A', 0, 1, 5}, {'B', 3, 1, 6}}, {1}, 10, assigner);
	checkCompleted(afterBoarding);
	assert(afterBoarding.getPassengers()[1].getTimeStamp()[1]
		> afterBoarding.getPassengers()[0].getTimeStamp()[2]);
}

void descendingCalls() {
	DirectionAwareAssigner assigner;
	Simulation simulation({{'A', 0, 15, 1}, {'B', 8, 12, 3}, {'C', 9, 10, 2}},
		{15, 1, 20}, 10, assigner);
	checkCompleted(simulation);
	assert(simulation.getPassengers()[2].getTimeStamp()[1] == 10);

	std::vector<Elevator> elevators;
	elevators.emplace_back(15, 10);
	elevators.emplace_back(10, 10);
	Passenger first({'A', 0, 15, 1});
	first.setState(PassengerState::Waiting, 0);
	elevators[0].assignPassenger(first);
	for (unsigned int time = 0; time < 4; ++time)
		elevators[0].update(time);
	const Passenger call({'B', 4, 12, 3});
	assert(assigner.assignElevator(call, elevators, -1) == 0);
	assert(assigner.assignElevator(call, elevators, 0) == 1);
}

void singleFullCar() {
	ObservedNearestCar assigner;
	Simulation simulation({{'A', 0, 1, 10}, {'B', 0, 1, 12}, {'C', 0, 1, 15}}, {1}, 1, assigner);
	checkCompleted(simulation);
	assert(assigner.reassignments.size() == 3);
	const auto& passengers = simulation.getPassengers();
	assert(passengers[1].getTimeStamp()[1] > passengers[0].getTimeStamp()[2]);
	assert(passengers[2].getTimeStamp()[1] > passengers[1].getTimeStamp()[2]);
}

Passenger waitingPassenger(PassengerData data) {
	Passenger passenger(data);
	passenger.setState(PassengerState::Waiting, data.appearanceTime);
	return passenger;
}

void stopTimingAndReversal() {
	Passenger first = waitingPassenger({'A', 0, 1, 3});
	Passenger next = waitingPassenger({'B', 0, 3, 5});
	Passenger opposite = waitingPassenger({'C', 0, 2, 1});
	Elevator elevator(1, 1);
	elevator.assignPassenger(first);
	elevator.assignPassenger(next);
	elevator.assignPassenger(opposite);
	assert(elevator.getAssignedPassengerCount() == 3);
	assert(&elevator.getAssignedPassenger(1) == &next);
	assert(elevator.getCurrentPassengerCount() == 0);
	for (unsigned int time = 0; time <= 4; ++time)
		elevator.update(time);
	assert(elevator.getAssignedPassengerCount() == 2);
	assert(elevator.getCurrentPassengerCount() == 1);
	assert(&elevator.getCurrentPassenger(0) == &first);
	assert(elevator.getCurrentFloor() == 2 && !elevator.isStopped());
	for (unsigned int time = 5; time <= 10; ++time)
		elevator.update(time);
	assert(first.getTimeStamp().back() == 7);
	assert(next.getTimeStamp().back() == 8);
	assert(elevator.getCurrentFloor() == 3);
	elevator.update(11);
	assert(elevator.getCurrentFloor() == 4);
	for (unsigned int time = 12; time <= 30; ++time)
		elevator.update(time);
	assert(opposite.getState() == PassengerState::Completed);

	NearestCarAssigner assigner;
	Simulation reversal({{'A', 0, 1, 5}, {'B', 0, 5, 2}}, {1}, 1, assigner);
	checkCompleted(reversal);
	const auto& passengers = reversal.getPassengers();
	assert(passengers[1].getTimeStamp()[1] == passengers[0].getTimeStamp()[2] + 1);
}

void estimatedWaitingTime() {
	EstimatedWaitingTimeAssigner assigner;
	Passenger first = waitingPassenger({'A', 0, 5, 10});
	Passenger second = waitingPassenger({'B', 0, 5, 9});
	const Passenger call({'C', 0, 5, 8});
	std::vector<Elevator> elevators;
	elevators.emplace_back(5, 3);
	elevators.emplace_back(4, 3);
	elevators[0].assignPassenger(first);
	elevators[0].assignPassenger(second);
	elevators[0].update(0);
	// Both queue entries precede C, even though the other car starts a floor away.
	assert(elevators[0].estimateWaitingTime(call) == 2);
	assert(elevators[1].estimateWaitingTime(call) == 2);
	assert(assigner.assignElevator(call, elevators, -1) == 0);
	assert(assigner.assignElevator(call, elevators, 0) == 1);
	assert(assigner.assignElevator(call, {}, -1) == -1);
	assert(elevators[0].isStopped());
	assert(first.getState() == PassengerState::Waiting && first.getTimeStamp().size() == 1);
	assert(second.getState() == PassengerState::Waiting && second.getTimeStamp().size() == 1);
	assert(call.getState() == PassengerState::BeforeAppear && call.getTimeStamp().empty());
	elevators[0].update(1);
	assert(first.getState() == PassengerState::Moving);
	assert(second.getState() == PassengerState::Waiting);

	Simulation queued({{'D', 0, 5, 10}, {'E', 0, 5, 9}, {'F', 0, 5, 8}}, {5, 4}, 3, assigner);
	checkCompleted(queued);
	assert(queued.getPassengers()[2].getTimeStamp()[1] == 2);
}

void estimatedWaitingTimeWithCapacity() {
	EstimatedWaitingTimeAssigner assigner;
	Passenger onboard = waitingPassenger({'A', 0, 5, 7});
	const Passenger call({'B', 2, 5, 9});
	std::vector<Elevator> elevators;
	elevators.emplace_back(5, 1);
	elevators[0].assignPassenger(onboard);
	elevators[0].update(0);
	elevators[0].update(1);
	assert(!elevators[0].estimateWaitingTime(call));
	assert(assigner.assignElevator(call, elevators, -1) == 0);
	assert(assigner.assignElevator(call, elevators, 0) == -1);
	elevators.emplace_back(1, 1);
	assert(assigner.assignElevator(call, elevators, -1) == 1);

	for (unsigned int time = 2; time <= 5; ++time)
		elevators[0].update(time);
	assert(elevators[0].getCurrentFloor() == 7 && elevators[0].isStopped());
	const Passenger atDropOff({'C', 6, 7, 10});
	assert(elevators[0].estimateWaitingTime(atDropOff) == 2);
	assert(onboard.getState() == PassengerState::Moving && onboard.getTimeStamp().size() == 2);

	Simulation singleCar({{'D', 0, 5, 7}, {'E', 0, 5, 9}}, {5}, 1, assigner);
	checkCompleted(singleCar);
	assert(singleCar.getPassengers()[1].getTimeStamp()[1] > singleCar.getPassengers()[0].getTimeStamp()[2]);
}

class InvalidIndexAssigner : public ElevatorAssigner {
	int initial;
	int replacement;

public:
	InvalidIndexAssigner(int initial, int replacement) : initial(initial), replacement(replacement) {}

	int assignElevator(const Passenger&, const std::vector<Elevator>&, int excludedIndex) override {
		return excludedIndex < 0 ? initial : replacement;
	}
};

template <typename Exception, typename Action>
void expectException(Action action) {
	try {
		action();
	}
	catch (const Exception&) {
		return;
	}
	assert(false);
}

void invalidInputsAndTimeout() {
	NearestCarAssigner assigner;
	expectException<std::invalid_argument>([&] { Simulation simulation({}, {}, 1, assigner); });
	expectException<std::invalid_argument>([&] { Simulation simulation({}, {1}, 0, assigner); });
	expectException<std::invalid_argument>([&] { Simulation simulation({}, {21}, 1, assigner); });
	expectException<std::invalid_argument>([&] {
		Simulation simulation({{'A', 0, 1, 1}}, {1}, 1, assigner);
	});
	expectException<std::invalid_argument>([&] {
		Simulation simulation({{'A', 0, 1, 21}}, {1}, 1, assigner);
	});
	Simulation empty({}, {1}, 1, assigner);
	checkCompleted(empty);
	Simulation timedOut({{'A', 10000, 1, 2}}, {1}, 1, assigner);
	assert(!timedOut.run(false));
	assert(timedOut.getPassengers()[0].getTimeStamp().empty());

	InvalidIndexAssigner invalidInitial(1, -1);
	Simulation initial({{'A', 0, 1, 2}}, {1}, 1, invalidInitial);
	expectException<std::logic_error>([&] { initial.run(false); });

	for (int invalidIndex : {-2, 0, 2}) {
		InvalidIndexAssigner invalidReplacement(0, invalidIndex);
		Simulation replacement({{'A', 0, 1, 2}, {'B', 0, 1, 2}}, {1, 2}, 1, invalidReplacement);
		expectException<std::logic_error>([&] { replacement.run(false); });
	}
}

void variedTraffic() {
	std::mt19937 random(42);
	std::uniform_int_distribution<int> floor(1, 20);
	std::uniform_int_distribution<unsigned int> appearance(0, 80);
	for (int scenario = 0; scenario < 40; ++scenario) {
		std::vector<PassengerData> data;
		for (int i = 0; i < 40; ++i) {
			const int start = floor(random);
			int target = floor(random);
			while (target == start)
				target = floor(random);
			data.push_back({static_cast<char>('!' + i), appearance(random), start, target});
		}
		const std::vector<int> initialFloors = scenario % 2 == 0
			? std::vector<int>{floor(random)}
			: std::vector<int>{floor(random), floor(random), floor(random)};
		const int capacity = scenario % 3 + 1;
		RoundRobinAssigner roundRobin;
		NearestCarAssigner nearest;
		DirectionAwareAssigner aware;
		EstimatedWaitingTimeAssigner estimated;
		Simulation first(data, initialFloors, capacity, roundRobin);
		Simulation second(data, initialFloors, capacity, nearest);
		Simulation third(data, initialFloors, capacity, aware);
		Simulation fourth(data, initialFloors, capacity, estimated);
		checkCompleted(first);
		checkCompleted(second);
		checkCompleted(third);
		checkCompleted(fourth);
	}
}
}

int main() {
	consoleInputDefaults();
	consoleInputRetries();
	consoleInputEndsEarlyOrHasNoPassengers();
	basicTrip();
	statisticsAfterTimeout();
	statisticsRanking();
	oppositeDirections();
	capacityAndReassignment();
	callsDuringStop();
	descendingCalls();
	singleFullCar();
	stopTimingAndReversal();
	estimatedWaitingTime();
	estimatedWaitingTimeWithCapacity();
	invalidInputsAndTimeout();
	variedTraffic();
	std::cout << "All simulation tests passed (including 160 generated runs).\n";
}
