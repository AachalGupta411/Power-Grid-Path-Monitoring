#include "ConsoleApp.h"
#include "HeavyLightDecomposition.h"
#include "PowerGrid.h"
#include "SampleCases.h"
#include "SegmentTree.h"
#include "TreeValidator.h"

#include <cstdlib>
#include <iostream>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

int g_failed = 0;
int g_passed = 0;

void expect(bool condition, const char* expression, const char* file, int line) {
    if (condition) {
        ++g_passed;
        return;
    }
    std::cerr << "FAIL " << file << ":" << line << "  " << expression << "\n";
    ++g_failed;
}

template <typename A, typename B>
void expectEq(const A& actual, const B& expected, const char* actualText, const char* expectedText,
              const char* file, int line) {
    if (actual == expected) {
        ++g_passed;
        return;
    }
    std::cerr << "FAIL " << file << ":" << line << "  " << actualText << " == " << expectedText
              << "  (" << actual << " vs " << expected << ")\n";
    ++g_failed;
}

#define EXPECT(cond) expect((cond), #cond, __FILE__, __LINE__)
#define EXPECT_EQ(actual, expected) expectEq((actual), (expected), #actual, #expected, __FILE__, __LINE__)

long long brutePath(const std::vector<std::vector<int>>& adj, const std::vector<long long>& loads, int u, int v) {
    const int n = static_cast<int>(adj.size()) - 1;
    std::vector<int> parent(static_cast<std::size_t>(n + 1), 0);
    std::vector<int> depth(static_cast<std::size_t>(n + 1), 0);
    std::vector<char> seen(static_cast<std::size_t>(n + 1), 0);
    std::queue<int> order;
    order.push(1);
    seen[1] = 1;
    while (!order.empty()) {
        const int node = order.front();
        order.pop();
        for (int next : adj[static_cast<std::size_t>(node)]) {
            if (seen[static_cast<std::size_t>(next)]) {
                continue;
            }
            seen[static_cast<std::size_t>(next)] = 1;
            parent[static_cast<std::size_t>(next)] = node;
            depth[static_cast<std::size_t>(next)] = depth[static_cast<std::size_t>(node)] + 1;
            order.push(next);
        }
    }
    std::vector<char> onU(static_cast<std::size_t>(n + 1), 0);
    int cursor = u;
    while (cursor != 0) {
        onU[static_cast<std::size_t>(cursor)] = 1;
        cursor = parent[static_cast<std::size_t>(cursor)];
    }
    int lca = v;
    while (lca != 0 && !onU[static_cast<std::size_t>(lca)]) {
        lca = parent[static_cast<std::size_t>(lca)];
    }
    long long sum = 0;
    cursor = u;
    while (cursor != lca) {
        sum += loads[static_cast<std::size_t>(cursor)];
        cursor = parent[static_cast<std::size_t>(cursor)];
    }
    sum += loads[static_cast<std::size_t>(lca)];
    cursor = v;
    while (cursor != lca) {
        sum += loads[static_cast<std::size_t>(cursor)];
        cursor = parent[static_cast<std::size_t>(cursor)];
    }
    return sum;
}

void testSegmentTree() {
    SegmentTree tree;
    tree.build({0, 5, -2, 8, 1});
    EXPECT_EQ(tree.size(), 4);
    EXPECT_EQ(tree.query(1, 4), 12);
    EXPECT_EQ(tree.rangeSum(2, 3), 6);
    EXPECT_EQ(tree.query(2, 2), -2LL);
    EXPECT_EQ(tree.query(4, 1), 0);
    tree.update(2, 10);
    EXPECT_EQ(tree.query(1, 4), 24);
    EXPECT_EQ(tree.rangeSum(2, 2), 10);
    EXPECT_EQ(tree.leafValue(2), 10);
    EXPECT_EQ(tree.query(1, 1), 5);

    const auto touched = tree.rootToLeaf(2);
    EXPECT(!touched.empty());
    EXPECT_EQ(touched.front(), 1);
    const auto nodes = tree.snapshot();
    EXPECT(!nodes.empty());
    EXPECT_EQ(nodes.front().sum, tree.query(1, 4));

    for (int left = 1; left <= 4; ++left) {
        for (int right = left; right <= 4; ++right) {
            const auto cover = tree.cover(left, right);
            long long coverSum = 0;
            std::vector<char> seen(5, 0);
            for (const auto& piece : cover) {
                EXPECT(piece.rangeL >= left && piece.rangeR <= right);
                for (int index = piece.rangeL; index <= piece.rangeR; ++index) {
                    EXPECT(!seen[static_cast<std::size_t>(index)]);
                    seen[static_cast<std::size_t>(index)] = 1;
                }
                coverSum += piece.sum;
            }
            for (int index = left; index <= right; ++index) {
                EXPECT(seen[static_cast<std::size_t>(index)]);
            }
            EXPECT_EQ(coverSum, tree.query(left, right));
        }
    }

    SegmentTree single;
    single.build({0, -25});
    EXPECT_EQ(single.query(1, 1), -25);
    single.update(1, 40);
    EXPECT_EQ(single.rangeSum(1, 1), 40);
}

void testValidator() {
    EXPECT(TreeValidator::validate(0, {}).find("positive") != std::string::npos);
    EXPECT(TreeValidator::validate(2, {{1, 1}}).find("Self-loop") != std::string::npos);
    EXPECT(TreeValidator::validate(3, {{1, 2}, {2, 1}}).find("Duplicate") != std::string::npos);
    EXPECT(TreeValidator::validate(3, {{1, 2}}).find("exactly") != std::string::npos);
    EXPECT(TreeValidator::validate(3, {{1, 2}, {2, 3}, {3, 1}}).find("exactly") != std::string::npos);
    EXPECT(TreeValidator::validate(3, {{1, 4}, {4, 2}}).find("invalid") != std::string::npos);
    EXPECT(TreeValidator::validate(1, {}).empty());
    EXPECT(TreeValidator::validate(3, {{1, 2}, {2, 3}}).empty());
    EXPECT(TreeValidator::validate(4, {{1, 2}, {3, 4}}).find("Cycle") == std::string::npos);
    // Two components and one extra edge inside a component is rejected as a cycle
    // only after the edge count matches. With 3 edges on 4 nodes the count fails first.
    EXPECT(TreeValidator::validate(4, {{1, 2}, {3, 4}}).find("exactly") != std::string::npos);
}

void testSampleDecomposition() {
    PowerGrid grid;
    std::string error;
    const bool loaded = grid.loadNetwork(7, {0, 1, 2, 3, 4, 5, 6, 7},
                                         {{1, 2}, {1, 3}, {2, 4}, {2, 5}, {3, 6}, {3, 7}}, error);
    EXPECT(loaded);
    EXPECT(error.empty());
    const auto& hld = grid.decomposition();
    EXPECT_EQ(hld.nodeCount(), 7);
    EXPECT_EQ(hld.heavyChainCount(), 4);

    EXPECT_EQ(hld.getParent(1), 0);
    EXPECT_EQ(hld.getParent(2), 1);
    EXPECT_EQ(hld.getParent(3), 1);
    EXPECT_EQ(hld.getParent(4), 2);
    EXPECT_EQ(hld.getParent(5), 2);
    EXPECT_EQ(hld.getParent(6), 3);
    EXPECT_EQ(hld.getParent(7), 3);

    EXPECT_EQ(hld.getDepth(1), 0);
    EXPECT_EQ(hld.getDepth(4), 2);
    EXPECT_EQ(hld.getSubtreeSize(1), 7);
    EXPECT_EQ(hld.getSubtreeSize(2), 3);
    EXPECT_EQ(hld.getSubtreeSize(3), 3);
    EXPECT_EQ(hld.getSubtreeSize(4), 1);

    EXPECT_EQ(hld.getHeavyChild(1), 2);
    EXPECT_EQ(hld.getHeavyChild(2), 4);
    EXPECT_EQ(hld.getHeavyChild(3), 6);
    EXPECT_EQ(hld.getHeavyChild(4), 0);

    EXPECT_EQ(hld.getChainHead(1), 1);
    EXPECT_EQ(hld.getChainHead(2), 1);
    EXPECT_EQ(hld.getChainHead(4), 1);
    EXPECT_EQ(hld.getChainHead(5), 5);
    EXPECT_EQ(hld.getChainHead(3), 3);
    EXPECT_EQ(hld.getChainHead(6), 3);
    EXPECT_EQ(hld.getChainHead(7), 7);

    EXPECT_EQ(hld.getPosition(1), 1);
    EXPECT_EQ(hld.getPosition(2), 2);
    EXPECT_EQ(hld.getPosition(4), 3);
    EXPECT_EQ(hld.getPosition(5), 4);
    EXPECT_EQ(hld.getPosition(3), 5);
    EXPECT_EQ(hld.getPosition(6), 6);
    EXPECT_EQ(hld.getPosition(7), 7);

    const std::vector<int> order = {0, 1, 2, 4, 5, 3, 6, 7};
    const std::vector<long long> flat = {0, 1, 2, 4, 5, 3, 6, 7};
    for (int position = 1; position <= 7; ++position) {
        EXPECT_EQ(hld.getNodeAtPosition(position), order[static_cast<std::size_t>(position)]);
        EXPECT_EQ(hld.getBaseValue(position), flat[static_cast<std::size_t>(position)]);
    }

    EXPECT(hld.isHeavyEdge(1, 2));
    EXPECT(hld.isHeavyEdge(2, 4));
    EXPECT(hld.isHeavyEdge(3, 6));
    EXPECT(!hld.isHeavyEdge(1, 3));
    EXPECT(!hld.isHeavyEdge(2, 5));
    EXPECT(!hld.isHeavyEdge(3, 7));

    const auto path = hld.getPathNodes(4, 7);
    const std::vector<int> expectedPath = {4, 2, 1, 3, 7};
    EXPECT_EQ(path.size(), expectedPath.size());
    for (std::size_t i = 0; i < expectedPath.size() && i < path.size(); ++i) {
        EXPECT_EQ(path[i], expectedPath[i]);
    }

    long long total = 0;
    EXPECT(grid.queryPath(4, 7, total, error));
    EXPECT_EQ(total, 17);
    EXPECT_EQ(grid.lastQuery().total, 17);
    long long segmentTotal = 0;
    for (const auto& segment : grid.lastQuery().segments) {
        long long manual = 0;
        for (int position = segment.leftPos; position <= segment.rightPos; ++position) {
            manual += hld.getBaseValue(position);
        }
        EXPECT_EQ(segment.sum, manual);
        long long coverSum = 0;
        for (const auto& piece : segment.cover) {
            coverSum += piece.sum;
        }
        EXPECT_EQ(coverSum, segment.sum);
        segmentTotal += segment.sum;
    }
    EXPECT_EQ(segmentTotal, total);

    const int headBefore = hld.getChainHead(3);
    const int posBefore = hld.getPosition(3);
    EXPECT(grid.updateLoad(3, 10, error));
    EXPECT_EQ(grid.loadOf(3), 10);
    EXPECT_EQ(grid.decomposition().getChainHead(3), headBefore);
    EXPECT_EQ(grid.decomposition().getPosition(3), posBefore);
    EXPECT_EQ(grid.decomposition().getBaseValue(posBefore), 10);
    EXPECT(!grid.lastUpdate().affectedTreeNodes.empty());
    EXPECT_EQ(grid.lastUpdate().affectedTreeNodes.back(), grid.decomposition().segmentTree().rootToLeaf(posBefore).back());

    EXPECT(grid.queryPath(4, 7, total, error));
    EXPECT_EQ(total, 24);
    EXPECT(grid.queryPath(5, 6, total, error));
    EXPECT_EQ(total, 24);
    EXPECT(grid.queryPath(4, 4, total, error));
    EXPECT_EQ(total, 4);
}

void testBuiltInCases() {
    for (const SampleCase& sample : builtInCases()) {
        const CaseResult result = runSampleCase(sample);
        EXPECT(result.built);
        EXPECT(result.passed);
        if (!result.passed) {
            std::cerr << sample.title << " failed\n";
            if (!result.buildError.empty()) {
                std::cerr << "  " << result.buildError << "\n";
            }
            for (const StepResult& step : result.steps) {
                if (!step.passed) {
                    std::cerr << "  " << step.description << " actual " << step.actual << " expected "
                              << step.expected << " " << step.error << "\n";
                }
            }
        }
    }
}

void testLinearAndNegative() {
    PowerGrid grid;
    std::string error;
    EXPECT(grid.loadNetwork(5, std::vector<long long>{10, 20, 30, 40, 50}, {{1, 2}, {2, 3}, {3, 4}, {4, 5}}, error));
    long long total = 0;
    EXPECT(grid.queryPath(1, 5, total, error));
    EXPECT_EQ(total, 150);
    EXPECT(grid.updateLoad(3, 5, error));
    EXPECT(grid.queryPath(2, 5, total, error));
    EXPECT_EQ(total, 115);

    EXPECT(grid.loadNetwork(4, std::vector<long long>{-5, 0, 8, -3}, {{1, 2}, {1, 3}, {3, 4}}, error));
    // 0-indexed loads: station1=-5, station2=0, station3=8, station4=-3.
    // Path 2-1-3-4 = 0 + -5 + 8 + -3 = 0.
    EXPECT(grid.queryPath(2, 4, total, error));
    EXPECT_EQ(total, 0);
    EXPECT(grid.updateLoad(1, -10, error));
    // Path 2-1-3-4 = 0 + -10 + 8 + -3 = -5.
    EXPECT(grid.queryPath(2, 4, total, error));
    EXPECT_EQ(total, -5);
}

void testNegativeFix() {
    PowerGrid grid;
    std::string error;
    EXPECT(grid.loadNetwork(4, std::vector<long long>{-5, 0, 8, -3}, {{1, 2}, {1, 3}, {3, 4}}, error));
    long long total = 0;
    EXPECT(grid.queryPath(2, 4, total, error));
    EXPECT_EQ(total, 0);
    EXPECT(grid.updateLoad(1, -10, error));
    EXPECT(grid.queryPath(2, 4, total, error));
    EXPECT_EQ(total, -5);
    EXPECT(grid.queryPath(3, 3, total, error));
    EXPECT_EQ(total, 8);
}

void testInvalidOperations() {
    PowerGrid grid;
    std::string error;
    long long total = 0;
    EXPECT(!grid.queryPath(1, 1, total, error));
    EXPECT(error.find("Load a network") != std::string::npos);
    EXPECT(grid.loadNetwork(2, {0, 4, 6}, {{1, 2}}, error));
    EXPECT(!grid.updateLoad(3, 1, error));
    EXPECT(error.find("invalid") != std::string::npos);
    EXPECT(!grid.queryPath(1, 9, total, error));
    EXPECT(!grid.loadNetwork(2, {4, 6}, {{1, 2}, {2, 1}}, error));
    EXPECT_EQ(grid.nodeCount(), 2);  // failed load keeps the previous network
    EXPECT_EQ(grid.loadOf(1), 4);
}

void testRandomAgainstBrute() {
    std::mt19937 rng(20261208);
    std::uniform_int_distribution<long long> loadDist(-30, 30);
    for (int n : {1, 2, 5, 8, 15, 40}) {
        for (int trial = 0; trial < 25; ++trial) {
            std::vector<std::pair<int, int>> edges;
            std::vector<std::vector<int>> adj(static_cast<std::size_t>(n + 1));
            for (int node = 2; node <= n; ++node) {
                std::uniform_int_distribution<int> parentDist(1, node - 1);
                const int parent = parentDist(rng);
                edges.push_back({parent, node});
                adj[static_cast<std::size_t>(parent)].push_back(node);
                adj[static_cast<std::size_t>(node)].push_back(parent);
            }
            std::vector<long long> loads(static_cast<std::size_t>(n + 1), 0);
            for (int node = 1; node <= n; ++node) {
                loads[static_cast<std::size_t>(node)] = loadDist(rng);
            }
            PowerGrid grid;
            std::string error;
            EXPECT(grid.loadNetwork(n, loads, edges, error));
            const auto& hld = grid.decomposition();

            std::vector<char> seenPos(static_cast<std::size_t>(n + 1), 0);
            long long loadSum = 0;
            for (int node = 1; node <= n; ++node) {
                const int position = hld.getPosition(node);
                EXPECT(position >= 1 && position <= n);
                EXPECT(!seenPos[static_cast<std::size_t>(position)]);
                seenPos[static_cast<std::size_t>(position)] = 1;
                EXPECT_EQ(hld.getNodeAtPosition(position), node);
                loadSum += loads[static_cast<std::size_t>(node)];
                if (node != 1) {
                    EXPECT_EQ(hld.getDepth(node), hld.getDepth(hld.getParent(node)) + 1);
                }
                const int heavy = hld.getHeavyChild(node);
                if (heavy != 0) {
                    EXPECT_EQ(hld.getPosition(heavy), position + 1);
                    EXPECT_EQ(hld.getChainHead(heavy), hld.getChainHead(node));
                    EXPECT(hld.isHeavyEdge(node, heavy));
                }
            }
            EXPECT_EQ(hld.segmentTree().query(1, n), loadSum);
            EXPECT_EQ(hld.getSubtreeSize(1), n);

            std::uniform_int_distribution<int> nodeDist(1, n);
            for (int step = 0; step < 30; ++step) {
                const int u = nodeDist(rng);
                const int v = nodeDist(rng);
                long long total = 0;
                EXPECT(grid.queryPath(u, v, total, error));
                EXPECT_EQ(total, brutePath(adj, loads, u, v));
                const auto drawn = hld.getPathNodes(u, v);
                long long drawnSum = 0;
                for (int node : drawn) {
                    drawnSum += loads[static_cast<std::size_t>(node)];
                }
                EXPECT_EQ(drawnSum, total);
                if (step % 4 == 0) {
                    const long long updated = loadDist(rng);
                    EXPECT(grid.updateLoad(u, updated, error));
                    loads[static_cast<std::size_t>(u)] = updated;
                    EXPECT_EQ(grid.loadOf(u), updated);
                }
            }
        }
    }
}

void testDeepChain() {
    const int n = 10000;
    std::vector<long long> loads(static_cast<std::size_t>(n + 1), 1);
    std::vector<std::pair<int, int>> edges;
    edges.reserve(static_cast<std::size_t>(n - 1));
    for (int node = 1; node < n; ++node) {
        edges.push_back({node, node + 1});
    }
    PowerGrid grid;
    std::string error;
    EXPECT(grid.loadNetwork(n, loads, edges, error));
    EXPECT_EQ(grid.heavyChainCount(), 1);
    long long total = 0;
    EXPECT(grid.queryPath(1, n, total, error));
    EXPECT_EQ(total, static_cast<long long>(n));
    EXPECT(grid.updateLoad(n / 2, 5, error));
    EXPECT(grid.queryPath(1, n, total, error));
    EXPECT_EQ(total, static_cast<long long>(n - 1 + 5));
    EXPECT(grid.queryPath(n, n, total, error));
    EXPECT_EQ(total, 1);
}

void testConsoleSample() {
    const std::string input =
        "7\n"
        "1 2 3 4 5 6 7\n"
        "1 2\n"
        "1 3\n"
        "2 4\n"
        "2 5\n"
        "3 6\n"
        "3 7\n"
        "4\n"
        "Q 4 7\n"
        "U 3 10\n"
        "Q 4 7\n"
        "Q 5 6\n";
    std::istringstream in(input);
    std::ostringstream out;
    std::ostringstream err;
    EXPECT_EQ(runConsole(in, out, err), 0);
    EXPECT(err.str().empty());
    const std::string expected =
        "Power Grid Path Monitoring\n"
        "--------------------------\n"
        "Path load total (4 to 7) = 17\n"
        "Updated station 3 load to 10\n"
        "Path load total (4 to 7) = 24\n"
        "Path load total (5 to 6) = 24\n";
    EXPECT(out.str() == expected);
    if (out.str() != expected) {
        std::cerr << "Console output:\n" << out.str() << "\n";
    }

    // Four stations, three edges, and a cycle that leaves station 4 disconnected.
    // The console reads exactly n-1 edges, so this is the shape it can reject.
    std::istringstream bad("4\n1 2 3 4\n1 2\n2 3\n3 1\n0\n");
    std::ostringstream badOut;
    std::ostringstream badErr;
    EXPECT(runConsole(bad, badOut, badErr) != 0);
    EXPECT(badErr.str().find("Cycle") != std::string::npos);
}

}  // namespace

int main() {
    testSegmentTree();
    testValidator();
    testSampleDecomposition();
    testBuiltInCases();
    testLinearAndNegative();
    testNegativeFix();
    testInvalidOperations();
    testRandomAgainstBrute();
    testDeepChain();
    testConsoleSample();

    std::cout << "Passed: " << g_passed << "\n";
    std::cout << "Failed: " << g_failed << "\n";
    return g_failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
