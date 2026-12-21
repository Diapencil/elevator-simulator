#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

class Simulation;

struct SimulationStatistics {
	bool completed = false;
	std::size_t completedPassengers = 0;
	std::uint64_t totalWaitingTime = 0;
	std::uint64_t totalTripTime = 0;
	std::uint64_t totalDistance = 0;

	double averageWaitingTime() const;
	double averageRidingTime() const;
	double averageTripTime() const;
};

struct PassengerStatistics {
	char symbol;
	std::optional<unsigned int> appearanceTime;
	std::optional<unsigned int> boardingTime;
	std::optional<unsigned int> alightingTime;

	std::optional<unsigned int> waitingTime() const;
	std::optional<unsigned int> ridingTime() const;
	std::optional<unsigned int> tripTime() const;
};

struct SimulationReport {
	SimulationStatistics summary;
	std::vector<PassengerStatistics> passengers;
	std::vector<int> elevatorDistances;
};

class StatisticsAnalyzer {
public:
	static SimulationReport analyze(const Simulation& simulation);
	// Results must use the same passenger input. Returns all tied winners in input order.
	static std::vector<std::size_t> bestRuns(std::span<const SimulationStatistics> results);
};
