#include "AlgorithmPage.h"

#include <QTextBrowser>
#include <QVBoxLayout>
#include <QLabel>

AlgorithmPage::AlgorithmPage(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("page"));
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(12);
    auto* title = new QLabel(QStringLiteral("Algorithm Information"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    auto* subtitle = new QLabel(QStringLiteral("A short briefing for the case study. The same ideas are implemented in the C++ backend."), this);
    subtitle->setObjectName(QStringLiteral("pageSubtitle"));
    subtitle->setWordWrap(true);
    layout->addWidget(title);
    layout->addWidget(subtitle);

    auto* browser = new QTextBrowser(this);
    browser->setOpenExternalLinks(false);
    browser->setHtml(QStringLiteral(R"html(
<h2>What is a tree?</h2>
<p>A tree is a connected graph with no cycles. If there are N stations, a tree has exactly N − 1 connections.
There is one unique path between any pair of stations. That is why a path-load query has a single answer.
This project roots the tree at station 1 so every other station has one parent.</p>

<h2>What is DFS?</h2>
<p>Depth-first search walks from the root, visits a child, and finishes that whole branch before starting the next one.
The backend uses an explicit stack instead of recursive calls, so a long line of stations cannot overflow the call stack.
The first walk records three facts for every station: its parent, its depth, and, once its children are finished, its subtree size.</p>

<h2>What is a subtree?</h2>
<p>The subtree of a station is that station plus every station below it. A leaf has subtree size 1.
A parent's subtree size is 1 plus the subtree sizes of its children. The root's subtree size is N, because the whole grid hangs from station 1.</p>

<h2>What is a heavy child?</h2>
<p>The heavy child is the child with the largest subtree. Every other child is a light child.
If two children tie, this program keeps the one that appears first in the connection list.
On the sample network that rule selects station 2 under station 1, station 4 under station 2, and station 6 under station 3.</p>

<h2>What is a light edge?</h2>
<p>The edge from a station to its heavy child is a heavy edge, drawn in green. Every remaining edge is a light edge, drawn in orange.
A light edge is the start of a new chain. An important fact used by the algorithm is that any path from the root down to a station
crosses only O(log N) light edges. Subtree size at least halves each time a light edge is crossed, so there cannot be many of them.</p>

<h2>What is Heavy-Light Decomposition?</h2>
<p>Heavy-Light Decomposition groups the heavy edges into chains. A chain is a path of stations that all share the same chain head.
The algorithm then gives every station a position in one flat array, and it gives a whole chain a contiguous block of positions.
The sample network flattens to the node order [1, 2, 4, 5, 3, 6, 7]. Those positions are what the segment tree indexes.</p>
<p>Because loads do not change the shape of the tree, an update does not rebuild the decomposition. It only writes a new value at that station's position.</p>

<h2>What is a segment tree?</h2>
<p>A segment tree stores range sums of the flattened array. The root stores the sum of every load. Each internal node stores the sum of a half.
The leaves store one load each. It is built once in O(N). The implementation in SegmentTree.cpp is written by hand: there is no library tree.</p>

<h2>How does a path query work?</h2>
<p>To add the loads from station u to station v, the algorithm climbs chains. While u and v are on different chains, it takes the station whose chain head is deeper,
asks the segment tree for the sum from that chain head to the station, then jumps to the parent of the chain head.
When both stations lie on the same chain, one final range sum finishes the path. There are O(log N) chains on the path and each range sum is O(log N),
so a query is O(log² N).</p>
<p>You can check the sample by hand. Before any update, the path 4 → 2 → 1 → 3 → 7 has loads 4 + 2 + 1 + 3 + 7. The program must report that same total,
but it reaches it through chain ranges, not through this addition.</p>

<h2>How does a node update work?</h2>
<p>An update sets the station's load, writes that load into the flattened array, and calls the segment tree's point update.
The leaf at that position changes, then every ancestor recomputes its sum from its two children. Nothing else in the tree is rebuilt.
That is O(log N).</p>

<h2>Time and space</h2>
<table border="1" cellspacing="0" cellpadding="6">
<tr><th>Operation</th><th>Complexity</th></tr>
<tr><td>HLD preprocessing</td><td>O(N)</td></tr>
<tr><td>Segment tree build</td><td>O(N)</td></tr>
<tr><td>Point update</td><td>O(log N)</td></tr>
<tr><td>Path sum query</td><td>O(log² N)</td></tr>
<tr><td>Space</td><td>O(N)</td></tr>
</table>
<p>N is the number of stations. The same classes answer the console and the dashboard, so both modes follow these bounds.</p>
)html"));
    layout->addWidget(browser, 1);
}
