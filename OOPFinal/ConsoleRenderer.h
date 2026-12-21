#pragma once
#include <iosfwd>
#include <string>
#include <string_view>

class Simulation;

class ConsoleRenderer {
public:
	enum class Mode { Basic, Detailed };

	ConsoleRenderer(std::ostream& output, std::string_view algorithmName, Mode mode);
	~ConsoleRenderer();
	ConsoleRenderer(const ConsoleRenderer&) = delete;
	ConsoleRenderer& operator=(const ConsoleRenderer&) = delete;

	void render(const Simulation& simulation);
	void finish(const Simulation& simulation);

private:
	std::ostream& output;
	std::string algorithmName;
	Mode mode;
	bool live = false;
	unsigned long originalConsoleMode = 0;

	std::string makeFrame(const Simulation& simulation, int columns, int rows) const;
	void restoreConsole();
};
