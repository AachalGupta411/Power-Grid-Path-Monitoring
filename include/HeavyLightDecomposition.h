#pragma once

#include "SegmentTree.h"

#include <utility>
#include <vector>

// One contiguous piece of a path after Heavy-Light Decomposition.
// leftPos and rightPos are inclusive indexes in the flattened array.
struct ChainSegment {
    int chainHead = 0;
    int topNode = 0;
    int deepNode = 0;
    int leftPos = 0;
    int rightPos = 0;
    long long sum = 0;
    std::vector<SegmentTree::CoverNode> cover;
};

// Heavy-Light Decomposition of a tree rooted at station 1.
//
// Arrays maintained for every station (index 0 is unused):
//   parent[]       parent in the rooted tree, 0 for the root
//   depth[]        distance from station 1
//   subtreeSize[]  number of stations in this subtree
//   heavy[]        child with the largest subtree, or 0 if this is a leaf
//   head[]         first station of this node's heavy chain
//   pos[]          position in the flattened array
//   nodeLoad[]     current electrical load
//   baseArray[]    loads rewritten in flattened HLD order
//
// Any path is split into O(log N) chain segments. Each segment is a
// contiguous range of baseArray, so a segment tree can sum it in O(log N).
// A path query is therefore O(log^2 N). A load update is O(log N) and does
// not rebuild the decomposition.
class HeavyLightDecomposition {
public:
    HeavyLightDecomposition() = default;

    // adj and loads are 1-indexed (slot 0 unused). The graph must be a tree.
    void build(int nodeCount, const std::vector<std::vector<int>>& adj,
               const std::vector<long long>& loads);

    void dfs();
    void decompose();

    // Point update. Returns the flattened position that changed.
    int updateLoad(int node, long long value);

    // Path sum computed only through chain segments and the segment tree.
    long long queryPath(int u, int v) const;

    // Same query, also recording every chain segment and segment-tree cover.
    long long queryPath(int u, int v, std::vector<ChainSegment>& segments) const;

    // Stations on the unique path from u to v, in order.
    // Used only to draw the path. The numeric answer does not come from here.
    std::vector<int> getPathNodes(int u, int v) const;

    int getParent(int node) const;
    int getDepth(int node) const;
    int getSubtreeSize(int node) const;
    int getHeavyChild(int node) const;
    int getChainHead(int node) const;
    int getPosition(int node) const;
    long long getNodeLoad(int node) const;
    int getNodeAtPosition(int position) const;
    long long getBaseValue(int position) const;

    int nodeCount() const { return n_; }
    int heavyChainCount() const;
    bool isHeavyEdge(int a, int b) const;

    const std::vector<std::vector<int>>& adjacency() const { return adjacency_; }
    const std::vector<int>& childrenOf(int node) const;
    const std::vector<long long>& getBaseArray() const { return baseArray_; }
    const std::vector<int>& getNodeAtPositionArray() const { return nodeAtPos_; }
    const SegmentTree& segmentTree() const { return segmentTree_; }

private:
    bool validNode(int node) const;

    int n_ = 0;
    std::vector<std::vector<int>> adjacency_;
    std::vector<std::vector<int>> children_;
    std::vector<int> parent_;
    std::vector<int> depth_;
    std::vector<int> subtreeSize_;
    std::vector<int> heavy_;
    std::vector<int> head_;
    std::vector<int> pos_;
    std::vector<int> nodeAtPos_;
    std::vector<long long> nodeLoad_;
    std::vector<long long> baseArray_;
    SegmentTree segmentTree_;
    std::vector<int> emptyChildren_;
};
