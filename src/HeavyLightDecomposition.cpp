#include "HeavyLightDecomposition.h"

#include <algorithm>
#include <utility>

void HeavyLightDecomposition::build(int nodeCount,
                                    const std::vector<std::vector<int>>& adj,
                                    const std::vector<long long>& loads) {
    n_ = nodeCount;
    adjacency_ = adj;
    if (static_cast<int>(adjacency_.size()) < n_ + 1) {
        adjacency_.resize(static_cast<std::size_t>(n_ + 1));
    }
    nodeLoad_ = loads;
    if (static_cast<int>(nodeLoad_.size()) < n_ + 1) {
        nodeLoad_.resize(static_cast<std::size_t>(n_ + 1), 0);
    }
    if (n_ <= 0) {
        children_.clear();
        parent_.clear();
        depth_.clear();
        subtreeSize_.clear();
        heavy_.clear();
        head_.clear();
        pos_.clear();
        nodeAtPos_.clear();
        baseArray_.clear();
        segmentTree_.build({});
        return;
    }
    dfs();
    decompose();
    segmentTree_.build(baseArray_);
}

bool HeavyLightDecomposition::validNode(int node) const {
    return node >= 1 && node <= n_;
}

void HeavyLightDecomposition::dfs() {
    parent_.assign(static_cast<std::size_t>(n_ + 1), 0);
    depth_.assign(static_cast<std::size_t>(n_ + 1), 0);
    subtreeSize_.assign(static_cast<std::size_t>(n_ + 1), 0);
    heavy_.assign(static_cast<std::size_t>(n_ + 1), 0);
    children_.assign(static_cast<std::size_t>(n_ + 1), {});

    // Iterative DFS so a long straight line of stations cannot overflow the
    // call stack. The frame stores which adjacency edge to try next.
    // Children are finished before their parent, which is the postorder needed
    // for subtree sizes.
    struct Frame {
        int node;
        int nextEdge;
    };
    std::vector<Frame> stack;
    std::vector<char> seen(static_cast<std::size_t>(n_ + 1), 0);
    stack.push_back({1, 0});
    seen[1] = 1;
    parent_[1] = 0;
    depth_[1] = 0;

    while (!stack.empty()) {
        const int node = stack.back().node;
        const int nextEdge = stack.back().nextEdge;
        if (nextEdge < static_cast<int>(adjacency_[static_cast<std::size_t>(node)].size())) {
            stack.back().nextEdge = nextEdge + 1;
            const int child = adjacency_[static_cast<std::size_t>(node)][static_cast<std::size_t>(nextEdge)];
            if (child == parent_[static_cast<std::size_t>(node)] || seen[static_cast<std::size_t>(child)]) {
                continue;
            }
            seen[static_cast<std::size_t>(child)] = 1;
            parent_[static_cast<std::size_t>(child)] = node;
            depth_[static_cast<std::size_t>(child)] = depth_[static_cast<std::size_t>(node)] + 1;
            children_[static_cast<std::size_t>(node)].push_back(child);
            stack.push_back({child, 0});
            continue;
        }

        stack.pop_back();
        subtreeSize_[static_cast<std::size_t>(node)] = 1;
        int largest = 0;
        for (int child : children_[static_cast<std::size_t>(node)]) {
            subtreeSize_[static_cast<std::size_t>(node)] += subtreeSize_[static_cast<std::size_t>(child)];
            // Strict > keeps the earliest child when subtree sizes tie.
            // For the sample network that chooses station 2 under 1, station 4
            // under 2, and station 6 under 3.
            if (subtreeSize_[static_cast<std::size_t>(child)] > largest) {
                largest = subtreeSize_[static_cast<std::size_t>(child)];
                heavy_[static_cast<std::size_t>(node)] = child;
            }
        }
    }
}

void HeavyLightDecomposition::decompose() {
    head_.assign(static_cast<std::size_t>(n_ + 1), 0);
    pos_.assign(static_cast<std::size_t>(n_ + 1), 0);
    nodeAtPos_.assign(static_cast<std::size_t>(n_ + 1), 0);
    baseArray_.assign(static_cast<std::size_t>(n_ + 1), 0);

    // Simulate the usual recursive chain walk:
    //   assign this node to the current chain,
    //   follow the heavy child immediately,
    //   then open a new chain at every light child.
    struct Frame {
        int node;
        int chainHead;
        int stage;
        int nextChild;
    };
    std::vector<Frame> stack;
    stack.push_back({1, 1, 0, 0});
    int timer = 0;

    while (!stack.empty()) {
        Frame frame = stack.back();
        stack.pop_back();
        if (frame.stage == 0) {
            head_[static_cast<std::size_t>(frame.node)] = frame.chainHead;
            pos_[static_cast<std::size_t>(frame.node)] = ++timer;
            nodeAtPos_[static_cast<std::size_t>(timer)] = frame.node;
            baseArray_[static_cast<std::size_t>(timer)] = nodeLoad_[static_cast<std::size_t>(frame.node)];
            frame.stage = 1;
            frame.nextChild = 0;
            stack.push_back(frame);
            const int heavyChild = heavy_[static_cast<std::size_t>(frame.node)];
            if (heavyChild != 0) {
                stack.push_back({heavyChild, frame.chainHead, 0, 0});
            }
            continue;
        }

        const auto& kids = children_[static_cast<std::size_t>(frame.node)];
        if (frame.nextChild >= static_cast<int>(kids.size())) {
            continue;
        }
        const int child = kids[static_cast<std::size_t>(frame.nextChild)];
        ++frame.nextChild;
        stack.push_back(frame);
        if (child != heavy_[static_cast<std::size_t>(frame.node)]) {
            // A light child is the head of a brand new heavy chain.
            stack.push_back({child, child, 0, 0});
        }
    }
}

int HeavyLightDecomposition::updateLoad(int node, long long value) {
    nodeLoad_[static_cast<std::size_t>(node)] = value;
    const int position = pos_[static_cast<std::size_t>(node)];
    baseArray_[static_cast<std::size_t>(position)] = value;
    // The chain layout does not depend on loads, so HLD stays as it is.
    segmentTree_.update(position, value);
    return position;
}

long long HeavyLightDecomposition::queryPath(int u, int v) const {
    std::vector<ChainSegment> ignored;
    return queryPath(u, v, ignored);
}

long long HeavyLightDecomposition::queryPath(int u, int v, std::vector<ChainSegment>& segments) const {
    segments.clear();
    if (!validNode(u) || !validNode(v)) {
        return 0;
    }

    long long total = 0;
    int guard = n_ + 5;
    while (head_[static_cast<std::size_t>(u)] != head_[static_cast<std::size_t>(v)] && guard-- > 0) {
        // Climb the chain whose head is deeper. That chain is not an ancestor
        // of the other head, so the whole prefix from the head to the current
        // node lies on the path.
        if (depth_[static_cast<std::size_t>(head_[static_cast<std::size_t>(u)])] <
            depth_[static_cast<std::size_t>(head_[static_cast<std::size_t>(v)])]) {
            std::swap(u, v);
        }
        const int chainHead = head_[static_cast<std::size_t>(u)];
        const int left = pos_[static_cast<std::size_t>(chainHead)];
        const int right = pos_[static_cast<std::size_t>(u)];

        ChainSegment segment;
        segment.chainHead = chainHead;
        segment.topNode = chainHead;
        segment.deepNode = u;
        segment.leftPos = left;
        segment.rightPos = right;
        segment.sum = segmentTree_.query(left, right);
        segment.cover = segmentTree_.cover(left, right);
        total += segment.sum;
        segments.push_back(std::move(segment));

        u = parent_[static_cast<std::size_t>(chainHead)];
        if (u == 0) {
            break;
        }
    }

    if (validNode(u) && validNode(v) &&
        head_[static_cast<std::size_t>(u)] == head_[static_cast<std::size_t>(v)]) {
        if (depth_[static_cast<std::size_t>(u)] > depth_[static_cast<std::size_t>(v)]) {
            std::swap(u, v);
        }
        // u is now the shallower station. On one heavy chain, positions
        // increase as depth increases, so pos[u] <= pos[v].
        const int left = pos_[static_cast<std::size_t>(u)];
        const int right = pos_[static_cast<std::size_t>(v)];
        ChainSegment segment;
        segment.chainHead = head_[static_cast<std::size_t>(u)];
        segment.topNode = u;
        segment.deepNode = v;
        segment.leftPos = left;
        segment.rightPos = right;
        segment.sum = segmentTree_.query(left, right);
        segment.cover = segmentTree_.cover(left, right);
        total += segment.sum;
        segments.push_back(std::move(segment));
    }
    return total;
}

std::vector<int> HeavyLightDecomposition::getPathNodes(int u, int v) const {
    std::vector<int> fromU;
    std::vector<int> fromV;
    if (!validNode(u) || !validNode(v)) {
        return fromU;
    }
    int guard = n_ + 5;
    while (u != v && guard-- > 0) {
        if (!validNode(u) || !validNode(v)) {
            break;
        }
        if (depth_[static_cast<std::size_t>(u)] >= depth_[static_cast<std::size_t>(v)]) {
            fromU.push_back(u);
            u = parent_[static_cast<std::size_t>(u)];
        } else {
            fromV.push_back(v);
            v = parent_[static_cast<std::size_t>(v)];
        }
    }
    if (validNode(u)) {
        fromU.push_back(u);
    }
    for (auto it = fromV.rbegin(); it != fromV.rend(); ++it) {
        fromU.push_back(*it);
    }
    return fromU;
}

int HeavyLightDecomposition::getParent(int node) const {
    if (!validNode(node)) {
        return 0;
    }
    return parent_[static_cast<std::size_t>(node)];
}

int HeavyLightDecomposition::getDepth(int node) const {
    if (!validNode(node)) {
        return 0;
    }
    return depth_[static_cast<std::size_t>(node)];
}

int HeavyLightDecomposition::getSubtreeSize(int node) const {
    if (!validNode(node)) {
        return 0;
    }
    return subtreeSize_[static_cast<std::size_t>(node)];
}

int HeavyLightDecomposition::getHeavyChild(int node) const {
    if (!validNode(node)) {
        return 0;
    }
    return heavy_[static_cast<std::size_t>(node)];
}

int HeavyLightDecomposition::getChainHead(int node) const {
    if (!validNode(node)) {
        return 0;
    }
    return head_[static_cast<std::size_t>(node)];
}

int HeavyLightDecomposition::getPosition(int node) const {
    if (!validNode(node)) {
        return 0;
    }
    return pos_[static_cast<std::size_t>(node)];
}

long long HeavyLightDecomposition::getNodeLoad(int node) const {
    if (!validNode(node)) {
        return 0;
    }
    return nodeLoad_[static_cast<std::size_t>(node)];
}

int HeavyLightDecomposition::getNodeAtPosition(int position) const {
    if (position < 1 || position > n_) {
        return 0;
    }
    return nodeAtPos_[static_cast<std::size_t>(position)];
}

long long HeavyLightDecomposition::getBaseValue(int position) const {
    if (position < 1 || position > n_) {
        return 0;
    }
    return baseArray_[static_cast<std::size_t>(position)];
}

int HeavyLightDecomposition::heavyChainCount() const {
    int count = 0;
    for (int node = 1; node <= n_; ++node) {
        if (head_[static_cast<std::size_t>(node)] == node) {
            ++count;
        }
    }
    return count;
}

bool HeavyLightDecomposition::isHeavyEdge(int a, int b) const {
    if (!validNode(a) || !validNode(b)) {
        return false;
    }
    if (parent_[static_cast<std::size_t>(a)] == b) {
        return heavy_[static_cast<std::size_t>(b)] == a;
    }
    if (parent_[static_cast<std::size_t>(b)] == a) {
        return heavy_[static_cast<std::size_t>(a)] == b;
    }
    return false;
}

const std::vector<int>& HeavyLightDecomposition::childrenOf(int node) const {
    if (!validNode(node)) {
        return emptyChildren_;
    }
    return children_[static_cast<std::size_t>(node)];
}
