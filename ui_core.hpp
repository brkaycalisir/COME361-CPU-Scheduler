#ifndef UI_CORE_HPP
#define UI_CORE_HPP

#include <string>
#include <vector>
#include "scheduler.hpp"

// Helper functions used by the GUI that do not depend on the window system.

// Converts text into a process list. Each line: "arrival burst priority"
// (priority defaults to 1 if omitted). On invalid input returns false and writes the reason to error.
bool parse_processes(const std::string& text, std::vector<Process>& out, std::string& error);

// Converts a result into text for a Windows edit box (line ending: \r\n)
std::string format_result(const ScheduleResult& r);

// Writes the averages of several algorithms as a table
std::string format_comparison(const std::vector<ScheduleResult>& results);

#endif
