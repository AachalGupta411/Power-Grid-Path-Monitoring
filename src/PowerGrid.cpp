#include "PowerGrid.h"

#include <sstream>

std::vector<long long> PowerGrid::normalizeLoads(int nodeCount,
                                                 const std::vector<long long>& loads,
                                                 std::string& error) {
    std::vector<long long> normalized(static_cast<std::size_t>(nodeCount + 1), 0);
    if (static_cast<int>(loads.size()) == nodeCount) {
        for (int i = 0; i < nodeCount; ++i) {
            normalized[static_cast<std::size_t>(i + 1)] = loads[static_cast<std::size_t>(i)];
        }
        return normalized;
    }
    if (static_cast<int>(loads.size()) == nodeCount + 1) {
        for (int i = 1; i <= nodeCount; ++i) {
            normalized[static_cast<std::size_t>(i)] = loads[static_cast<std::size_t>(i)];
        }
        return normalized;
    }
    std::ostringstream message;
    message << "Expected " << nodeCount << " station loads, but received " << loads.size()
            << (loads.size() == 1 ? " value." : " values.");
    error = message.str();
    return {};
}

bool PowerGrid::loadNetwork(int nodeCount, const std::vector<long long>& loads,
                            const std::vector<std::pair<int, int>>& edges, std::string& error) {
    error.clear();
    const std::string structureError = TreeValidator::validate(nodeCount, edges);
    if (!structureError.empty()) {
        error = structureError;
        return false;
    }
    const std::vector<long long> normalized = normalizeLoads(nodeCount, loads, error);
    if (!error.empty()) {
        return false;
    }

    std::vector<std::vector<int>> adjacency(static_cast<std::size_t>(nodeCount + 1));
    for (const auto& edge : edges) {
        adjacency[static_cast<std::size_t>(edge.first)].push_back(edge.second);
        adjacency[static_cast<std::size_t>(edge.second)].push_back(edge.first);
    }

    HeavyLightDecomposition built;
    built.build(nodeCount, adjacency, normalized);

    nodeCount_ = nodeCount;
    edges_ = edges;
    hld_ = std::move(built);
    operationCount_ = 0;
    highlight_ = HighlightMode::None;
    lastUpdate_ = UpdateTrace{};
    lastQuery_ = QueryTrace{};
    return true;
}

void PowerGrid::reset() {
    nodeCount_ = 0;
    operationCount_ = 0;
    edges_.clear();
    hld_ = HeavyLightDecomposition{};
    highlight_ = HighlightMode::None;
    lastUpdate_ = UpdateTrace{};
    lastQuery_ = QueryTrace{};
}

bool PowerGrid::updateLoad(int node, long long newLoad, std::string& error) {
    error.clear();
    if (!hasNetwork()) {
        error = "Load a network before updating a station.";
        return false;
    }
    if (node < 1 || node > nodeCount_) {
        std::ostringstream message;
        message << "Station ID " << node << " is invalid. This network has stations 1 to " << nodeCount_ << ".";
        error = message.str();
        return false;
    }

    UpdateTrace trace;
    trace.valid = true;
    trace.node = node;
    trace.previousLoad = hld_.getNodeLoad(node);
    trace.newLoad = newLoad;
    trace.position = hld_.updateLoad(node, newLoad);
    trace.affectedTreeNodes = hld_.segmentTree().rootToLeaf(trace.position);

    lastUpdate_ = std::move(trace);
    highlight_ = HighlightMode::Update;
    ++operationCount_;
    return true;
}

bool PowerGrid::queryPath(int u, int v, long long& total, std::string& error) {
    error.clear();
    if (!hasNetwork()) {
        error = "Load a network before calculating a path load.";
        return false;
    }
    if (u < 1 || u > nodeCount_) {
        std::ostringstream message;
        message << "Starting station " << u << " is invalid. This network has stations 1 to " << nodeCount_ << ".";
        error = message.str();
        return false;
    }
    if (v < 1 || v > nodeCount_) {
        std::ostringstream message;
        message << "Destination station " << v << " is invalid. This network has stations 1 to " << nodeCount_ << ".";
        error = message.str();
        return false;
    }

    QueryTrace trace;
    trace.valid = true;
    trace.u = u;
    trace.v = v;
    trace.total = hld_.queryPath(u, v, trace.segments);
    trace.pathNodes = hld_.getPathNodes(u, v);
    total = trace.total;
    lastQuery_ = std::move(trace);
    highlight_ = HighlightMode::Query;
    ++operationCount_;
    return true;
}

int PowerGrid::heavyChainCount() const {
    if (!hasNetwork()) {
        return 0;
    }
    return hld_.heavyChainCount();
}

long long PowerGrid::loadOf(int node) const {
    if (!hasNetwork()) {
        return 0;
    }
    return hld_.getNodeLoad(node);
}
