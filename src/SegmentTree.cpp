#include "SegmentTree.h"

#include <algorithm>
#include <stdexcept>

void SegmentTree::build(const std::vector<long long>& values) {
    if (values.empty()) {
        n_ = 0;
        tree_.clear();
        leaves_.clear();
        return;
    }
    n_ = static_cast<int>(values.size()) - 1;
    if (n_ < 0) {
        n_ = 0;
    }
    leaves_.assign(static_cast<std::size_t>(n_) + 1, 0);
    for (int i = 1; i <= n_; ++i) {
        leaves_[static_cast<std::size_t>(i)] = values[static_cast<std::size_t>(i)];
    }
    tree_.assign(static_cast<std::size_t>(4 * std::max(n_, 1) + 5), 0);
    if (n_ == 0) {
        return;
    }
    buildRec(1, 1, n_, values);
}

void SegmentTree::buildRec(int node, int left, int right, const std::vector<long long>& values) {
    if (left == right) {
        tree_[static_cast<std::size_t>(node)] = values[static_cast<std::size_t>(left)];
        return;
    }
    const int mid = left + (right - left) / 2;
    buildRec(node * 2, left, mid, values);
    buildRec(node * 2 + 1, mid + 1, right, values);
    tree_[static_cast<std::size_t>(node)] =
        tree_[static_cast<std::size_t>(node * 2)] +
        tree_[static_cast<std::size_t>(node * 2 + 1)];
}

void SegmentTree::update(int index, long long value) {
    if (index < 1 || index > n_) {
        throw std::out_of_range("Segment tree update index is out of range");
    }
    leaves_[static_cast<std::size_t>(index)] = value;
    updateRec(1, 1, n_, index, value);
}

void SegmentTree::updateRec(int node, int left, int right, int index, long long value) {
    if (left == right) {
        tree_[static_cast<std::size_t>(node)] = value;
        return;
    }
    const int mid = left + (right - left) / 2;
    if (index <= mid) {
        updateRec(node * 2, left, mid, index, value);
    } else {
        updateRec(node * 2 + 1, mid + 1, right, index, value);
    }
    // Recompute only the ancestors of the changed leaf.
    tree_[static_cast<std::size_t>(node)] =
        tree_[static_cast<std::size_t>(node * 2)] +
        tree_[static_cast<std::size_t>(node * 2 + 1)];
}

long long SegmentTree::query(int left, int right) const {
    if (n_ <= 0 || left > right) {
        return 0;
    }
    if (left < 1) {
        left = 1;
    }
    if (right > n_) {
        right = n_;
    }
    if (left > right) {
        return 0;
    }
    return queryRec(1, 1, n_, left, right);
}

long long SegmentTree::rangeSum(int left, int right) const {
    return query(left, right);
}

long long SegmentTree::queryRec(int node, int left, int right, int queryLeft, int queryRight) const {
    if (queryRight < left || right < queryLeft) {
        return 0;
    }
    if (queryLeft <= left && right <= queryRight) {
        return tree_[static_cast<std::size_t>(node)];
    }
    const int mid = left + (right - left) / 2;
    return queryRec(node * 2, left, mid, queryLeft, queryRight) +
           queryRec(node * 2 + 1, mid + 1, right, queryLeft, queryRight);
}

long long SegmentTree::leafValue(int index) const {
    if (index < 1 || index > n_) {
        return 0;
    }
    return leaves_[static_cast<std::size_t>(index)];
}

std::vector<SegmentTree::NodeView> SegmentTree::snapshot() const {
    std::vector<NodeView> nodes;
    if (n_ <= 0) {
        return nodes;
    }
    snapshotRec(1, 1, n_, 0, nodes);
    return nodes;
}

void SegmentTree::snapshotRec(int node, int left, int right, int parent,
                              std::vector<NodeView>& out) const {
    NodeView view;
    view.index = node;
    view.parentIndex = parent;
    view.rangeL = left;
    view.rangeR = right;
    view.sum = tree_[static_cast<std::size_t>(node)];
    view.leaf = (left == right);
    if (!view.leaf) {
        view.leftChild = node * 2;
        view.rightChild = node * 2 + 1;
    }
    out.push_back(view);
    if (view.leaf) {
        return;
    }
    const int mid = left + (right - left) / 2;
    snapshotRec(node * 2, left, mid, node, out);
    snapshotRec(node * 2 + 1, mid + 1, right, node, out);
}

std::vector<int> SegmentTree::rootToLeaf(int index) const {
    std::vector<int> path;
    if (index < 1 || index > n_) {
        return path;
    }
    int node = 1;
    int left = 1;
    int right = n_;
    while (true) {
        path.push_back(node);
        if (left == right) {
            break;
        }
        const int mid = left + (right - left) / 2;
        if (index <= mid) {
            node *= 2;
            right = mid;
        } else {
            node = node * 2 + 1;
            left = mid + 1;
        }
    }
    return path;
}

std::vector<SegmentTree::CoverNode> SegmentTree::cover(int left, int right) const {
    std::vector<CoverNode> nodes;
    if (n_ <= 0 || left > right) {
        return nodes;
    }
    if (left < 1) {
        left = 1;
    }
    if (right > n_) {
        right = n_;
    }
    if (left > right) {
        return nodes;
    }
    coverRec(1, 1, n_, left, right, nodes);
    return nodes;
}

void SegmentTree::coverRec(int node, int left, int right, int queryLeft, int queryRight,
                           std::vector<CoverNode>& out) const {
    if (queryRight < left || right < queryLeft) {
        return;
    }
    if (queryLeft <= left && right <= queryRight) {
        CoverNode coverNode;
        coverNode.index = node;
        coverNode.rangeL = left;
        coverNode.rangeR = right;
        coverNode.sum = tree_[static_cast<std::size_t>(node)];
        out.push_back(coverNode);
        return;
    }
    const int mid = left + (right - left) / 2;
    coverRec(node * 2, left, mid, queryLeft, queryRight, out);
    coverRec(node * 2 + 1, mid + 1, right, queryLeft, queryRight, out);
}
