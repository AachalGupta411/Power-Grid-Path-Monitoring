#pragma once

#include "PowerGrid.h"

#include <QString>
#include <QStringList>

#include <map>

inline QString formatQueryReport(const PowerGrid& grid) {
    const QueryTrace& trace = grid.lastQuery();
    if (!trace.valid) {
        return QStringLiteral("No path query yet.");
    }
    const HeavyLightDecomposition& hld = grid.decomposition();
    QString text;
    text += QString("Total load from Station %1 to Station %2 = %3\n\n")
                .arg(trace.u)
                .arg(trace.v)
                .arg(trace.total);
    text += QStringLiteral("This total is the sum of the segment-tree range queries below.\n");
    text += QStringLiteral("Each range is one heavy-chain piece of the path.\n\n");

    QStringList route;
    for (int node : trace.pathNodes) {
        route << QString::number(node);
    }
    text += QString("Stations on the path: %1\n\n").arg(route.join(QStringLiteral(" → ")));
    text += QStringLiteral("HLD chain segments:\n");

    int index = 1;
    for (const ChainSegment& segment : trace.segments) {
        QStringList stations;
        for (int position = segment.leftPos; position <= segment.rightPos; ++position) {
            stations << QString::number(hld.getNodeAtPosition(position));
        }
        text += QString("%1. Chain head %2, flattened positions %3..%4\n")
                    .arg(index)
                    .arg(segment.chainHead)
                    .arg(segment.leftPos)
                    .arg(segment.rightPos);
        text += QString("   Stations: %1\n").arg(stations.join(QStringLiteral(" - ")));
        text += QString("   Segment-tree range sum: %1\n").arg(segment.sum);
        QStringList covers;
        for (const SegmentTree::CoverNode& cover : segment.cover) {
            covers << QString("[%1, %2] = %3").arg(cover.rangeL).arg(cover.rangeR).arg(cover.sum);
        }
        text += QString("   Canonical segment-tree nodes: %1\n")
                    .arg(covers.isEmpty() ? QStringLiteral("(none)") : covers.join(QStringLiteral(", ")));
        ++index;
    }
    return text;
}

inline QString formatUpdateReport(const PowerGrid& grid) {
    const UpdateTrace& trace = grid.lastUpdate();
    if (!trace.valid) {
        return QStringLiteral("No load update yet.");
    }
    std::map<int, SegmentTree::NodeView> byIndex;
    for (const SegmentTree::NodeView& view : grid.decomposition().segmentTree().snapshot()) {
        byIndex[view.index] = view;
    }
    QString text;
    text += QString("Updated station %1 from %2 to %3.\n").arg(trace.node).arg(trace.previousLoad).arg(trace.newLoad);
    text += QString("Flattened position %1 was written in the segment tree.\n").arg(trace.position);
    text += QStringLiteral("Only the leaf and its ancestors were recomputed. Heavy-Light Decomposition was not rebuilt.\n\n");
    for (int index : trace.affectedTreeNodes) {
        const auto found = byIndex.find(index);
        if (found == byIndex.end()) {
            continue;
        }
        const SegmentTree::NodeView& view = found->second;
        const bool leaf = index == trace.affectedTreeNodes.back();
        text += QString("%1  tree node %2  range [%3, %4]  sum %5\n")
                    .arg(leaf ? QStringLiteral("Leaf    ") : QStringLiteral("Ancestor"))
                    .arg(view.index)
                    .arg(view.rangeL)
                    .arg(view.rangeR)
                    .arg(view.sum);
    }
    return text;
}
