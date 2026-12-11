#include "ConsoleApp.h"

#include "PowerGrid.h"

#include <iostream>
#include <sstream>
#include <string>

void printUsage(std::ostream& out, bool guiAvailable) {
    out << "Power Grid Path Monitoring\n";
    out << "Heavy-Light Decomposition + Segment Tree\n\n";
    if (guiAvailable) {
        out << "Usage:\n";
        out << "  powergrid                 Launch the graphical dashboard\n";
        out << "  powergrid --console       Read a network from standard input\n";
        out << "  powergrid --help          Show this help\n";
    } else {
        out << "This build does not include the Qt dashboard.\n";
        out << "Install Qt 6 and reconfigure CMake to enable the GUI.\n\n";
        out << "Usage:\n";
        out << "  powergrid < input.txt     Run terminal mode\n";
        out << "  powergrid --help          Show this help\n";
    }
    out << "\nTerminal input format:\n";
    out << "  n\n";
    out << "  load[1] load[2] ... load[n]\n";
    out << "  n-1 edges (u v)\n";
    out << "  q\n";
    out << "  q operations:  Q u v    or    U node newLoad\n";
}

int runConsole(std::istream& in, std::ostream& out, std::ostream& err) {
    int nodeCount = 0;
    if (!(in >> nodeCount)) {
        err << "Could not read the number of stations.\n";
        return 1;
    }

    std::vector<long long> loads(static_cast<std::size_t>(nodeCount + 1), 0);
    for (int i = 1; i <= nodeCount; ++i) {
        if (!(in >> loads[static_cast<std::size_t>(i)])) {
            err << "Could not read load for station " << i << ".\n";
            return 1;
        }
    }

    std::vector<std::pair<int, int>> edges;
    if (nodeCount > 1) {
        edges.reserve(static_cast<std::size_t>(nodeCount - 1));
    }
    for (int i = 0; i < nodeCount - 1; ++i) {
        int u = 0;
        int v = 0;
        if (!(in >> u >> v)) {
            err << "Could not read connection " << (i + 1) << ".\n";
            return 1;
        }
        edges.push_back({u, v});
    }

    PowerGrid grid;
    std::string error;
    if (!grid.loadNetwork(nodeCount, loads, edges, error)) {
        err << error << "\n";
        return 1;
    }

    int queryCount = 0;
    if (!(in >> queryCount) || queryCount < 0) {
        err << "Could not read the number of operations.\n";
        return 1;
    }

    out << "Power Grid Path Monitoring\n";
    out << "--------------------------\n";

    for (int i = 0; i < queryCount; ++i) {
        std::string token;
        if (!(in >> token)) {
            err << "Expected " << queryCount << " operations, but input ended early.\n";
            return 1;
        }
        if (token == "Q" || token == "q") {
            int u = 0;
            int v = 0;
            if (!(in >> u >> v)) {
                err << "Query " << (i + 1) << " is missing its two station IDs.\n";
                return 1;
            }
            long long total = 0;
            if (!grid.queryPath(u, v, total, error)) {
                err << error << "\n";
                return 1;
            }
            out << "Path load total (" << u << " to " << v << ") = " << total << "\n";
        } else if (token == "U" || token == "u") {
            int node = 0;
            long long value = 0;
            if (!(in >> node >> value)) {
                err << "Update " << (i + 1) << " is missing a station ID or a load.\n";
                return 1;
            }
            if (!grid.updateLoad(node, value, error)) {
                err << error << "\n";
                return 1;
            }
            out << "Updated station " << node << " load to " << value << "\n";
        } else {
            err << "Unknown operation '" << token << "'. Use Q or U.\n";
            return 1;
        }
    }
    return 0;
}
