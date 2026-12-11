#pragma once

#include "PowerGrid.h"

#include <string>
#include <utility>
#include <vector>

struct GridOp {
    enum class Type { Query, Update };
    Type type = Type::Query;
    int a = 0;
    int b = 0;
    long long value = 0;
};

// A ready-to-run academic case. Query operations store the expected path sum
// in value. Update operations store the new load in value.
struct SampleCase {
    std::string id;
    std::string title;
    std::string description;
    int nodeCount = 0;
    std::vector<long long> loads;
    std::vector<std::pair<int, int>> edges;
    std::vector<GridOp> operations;
};

struct StepResult {
    bool isQuery = false;
    std::string description;
    long long actual = 0;
    long long expected = 0;
    bool passed = false;
    std::string error;
};

struct CaseResult {
    bool built = false;
    bool passed = false;
    std::string buildError;
    std::vector<StepResult> steps;
};

std::vector<SampleCase> builtInCases();

// Runs every operation on a fresh grid and compares query answers with the
// expected values. The answers come from Heavy-Light Decomposition.
CaseResult runSampleCase(const SampleCase& sample);
