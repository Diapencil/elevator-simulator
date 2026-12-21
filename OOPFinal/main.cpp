#define NOMINMAX
#include <windows.h>
#include <array>
#include <iomanip>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include "AssignmentStrategies.h"
#include "ConsoleRenderer.h"
#include "InputHandler.h"
#include "Simulation.h"
#include "StatisticsAnalyzer.h"

namespace {
template <typename Strategy>
std::unique_ptr<ElevatorAssigner> makeAssigner() {
	return std::make_unique<Strategy>();
}

struct Algorithm {
	std::string_view name;
	std::unique_ptr<ElevatorAssigner> (*create)();
};

constexpr std::array algorithms{
	Algorithm{"Round Robin", makeAssigner<RoundRobinAssigner>},
	Algorithm{"Nearest Car", makeAssigner<NearestCarAssigner>},
	Algorithm{"Direction Aware", makeAssigner<DirectionAwareAssigner>},
	Algorithm{"Estimated Waiting Time", makeAssigner<EstimatedWaitingTimeAssigner>}
};

std::optional<int> readChoice(std::string_view prompt, int minimum, int maximum,
	std::optional<int> defaultChoice = {}) {
	for (std::string line;;) {
		std::cout << prompt << ": " << std::flush;
		if (!std::getline(std::cin, line))
			return std::nullopt;
		std::istringstream fields(line);
		if (defaultChoice && (fields >> std::ws).eof())
			return defaultChoice;
		int choice;
		std::string extra;
		if (fields >> choice && choice >= minimum && choice <= maximum && !(fields >> extra))
			return choice;
		std::cout << "Enter a number from " << minimum << " to " << maximum << ".\n";
	}
}

void printComparison(const std::array<SimulationStatistics, algorithms.size()>& results) {
	std::ostringstream table;
	table << "\nAlgorithm comparison\n" << std::left << std::setw(28) << "Algorithm"
		<< std::right << std::setw(14) << "Avg wait (s)" << std::setw(14) << "Avg ride (s)"
		<< std::setw(15) << "Avg total (s)"
		<< std::setw(18) << "Distance (floors)" << "  Status\n";
	table << std::fixed << std::setprecision(2);
	for (std::size_t index = 0; index < results.size(); ++index) {
		const auto& stats = results[index];
		table << index + 1 << ". " << std::left << std::setw(25) << algorithms[index].name << std::right;
		if (stats.completedPassengers > 0)
			table << std::setw(14) << stats.averageWaitingTime() << std::setw(14) << stats.averageRidingTime()
				<< std::setw(15) << stats.averageTripTime();
		else
			table << std::setw(14) << "N/A" << std::setw(14) << "N/A" << std::setw(15) << "N/A";
		table << std::setw(18) << stats.totalDistance
			<< (stats.completed ? "  Completed\n" : "  Time limit (completed trips only)\n");
	}
	const auto best = StatisticsAnalyzer::bestRuns(results);
	if (!best.empty()) {
		table << "Best: " << algorithms[best.front()].name;
		for (std::size_t index = 1; index < best.size(); ++index)
			table << " / " << algorithms[best[index]].name;
		table << '\n';
	} else {
		table << "Best: N/A (no completed run with passengers)\n";
	}
	std::cout << table.str();
}
}

int main() {
	SetConsoleOutputCP(CP_UTF8);
	const auto input = InputHandler::read(std::cin, std::cout);
	if (!input) {
		std::cerr << "\nInput ended before setup was complete.\n";
		return 1;
	}

	std::array<SimulationStatistics, algorithms.size()> results;
	bool allCompleted = true;
	for (std::size_t index = 0; index < algorithms.size(); ++index) {
		auto assigner = algorithms[index].create();
		Simulation simulation(input->passengers, input->initialFloors, input->capacity,
			*assigner, input->floorCount);
		const bool completed = simulation.run(false);
		allCompleted = allCompleted && completed;
		results[index] = simulation.getStatistics();
	}
	printComparison(results);

	for (;;) {
		const auto choice = readChoice("\nAlgorithm to replay (1-4, 0 Exit)", 0, static_cast<int>(algorithms.size()));
		if (!choice || *choice == 0)
			break;
		const auto mode = readChoice("Display mode (1 Basic, 2 Detailed) [1]", 1, 2, 1);
		if (!mode)
			break;

		const Algorithm& algorithm = algorithms[*choice - 1];
		auto assigner = algorithm.create();
		Simulation replay(input->passengers, input->initialFloors, input->capacity, *assigner, input->floorCount);
		ConsoleRenderer renderer(std::cout, algorithm.name,
			*mode == 2 ? ConsoleRenderer::Mode::Detailed : ConsoleRenderer::Mode::Basic);
		const bool completed = replay.run(renderer);
		allCompleted = allCompleted && completed;
	}
	return allCompleted ? 0 : 1;
}
