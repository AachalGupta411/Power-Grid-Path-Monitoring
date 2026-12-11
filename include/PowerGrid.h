#pragma once

#include "HeavyLightDecomposition.h"
#include "TreeValidator.h"

#include <string>
#include <utility>
#include <vector>

enum class HighlightMode {
    None,
    Update,
    Query
};

struct UpdateTrace {
    bool valid = false;
    int node = 0;
    int position = 0;
    long long previousLoad = 0;
    long long newLoad = 0;
    std::vector<int> affectedTreeNodes;
};

struct QueryTrace {
    bool valid = false;
    int u = 0;
    int v = 0;
    long long total = 0;
    std::vector<int> pathNodes;
    std::vector<ChainSegment> segments;
};

// The power grid is a tree: stations are nodes, connections are edges,
// and each station stores an electrical load. This class owns the HLD
// and the segment tree and is shared by the console and the Qt dashboard.
class PowerGrid {
public:
    bool loadNetwork(int nodeCount, const std::vector<long long>& loads,
                     const std::vector<std::pair<int, int>>& edges,
                     std::string& error);
    void reset();

    bool updateLoad(int node, long long newLoad, std::string& error);
    bool queryPath(int u, int v, long long& total, std::string& error);

    bool hasNetwork() const { return nodeCount_ > 0; }
    int nodeCount() const { return nodeCount_; }
    int edgeCount() const { return static_cast<int>(edges_.size()); }
    int heavyChainCount() const;
    int operationCount() const { return operationCount_; }

    long long loadOf(int node) const;
    const std::vector<std::pair<int, int>>& edges() const { return edges_; }
    const HeavyLightDecomposition& decomposition() const { return hld_; }

    HighlightMode highlightMode() const { return highlight_; }
    const UpdateTrace& lastUpdate() const { return lastUpdate_; }
    const QueryTrace& lastQuery() const { return lastQuery_; }

private:
    static std::vector<long long> normalizeLoads(int nodeCount,
                                                 const std::vector<long long>& loads,
                                                 std::string& error);

    int nodeCount_ = 0;
    int operationCount_ = 0;
    std::vector<std::pair<int, int>> edges_;
    HeavyLightDecomposition hld_;
    HighlightMode highlight_ = HighlightMode::None;
    UpdateTrace lastUpdate_;
    QueryTrace lastQuery_;
};
