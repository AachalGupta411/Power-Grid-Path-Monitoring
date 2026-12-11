#include "SampleCases.h"

#include <sstream>

std::vector<SampleCase> builtInCases() {
    SampleCase branching;
    branching.id = "case1";
    branching.title = "Test Case 1: Sample branching tree";
    branching.description =
        "Seven stations. Station 1 is the root, with two branches under stations 2 and 3. "
        "The first query walks 4 - 2 - 1 - 3 - 7. Updating station 3 changes later answers "
        "without rebuilding the decomposition.";
    branching.nodeCount = 7;
    branching.loads = {0, 1, 2, 3, 4, 5, 6, 7};
    branching.edges = {{1, 2}, {1, 3}, {2, 4}, {2, 5}, {3, 6}, {3, 7}};
    branching.operations = {
        {GridOp::Type::Query, 4, 7, 17},
        {GridOp::Type::Update, 3, 0, 10},
        {GridOp::Type::Query, 4, 7, 24},
        {GridOp::Type::Query, 5, 6, 24},
    };

    SampleCase line;
    line.id = "case2";
    line.title = "Test Case 2: Linear tree";
    line.description =
        "Five stations in one path. Every edge is heavy, so the whole grid is a single chain "
        "and each path is one segment-tree range.";
    line.nodeCount = 5;
    line.loads = {0, 10, 20, 30, 40, 50};
    line.edges = {{1, 2}, {2, 3}, {3, 4}, {4, 5}};
    line.operations = {
        {GridOp::Type::Query, 1, 5, 150},
        {GridOp::Type::Update, 3, 0, 5},
        {GridOp::Type::Query, 2, 5, 115},
    };

    SampleCase single;
    single.id = "case3";
    single.title = "Test Case 3: Single node";
    single.description =
        "One station and no connections. A query from a station to itself is just that station's load. "
        "The update rewrites the only segment-tree leaf.";
    single.nodeCount = 1;
    single.loads = {0, 100};
    single.edges = {};
    single.operations = {
        {GridOp::Type::Query, 1, 1, 100},
        {GridOp::Type::Update, 1, 0, 250},
        {GridOp::Type::Query, 1, 1, 250},
    };

    return {branching, line, single};
}

CaseResult runSampleCase(const SampleCase& sample) {
    CaseResult result;
    PowerGrid grid;
    std::string error;
    if (!grid.loadNetwork(sample.nodeCount, sample.loads, sample.edges, error)) {
        result.built = false;
        result.passed = false;
        result.buildError = error;
        return result;
    }
    result.built = true;
    result.passed = true;

    for (const GridOp& op : sample.operations) {
        StepResult step;
        step.isQuery = op.type == GridOp::Type::Query;
        if (op.type == GridOp::Type::Query) {
            long long total = 0;
            const bool ok = grid.queryPath(op.a, op.b, total, error);
            std::ostringstream description;
            description << "Q " << op.a << " " << op.b;
            step.description = description.str();
            step.actual = total;
            step.expected = op.value;
            step.passed = ok && total == op.value;
            if (!ok) {
                step.error = error;
            }
        } else {
            const bool ok = grid.updateLoad(op.a, op.value, error);
            std::ostringstream description;
            description << "U " << op.a << " " << op.value;
            step.description = description.str();
            step.actual = op.value;
            step.expected = op.value;
            step.passed = ok && grid.loadOf(op.a) == op.value;
            if (!ok) {
                step.error = error;
            }
        }
        if (!step.passed) {
            result.passed = false;
        }
        result.steps.push_back(std::move(step));
    }
    return result;
}
