# Power Grid Path Monitoring

A desktop case-study application that stores a power grid as a tree and answers two questions:

- What is the electrical load at a station after an update?
- What is the total load on the unique path between two stations?

The answers come from **Heavy-Light Decomposition** and a **hand-written segment tree**. The Qt dashboard and the terminal mode both call the same C++ classes.

## Features

- Tree validation before the algorithms run: positive station count, exactly N − 1 connections, no self-loops, no duplicate edges, no cycles, and one connected component.
- Iterative DFS and chain decomposition, so a long line of stations does not depend on the call stack.
- Point updates in O(log N). The decomposition is not rebuilt when a load changes.
- Path sums in O(log² N), computed only from heavy-chain ranges and the segment tree.
- A dark monitoring dashboard with the live tree, the HLD table, the segment tree, operation history, and three built-in test cases.
- Terminal mode that prints the sample format used in the case study.

Negative loads and queries from a station to itself are supported. Sums use `long long`.

## Technologies

| Piece | Choice |
| --- | --- |
| Language | C++17 |
| Dashboard | Qt 6 Widgets and the Graphics View framework |
| Algorithms | Hand-written Heavy-Light Decomposition and segment tree |
| Containers | `std::vector` adjacency lists and stacks |
| Build | CMake |
| Tests | Small C++ driver in `tests/test_main.cpp` |

The algorithm code does not include Qt. The dashboard is a separate layer that reads the arrays and the query trace.

## Folder structure

```
include/     SegmentTree, HeavyLightDecomposition, PowerGrid, TreeValidator
src/         implementations, console mode, and main
gui/         Qt pages: dashboard, grid, HLD, segment tree, operations, tests, notes
tests/       correctness tests, including random trees checked against a separate walk
samples/     terminal input files
assets/icons SVG icons
```

## How Heavy-Light Decomposition works

The grid is rooted at station 1.

1. A depth-first walk records `parent`, `depth`, and `subtreeSize`.
2. The **heavy child** is the child with the largest subtree. Ties keep the child that appears first in the connection list.
3. The edge to the heavy child is a **heavy edge**. Every other edge is a **light edge**. A light child starts a new chain.
4. Each station receives a chain `head` and a flattened `position`. A heavy chain occupies a contiguous block of positions.
5. Station loads are copied into `baseArray` in that order. The segment tree is built on `baseArray`.

On any path there are only O(log N) chains. While the two endpoints sit on different chains, the algorithm sums the deeper chain from its head down to the current station, then jumps to the parent of that head. One last range sum finishes the path once both stations share a chain.

The sample network is:

```
        1
       / \
      2   3
     / \ / \
    4  5 6  7
```

Loads `1 2 3 4 5 6 7` and the connections in the order above produce this decomposition. You should see the same table in the HLD page.

| Node | Parent | Depth | Subtree Size | Heavy Child | Chain Head | Position |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | — | 0 | 7 | 2 | 1 | 1 |
| 2 | 1 | 1 | 3 | 4 | 1 | 2 |
| 3 | 1 | 1 | 3 | 6 | 3 | 5 |
| 4 | 2 | 2 | 1 | — | 1 | 3 |
| 5 | 2 | 2 | 1 | — | 5 | 4 |
| 6 | 3 | 2 | 1 | — | 3 | 6 |
| 7 | 3 | 2 | 1 | — | 7 | 7 |

Flattened node order: `[1, 2, 4, 5, 3, 6, 7]`

Flattened loads: `[1, 2, 4, 5, 3, 6, 7]`

Heavy edges are 1–2, 2–4, and 3–6. The other three edges are light. Changing the connection order can change which tied child is heavy, but the path sums stay the same.

## How the segment tree works

`SegmentTree` is an explicit binary tree over the flattened loads. Each node stores the sum of a contiguous index range. Leaves store one load.

- `build` fills the tree in O(N).
- `update` writes one leaf and recomputes only its ancestors, in O(log N).
- `query` / `rangeSum` add the canonical nodes that cover an inclusive range, in O(log N).

A path query asks for a few of those ranges. The dashboard draws the ranges in red and an update’s leaf-to-root walk in yellow. Those highlights are the nodes the real tree touched.

## Build

The commands below work on macOS, Linux, and Windows. Run them from the project folder.

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

CMake looks for Qt 6 automatically. On a Mac with Homebrew it also checks `/opt/homebrew/opt/qtbase`. If Qt is installed somewhere else, pass the kit path:

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="/path/to/Qt/6.x/gcc_64"
```

If Qt 6 is missing, CMake still builds `powergrid` as a console program and prints a warning. It does not replace the dashboard with a different interface. Install Qt, reconfigure, and build again. The page classes are already in `gui/`.

### macOS

```bash
brew install cmake qtbase
cmake -S . -B build
cmake --build build
```

This project was built with Apple Clang 17 and Qt 6.12.1.

### Linux

Debian or Ubuntu:

```bash
sudo apt update
sudo apt install build-essential cmake qt6-base-dev
cmake -S . -B build
cmake --build build
```

Fedora:

```bash
sudo dnf install gcc-c++ cmake qt6-qtbase-devel
```

### Windows

1. Install Visual Studio 2022 with the **Desktop development with C++** workload.
2. Install Qt 6 with the Qt Online Installer. Select the MSVC kit that matches your Visual Studio version, and include **Qt Widgets**.
3. Open **x64 Native Tools Command Prompt for VS 2022**.
4. Configure with the kit path from the Qt installer, then build:

```bat
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:\Qt\6.8.0\msvc2022_64"
cmake --build build --config Release
```

Change `6.8.0` and `msvc2022_64` to the version you installed. The executables are `build\Release\powergrid.exe` and `build\Release\powergrid_tests.exe`.

If CMake cannot find Qt, the prefix path is wrong or the Widgets component was not installed.

## Run the dashboard

```bash
./build/powergrid
```

On Windows:

```bat
build\Release\powergrid.exe
```

The window opens on the sample 7-station network.

- **Dashboard** shows station, connection, chain, and operation counts. Load Sample, Create New Network, and Reset all change the live grid.
- **Power Grid** draws stations, loads, heavy edges, light edges, and the queried path.
- **HLD Visualization** shows the arrays and the flattened loads.
- **Segment Tree** draws every stored sum and highlights the latest update or query.
- **Operations** updates a load or calculates a path. The sentence `Total load from Station u to Station v = ...` is the value returned by `queryPath`.
- **Test Cases** runs the three cases below and can load each one into the views.
- **Algorithm Information** explains the steps and the complexity table.

Scroll the graphics views and use the mouse wheel to zoom. Click a station to read its HLD fields.

## Run terminal mode

The dashboard build reads standard input only when you ask for the console:

```bash
./build/powergrid --console < samples/sample.in
```

A build made without Qt reads the console from standard input directly:

```bash
./build/powergrid < samples/sample.in
```

Input format:

```
n
load[1] load[2] ... load[n]
n-1 edges
q
operations
```

`Q u v` prints a path sum. `U node value` sets a station load.

### Sample input and output

Input (`samples/sample.in`):

```
7
1 2 3 4 5 6 7
1 2
1 3
2 4
2 5
3 6
3 7
4
Q 4 7
U 3 10
Q 4 7
Q 5 6
```

Output:

```
Power Grid Path Monitoring
--------------------------
Path load total (4 to 7) = 17
Updated station 3 load to 10
Path load total (4 to 7) = 24
Path load total (5 to 6) = 24
```

Linear grid (`samples/linear.in`): path 1 to 5 is 150, then station 3 becomes 5, then path 2 to 5 is 115.

Single station (`samples/single.in`): query 1 to 1 is 100, then 250 after the update.

## Tests

`powergrid_tests` checks the segment tree, the validator, the sample decomposition, the three case-study networks, negative loads, rejected input, random trees against an independent parent walk, a chain of 10,000 stations, and the exact console text.

When Qt is available, `powergrid_gui_smoke` opens the dashboard off-screen and checks the live widgets: the sample counts, the HLD table, a path query, a load update, the redrawn flattened array, rejection of a bad station id, seven drawn stations, and the three test-case buttons.

```bash
./build/powergrid_tests
./build/powergrid_gui_smoke
ctest --test-dir build --output-on-failure
```

## Design notes

- Station IDs are 1-based, matching the case-study input.
- `PowerGrid` validates the tree, then asks `HeavyLightDecomposition` to build. `HeavyLightDecomposition` owns the segment tree because every path range is an index into the flattened array.
- `getPathNodes` exists only so the view can paint the route. The displayed total is `queryPath`, which adds segment-tree range sums.
- The heavy-child tie rule is documented because the sample’s flattened order depends on it. Path sums do not.
