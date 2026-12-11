#pragma once

#include <string>
#include <utility>
#include <vector>

// Checks that a network is a tree on stations 1..n before HLD runs.
// Returns an empty string when the network is valid, otherwise a message
// that can be shown directly in the console or the dashboard.
class TreeValidator {
public:
    static std::string validate(int nodeCount,
                                const std::vector<std::pair<int, int>>& edges);
};
