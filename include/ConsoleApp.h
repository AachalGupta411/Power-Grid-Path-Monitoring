#pragma once

#include <iosfwd>

// Terminal front end. Reads the assignment input format and writes the
// assignment output format. Uses PowerGrid, so the numbers are the same
// ones the dashboard gets from HLD and the segment tree.
int runConsole(std::istream& in, std::ostream& out, std::ostream& err);

void printUsage(std::ostream& out, bool guiAvailable);
