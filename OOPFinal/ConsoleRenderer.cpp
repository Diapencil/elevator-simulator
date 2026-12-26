#include "ConsoleRenderer.h"
#include "Simulation.h"
#include "StatisticsAnalyzer.h"
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <functional>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <map>
#include <optional>
#include <sstream>
#include <vector>

namespace {
constexpr std::string_view up = "^";
constexpr std::string_view down = "v";

// Layout symbols are single-column glyphs, including UTF-8 arrows.
bool startsGlyph(unsigned char byte) {
	return (byte & 0xc0) != 0x80;
}

std::size_t glyphCount(std::string_view text) {
	return static_cast<std::size_t>(std::ranges::count_if(text, startsGlyph));
}

std::string_view clipGlyphs(std::string_view text, std::size_t width) {
	for (std::size_t index = 0; index < text.size(); ++index) {
		if (startsGlyph(text[index]) && width-- == 0)
			return text.substr(0, index);
	}
	return text;
}

std::string elevatorMarker(ElevatorState state) {
	switch (state) {
	case ElevatorState::MovingUp: return '[' + std::string(up) + ']';
	case ElevatorState::MovingDown: return '[' + std::string(down) + ']';
	case ElevatorState::StoppedUp: return "[S" + std::string(up) + ']';
	case ElevatorState::StoppedDown: return "[S" + std::string(down) + ']';
	case ElevatorState::Stopped: return "[S]";
	case ElevatorState::Idle: return "[I]";
	}
	return "?";
}

std::string waitingLabel(const Passenger& passenger, std::string_view elevator, ConsoleRenderer::Mode mode) {
	std::string label(1, passenger.getSymbol());
	label += passenger.getDirection() > 0 ? up : down;
	if (mode == ConsoleRenderer::Mode::Detailed)
		label += '>' + std::to_string(passenger.getTargetPos()) + '@' + std::string(elevator);
	return label;
}

std::string onboardLabel(const Passenger& passenger, ConsoleRenderer::Mode mode) {
	std::string label(1, passenger.getSymbol());
	if (mode == ConsoleRenderer::Mode::Detailed)
		label += '>' + std::to_string(passenger.getTargetPos());
	return label;
}

std::string joinLabels(const std::vector<std::string>& labels, std::size_t width) {
	std::string result;
	for (std::size_t index = 0; index < labels.size(); ++index) {
		const std::string remaining = '+' + std::to_string(labels.size() - index);
		const std::size_t separator = result.empty() ? 0 : 1;
		const std::size_t reserve = index + 1 < labels.size()
			? 2 + std::to_string(labels.size() - index - 1).size() : 0;
		const auto used = glyphCount(result) + separator;
		if (used + glyphCount(labels[index]) + reserve > width) {
			if (used + remaining.size() <= width) {
				if (separator)
					result += ' ';
				result += remaining;
			}
			break;
		}
		if (separator)
			result += ' ';
		result += labels[index];
	}
	return result;
}
}

ConsoleRenderer::ConsoleRenderer(std::ostream& output, std::string_view algorithmName, Mode mode)
	: output(output), algorithmName(algorithmName), mode(mode) {
	const HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
	live = &output == &std::cout && GetConsoleMode(console, &originalConsoleMode)
		&& SetConsoleMode(console, originalConsoleMode | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
	if (live)
		output << "\x1b[?1049h\x1b[?25l" << std::flush;
}

ConsoleRenderer::~ConsoleRenderer() {
	restoreConsole();
}

void ConsoleRenderer::restoreConsole() {
	if (!live)
		return;
	output << "\x1b[?1049l\x1b[?25h" << std::flush;
	SetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), originalConsoleMode);
	live = false;
}

void ConsoleRenderer::render(const Simulation& simulation) {
	if (!live)
		return;
	CONSOLE_SCREEN_BUFFER_INFO window{};
	if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &window)) {
		const int columns = window.srWindow.Right - window.srWindow.Left + 1;
		const int rows = window.srWindow.Bottom - window.srWindow.Top + 1;
		output << ("\x1b[H" + makeFrame(simulation, columns, rows) + "\x1b[J") << std::flush;
	}
}

std::string ConsoleRenderer::makeFrame(const Simulation& simulation, int columns, int rows) const {
	const auto& elevators = simulation.getElevators();
	const int floorCount = simulation.getFloorCount();
	const auto floorWidth = static_cast<int>(std::max(std::size_t{5}, std::to_string(floorCount).size()));
	const auto carLabelWidth = static_cast<int>(std::max(std::size_t{4}, 1 + std::to_string(elevators.size()).size()));
	const int carWidth = carLabelWidth / 2 * 2 + 1;
	const std::size_t tablePrefixWidth = floorWidth + 4 + elevators.size() * (carWidth + 3);
	const bool compact = tablePrefixWidth + 12 >= static_cast<std::size_t>(columns);
	const int waitingWidth = compact ? 0 : std::max(7, columns - static_cast<int>(tablePrefixWidth) - 4);

	std::vector<std::string> names;
	std::map<int, std::vector<std::string>, std::greater<>> waiting;
	std::map<int, std::vector<std::size_t>, std::greater<>> activeFloors;
	for (std::size_t index = 0; index < elevators.size(); ++index) {
		names.push_back('E' + std::to_string(index + 1));
		const Elevator& elevator = elevators[index];
		activeFloors[elevator.getCurrentFloor()].push_back(index);
		for (std::size_t i = 0; i < elevator.getAssignedPassengerCount(); ++i) {
			const Passenger& passenger = elevator.getAssignedPassenger(i);
			activeFloors.try_emplace(passenger.getInitialPos());
			waiting[passenger.getInitialPos()].push_back(waitingLabel(passenger, names.back(), mode));
		}
	}

	std::ostringstream frame;
	std::vector<std::string> lines;
	const auto addLine = [&frame, &lines] {
		lines.push_back(frame.str());
		frame.str("");
	};
	const auto& passengers = simulation.getPassengers();
	const auto completed = std::ranges::count_if(passengers, [](const Passenger& passenger) {
		return passenger.getState() == PassengerState::Completed;
	});
	frame << "TIME " << simulation.getTime() << "s   " << algorithmName
		<< "   DONE " << completed << '/' << passengers.size();
	addLine();
	frame << '[' << up << "]/[" << down << "] Moving   [S] Stopped (+ departure direction)   [I] Idle";
	addLine();

	const auto cell = [&frame](std::string_view value, int width, bool centered = false) {
		const auto padding = std::max(0, width - static_cast<int>(glyphCount(value)));
		const auto left = centered ? padding / 2 : 0;
		frame << "| " << std::string(left, ' ') << value << std::string(padding - left, ' ') << ' ';
	};
	std::string border = '+' + std::string(floorWidth + 2, '-');
	if (!compact) {
		for (std::size_t index = 0; index < names.size(); ++index)
			border += '+' + std::string(carWidth + 2, '-');
		border += '+' + std::string(waitingWidth + 2, '-') + '+';
		frame << border;
		addLine();
		cell("FLOOR", floorWidth);
		for (const auto& name : names)
			cell(name, carWidth, true);
		cell("WAITING", waitingWidth);
		frame << '|';
		addLine();
		frame << border;
		addLine();
	}

	const auto onboardRows = std::min(elevators.size(), static_cast<std::size_t>(std::max(1, (rows - 8) / 4)));
	const int floorRows = std::max(1, rows - static_cast<int>(lines.size()) - static_cast<int>(onboardRows) - 2);
	const bool activeOnly = floorCount > floorRows;
	const auto addFloor = [&](int floor) {
		const auto people = waiting.find(floor);
		if (compact) {
			frame << floor << "F";
			const auto cars = activeFloors.find(floor);
			if (cars != activeFloors.end())
				for (std::size_t index : cars->second)
					frame << ' ' << names[index] << elevatorMarker(elevators[index].getState());
			if (people != waiting.end())
				frame << "  WAIT " << joinLabels(people->second, columns);
		} else {
			cell(std::to_string(floor), floorWidth);
			for (const Elevator& elevator : elevators)
				cell(floor == elevator.getCurrentFloor() ? elevatorMarker(elevator.getState()) : "|", carWidth, true);
			cell(people == waiting.end() ? "" : joinLabels(people->second, waitingWidth), waitingWidth);
			frame << '|';
		}
		addLine();
	};
	if (activeOnly) {
		const auto pageSize = static_cast<std::size_t>(std::max(1, floorRows - 1));
		const auto pages = (activeFloors.size() + pageSize - 1) / pageSize;
		const auto page = simulation.getTime() % pages;
		frame << "Active floors " << page + 1 << '/' << pages << " (" << floorCount << " floors total)";
		addLine();
		auto floor = activeFloors.begin();
		std::advance(floor, page * pageSize);
		for (std::size_t count = 0; count < pageSize && floor != activeFloors.end(); ++count, ++floor)
			addFloor(floor->first);
	} else {
		for (int floor = floorCount; floor > 0; --floor)
			addFloor(floor);
	}
	if (!compact) {
		frame << border;
		addLine();
	}

	const auto onboardPages = (elevators.size() + onboardRows - 1) / onboardRows;
	const auto onboardPage = simulation.getTime() % onboardPages;
	const auto firstCar = onboardPage * onboardRows;
	const auto lastCar = std::min(firstCar + onboardRows, elevators.size());
	for (std::size_t index = firstCar; index < lastCar; ++index) {
		const Elevator& elevator = elevators[index];
		std::vector<std::string> labels;
		for (std::size_t i = 0; i < elevator.getCurrentPassengerCount(); ++i)
			labels.push_back(onboardLabel(elevator.getCurrentPassenger(i), mode));
		frame << "ONBOARD " << names[index] << ' ' << labels.size() << '/' << elevator.getCapacity();
		if (onboardPages > 1)
			frame << " (" << onboardPage + 1 << '/' << onboardPages << ')';
		const auto available = std::max(0, columns - 2 - static_cast<int>(frame.tellp()));
		if (!labels.empty())
			frame << ' ' << joinLabels(labels, static_cast<std::size_t>(available));
		addLine();
	}

	std::string result;
	const auto width = static_cast<std::size_t>(std::max(0, columns - 1));
	for (std::size_t index = 0; index < lines.size() && index + 1 < static_cast<std::size_t>(rows); ++index) {
		const auto& line = lines[index];
		if (glyphCount(line) > width && width > 3) {
			result += clipGlyphs(line, width - 3);
			result += "...";
		} else {
			result += clipGlyphs(line, width);
		}
		result += "\x1b[K\r\n";
	}
	return result;
}

void ConsoleRenderer::finish(const Simulation& simulation) {
	restoreConsole();
	const auto report = StatisticsAnalyzer::analyze(simulation);
	const auto& stats = report.summary;
	std::ostringstream summary;
	summary << "\nReplay: " << algorithmName << (stats.completed ? " (completed)\n" : " (time limit reached)\n")
		<< "Completed: " << stats.completedPassengers << '/' << report.passengers.size() << '\n'
		<< "Elapsed simulation time: " << simulation.getTime() << " s\n"
		<< std::fixed << std::setprecision(2);
	if (stats.completedPassengers > 0) {
		summary << "Average wait: " << stats.averageWaitingTime() << " s\n"
			<< "Average ride: " << stats.averageRidingTime() << " s\n"
			<< "Average total time: " << stats.averageTripTime() << " s\n";
	} else {
		summary << "Average wait: N/A\nAverage ride: N/A\nAverage total time: N/A\n";
	}
	summary << "Total distance: " << stats.totalDistance << " floors\n";
	if (mode == Mode::Detailed) {
		const auto displayTime = [](std::optional<unsigned int> time) {
			return time ? std::to_string(*time) : std::string{"N/A"};
		};
		if (!report.passengers.empty()) {
			summary << "\nPassenger times (s)\n" << std::setw(10) << "Passenger"
				<< std::setw(10) << "Appeared" << std::setw(10) << "Boarded" << std::setw(10) << "Alighted"
				<< std::setw(8) << "Wait" << std::setw(8) << "Ride" << std::setw(8) << "Total" << '\n';
			for (const auto& passenger : report.passengers) {
				summary << std::setw(10) << passenger.symbol << std::setw(10) << displayTime(passenger.appearanceTime)
					<< std::setw(10) << displayTime(passenger.boardingTime)
					<< std::setw(10) << displayTime(passenger.alightingTime)
					<< std::setw(8) << displayTime(passenger.waitingTime())
					<< std::setw(8) << displayTime(passenger.ridingTime())
					<< std::setw(8) << displayTime(passenger.tripTime()) << '\n';
			}
		}
		summary << "\nElevator distances (floors)\n";
		for (std::size_t index = 0; index < report.elevatorDistances.size(); ++index)
			summary << 'E' << index + 1 << ": " << report.elevatorDistances[index] << '\n';
	}
	output << summary.str();
}
