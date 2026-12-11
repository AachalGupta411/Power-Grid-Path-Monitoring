#include "TreeValidator.h"

#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

class DisjointSet {
public:
    explicit DisjointSet(int n) : parent_(static_cast<std::size_t>(n + 1)), rank_(static_cast<std::size_t>(n + 1), 0) {
        for (int i = 0; i <= n; ++i) {
            parent_[static_cast<std::size_t>(i)] = i;
        }
    }

    int find(int x) {
        while (parent_[static_cast<std::size_t>(x)] != x) {
            parent_[static_cast<std::size_t>(x)] = parent_[static_cast<std::size_t>(parent_[static_cast<std::size_t>(x)])];
            x = parent_[static_cast<std::size_t>(x)];
        }
        return x;
    }

    // Returns false when both stations are already in the same component.
    bool unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) {
            return false;
        }
        if (rank_[static_cast<std::size_t>(a)] < rank_[static_cast<std::size_t>(b)]) {
            std::swap(a, b);
        }
        parent_[static_cast<std::size_t>(b)] = a;
        if (rank_[static_cast<std::size_t>(a)] == rank_[static_cast<std::size_t>(b)]) {
            ++rank_[static_cast<std::size_t>(a)];
        }
        return true;
    }

private:
    std::vector<int> parent_;
    std::vector<int> rank_;
};

}  // namespace

std::string TreeValidator::validate(int nodeCount, const std::vector<std::pair<int, int>>& edges) {
    if (nodeCount <= 0) {
        return "Number of stations must be a positive integer.";
    }

    for (const auto& edge : edges) {
        const int u = edge.first;
        const int v = edge.second;
        if (u < 1 || u > nodeCount) {
            std::ostringstream message;
            message << "Station ID " << u << " is invalid. IDs must be between 1 and " << nodeCount << ".";
            return message.str();
        }
        if (v < 1 || v > nodeCount) {
            std::ostringstream message;
            message << "Station ID " << v << " is invalid. IDs must be between 1 and " << nodeCount << ".";
            return message.str();
        }
        if (u == v) {
            std::ostringstream message;
            message << "Self-loop at station " << u << " is not allowed.";
            return message.str();
        }
    }

    std::set<std::pair<int, int>> seen;
    for (const auto& edge : edges) {
        int u = edge.first;
        int v = edge.second;
        if (u > v) {
            std::swap(u, v);
        }
        if (!seen.insert({u, v}).second) {
            std::ostringstream message;
            message << "Duplicate connection between station " << u << " and station " << v << ".";
            return message.str();
        }
    }

    const int edgeCount = static_cast<int>(edges.size());
    if (edgeCount != nodeCount - 1) {
        std::ostringstream message;
        message << "A tree with " << nodeCount << " stations must have exactly " << (nodeCount - 1)
                << " connections, but " << edgeCount << " were given.";
        return message.str();
    }

    DisjointSet components(nodeCount);
    for (const auto& edge : edges) {
        if (!components.unite(edge.first, edge.second)) {
            int u = edge.first;
            int v = edge.second;
            if (u > v) {
                std::swap(u, v);
            }
            std::ostringstream message;
            message << "Cycle detected. The connection between station " << u << " and station " << v
                    << " would create a cycle.";
            return message.str();
        }
    }

    const int rootComponent = components.find(1);
    for (int station = 1; station <= nodeCount; ++station) {
        if (components.find(station) != rootComponent) {
            std::ostringstream message;
            message << "The network is disconnected. Station " << station
                    << " is not reachable from station 1.";
            return message.str();
        }
    }
    return "";
}
