#pragma once

#include <vector>

// Manual segment tree for inclusive range sums and point updates.
// Array positions are 1-based so they line up with the HLD flattened array.
// A point update rewrites one leaf and walks back to the root.
// The tree is never rebuilt for an update.
class SegmentTree {
public:
    struct NodeView {
        int index = 0;
        int parentIndex = 0;
        int leftChild = 0;
        int rightChild = 0;
        int rangeL = 0;
        int rangeR = 0;
        long long sum = 0;
        bool leaf = false;
    };

    // One canonical segment-tree node that covers part of a query range.
    struct CoverNode {
        int index = 0;
        int rangeL = 0;
        int rangeR = 0;
        long long sum = 0;
    };

    SegmentTree() = default;

    // values[0] is unused. values[1..n] are the leaf values.
    void build(const std::vector<long long>& values);
    void update(int index, long long value);
    long long query(int left, int right) const;
    long long rangeSum(int left, int right) const;

    int size() const { return n_; }
    bool empty() const { return n_ <= 0; }
    long long leafValue(int index) const;

    // Live snapshot used by the segment-tree visualization.
    std::vector<NodeView> snapshot() const;

    // Root-to-leaf indexes touched by a point update at this position.
    // The leaf is the last element.
    std::vector<int> rootToLeaf(int index) const;

    // Disjoint canonical nodes whose union is exactly [left, right].
    std::vector<CoverNode> cover(int left, int right) const;

private:
    void buildRec(int node, int left, int right, const std::vector<long long>& values);
    void updateRec(int node, int left, int right, int index, long long value);
    long long queryRec(int node, int left, int right, int queryLeft, int queryRight) const;
    void snapshotRec(int node, int left, int right, int parent, std::vector<NodeView>& out) const;
    void coverRec(int node, int left, int right, int queryLeft, int queryRight,
                  std::vector<CoverNode>& out) const;

    int n_ = 0;
    std::vector<long long> tree_;
    std::vector<long long> leaves_;
};
