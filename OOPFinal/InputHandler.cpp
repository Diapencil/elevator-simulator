#include "InputHandler.h"
#include "Simulation.h"
#include <charconv>
#include <limits>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>

namespace {
constexpr int maxPassengerCount = '~' - '!' + 1;

std::optional<int> parseInteger(std::string_view token) {
	int value;
	const auto end = token.data() + token.size();
	const auto [next, error] = std::from_chars(token.data(), end, value);
	if (error != std::errc{} || next != end)
		return std::nullopt;
	return value;
}

std::optional<int> readInteger(std::istream& input, std::ostream& output,
	std::string_view prompt, int minimum, int maximum, std::optional<int> defaultValue = std::nullopt) {
	for (std::string line;;) {
		output << prompt;
		if (defaultValue)
			output << " [" << *defaultValue << "]";
		output << ": " << std::flush;
		if (!std::getline(input, line))
			return std::nullopt;

		std::istringstream fields(line);
		std::string token, extra;
		if (!(fields >> token) && defaultValue)
			return defaultValue;
		if (!token.empty() && !(fields >> extra)) {
			const auto value = parseInteger(token);
			if (value && *value >= minimum && *value <= maximum)
				return value;
		}
		output << "Enter a whole number from " << minimum << " to " << maximum << ".\n";
	}
}

std::optional<PassengerData> readPassenger(std::istream& input, std::ostream& output,
	int number, int floorCount, std::set<char>& usedSymbols) {
	for (std::string line;;) {
		output << "Passenger " << number << " (symbol time start destination): " << std::flush;
		if (!std::getline(input, line))
			return std::nullopt;

		std::istringstream fields(line);
		std::string symbol, timeText, startText, destinationText, extra;
		if (!(fields >> symbol >> timeText >> startText >> destinationText) || fields >> extra) {
			output << "Enter four space-separated fields, for example A 0 1 10.\n";
			continue;
		}
		if (symbol.size() != 1 || symbol.front() < '!' || symbol.front() > '~') {
			output << "Use one printable ASCII character for the passenger symbol.\n";
			continue;
		}
		if (usedSymbols.contains(symbol.front())) {
			output << "That passenger symbol is already in use.\n";
			continue;
		}

		const auto time = parseInteger(timeText);
		const auto start = parseInteger(startText);
		const auto destination = parseInteger(destinationText);
		if (!time || *time < 0 || static_cast<unsigned int>(*time) >= Simulation::timeLimit) {
			output << "Enter an appearance time from 0 to " << Simulation::timeLimit - 1 << ".\n";
			continue;
		}
		if (!start || !destination || *start < 1 || *start > floorCount
			|| *destination < 1 || *destination > floorCount) {
			output << "Enter whole floor numbers from 1 to " << floorCount << ".\n";
			continue;
		}
		if (*start == *destination) {
			output << "The start and destination floors must be different.\n";
			continue;
		}

		usedSymbols.insert(symbol.front());
		return PassengerData{symbol.front(), static_cast<unsigned int>(*time), *start, *destination};
	}
}
}

std::optional<SimulationInput> InputHandler::read(std::istream& input, std::ostream& output) {
	constexpr int maxInt = std::numeric_limits<int>::max();
	const auto floorCount = readInteger(input, output, "Building floors", 1, maxInt, 20);
	if (!floorCount)
		return std::nullopt;
	const auto elevatorCount = readInteger(input, output, "Number of elevators", 1, maxInt, 3);
	if (!elevatorCount)
		return std::nullopt;
	const auto capacity = readInteger(input, output, "Capacity per elevator", 1, maxInt, 10);
	if (!capacity)
		return std::nullopt;

	SimulationInput result{*floorCount, *capacity, {}, {}};
	for (int index = 0; index < *elevatorCount; ++index) {
		const auto floor = readInteger(input, output, "Starting floor for elevator "
			+ std::to_string(index + 1), 1, *floorCount, 1);
		if (!floor)
			return std::nullopt;
		result.initialFloors.push_back(*floor);
	}

	// A one-floor building permits no trips. Each trip otherwise needs a unique symbol.
	const int passengerLimit = *floorCount == 1 ? 0 : maxPassengerCount;
	const auto passengerCount = readInteger(input, output, "Number of passengers", 0, passengerLimit);
	if (!passengerCount)
		return std::nullopt;

	std::set<char> usedSymbols;
	for (int index = 0; index < *passengerCount; ++index) {
		const auto passenger = readPassenger(input, output, index + 1, *floorCount, usedSymbols);
		if (!passenger)
			return std::nullopt;
		result.passengers.push_back(*passenger);
	}
	return result;
}
