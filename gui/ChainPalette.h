#pragma once

#include "HeavyLightDecomposition.h"

#include <QColor>
#include <QString>

#include <algorithm>
#include <map>
#include <vector>

inline QColor chainPaletteColor(int index) {
    static const QColor palette[] = {
        QColor("#22c55e"),
        QColor("#38bdf8"),
        QColor("#a78bfa"),
        QColor("#f472b6"),
        QColor("#fbbf24"),
        QColor("#2dd4bf"),
        QColor("#fb7185"),
        QColor("#818cf8"),
    };
    const int count = static_cast<int>(sizeof(palette) / sizeof(palette[0]));
    if (index < 0) {
        return palette[0];
    }
    return palette[index % count];
}

inline std::map<int, QColor> chainColors(const HeavyLightDecomposition& hld) {
    std::vector<int> heads;
    for (int node = 1; node <= hld.nodeCount(); ++node) {
        if (hld.getChainHead(node) == node) {
            heads.push_back(node);
        }
    }
    std::sort(heads.begin(), heads.end());
    std::map<int, QColor> colors;
    for (int i = 0; i < static_cast<int>(heads.size()); ++i) {
        colors[heads[static_cast<std::size_t>(i)]] = chainPaletteColor(i);
    }
    return colors;
}

inline QString dashOrId(int id) {
    return id == 0 ? QStringLiteral("—") : QString::number(id);
}
