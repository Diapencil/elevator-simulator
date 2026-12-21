#pragma once
#include <iosfwd>
#include <optional>
#include <vector>
#include "PassengerData.h"

struct SimulationInput {
	int floorCount;
	int capacity;
	std::vector<int> initialFloors;
	std::vector<PassengerData> passengers;
};

class InputHandler {
public:
	// Returns no input if the stream ends before the setup is complete.
	static std::optional<SimulationInput> read(std::istream& input, std::ostream& output);
};
