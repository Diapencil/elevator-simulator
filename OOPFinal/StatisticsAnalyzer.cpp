#include "StatisticsAnalyzer.h"
#include "Simulation.h"
#include <tuple>

namespace {
double average(std::uint64_t total, std::size_t count) {
	return count == 0 ? 0.0 : static_cast<double>(total) / count;
}

std::optional<unsigned int> duration(std::optional<unsigned int> start, std::optional<unsigned int> end) {
	if (start && end)
		return *end - *start;
	return std::nullopt;
}

auto rank(const SimulationStatistics& stats) {
	return std::tie(stats.totalWaitingTime, stats.totalTripTime, stats.totalDistance);
}
}

double SimulationStatistics::averageWaitingTime() const {
	return average(totalWaitingTime, completedPassengers);
}

double SimulationStatistics::averageRidingTime() const {
	return average(totalTripTime - totalWaitingTime, completedPassengers);
}

double SimulationStatistics::averageTripTime() const {
	return average(totalTripTime, completedPassengers);
}

std::optional<unsigned int> PassengerStatistics::waitingTime() const {
	return duration(appearanceTime, boardingTime);
}

std::optional<unsigned int> PassengerStatistics::ridingTime() const {
	return duration(boardingTime, alightingTime);
}

std::optional<unsigned int> PassengerStatistics::tripTime() const {
	return duration(appearanceTime, alightingTime);
}

SimulationReport StatisticsAnalyzer::analyze(const Simulation& simulation) {
	SimulationReport report;
	report.passengers.reserve(simulation.getPassengers().size());
	for (const Passenger& passenger : simulation.getPassengers()) {
		const auto& times = passenger.getTimeStamp();
		PassengerStatistics stats{passenger.getSymbol(), {}, {}, {}};
		if (!times.empty())
			stats.appearanceTime = times[0];
		if (times.size() >= 2)
			stats.boardingTime = times[1];
		if (passenger.getState() == PassengerState::Completed) {
			stats.alightingTime = times[2];
			++report.summary.completedPassengers;
			report.summary.totalWaitingTime += *stats.waitingTime();
			report.summary.totalTripTime += *stats.tripTime();
		}
		report.passengers.push_back(stats);
	}
	const auto& elevators = simulation.getElevators();
	report.elevatorDistances.reserve(elevators.size());
	for (const Elevator& elevator : elevators) {
		const int distance = elevator.getMoveDistance();
		report.elevatorDistances.push_back(distance);
		report.summary.totalDistance += distance;
	}
	report.summary.completed = report.summary.completedPassengers == report.passengers.size();
	return report;
}

std::vector<std::size_t> StatisticsAnalyzer::bestRuns(std::span<const SimulationStatistics> results) {
	std::vector<std::size_t> best;
	for (std::size_t index = 0; index < results.size(); ++index) {
		const auto& stats = results[index];
		if (!stats.completed || stats.completedPassengers == 0)
			continue;
		// Complete runs have equal passenger counts, so totals compare the averages exactly.
		if (!best.empty() && rank(stats) < rank(results[best.front()]))
			best.clear();
		if (best.empty() || rank(stats) == rank(results[best.front()]))
			best.push_back(index);
	}
	return best;
}
