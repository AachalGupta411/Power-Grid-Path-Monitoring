#pragma once

#include "PowerGrid.h"
#include "SampleCases.h"

#include <QObject>
#include <QString>

#include <utility>
#include <vector>

struct HistoryEntry {
    int number = 0;
    QString type;
    QString details;
    QString previousLoad;
    QString newLoad;
    QString queryResult;
    QString timestamp;
};

// Qt wrapper around PowerGrid. The algorithms stay in the core library.
// This object only records history and tells the pages when to redraw.
class GridSession : public QObject {
    Q_OBJECT

public:
    explicit GridSession(QObject* parent = nullptr);

    PowerGrid& grid() { return grid_; }
    const PowerGrid& grid() const { return grid_; }
    const std::vector<HistoryEntry>& history() const { return history_; }

    bool loadNetwork(int nodeCount, const std::vector<long long>& loads,
                     const std::vector<std::pair<int, int>>& edges, QString& error);
    bool loadSample(QString& error);
    bool applySample(const SampleCase& sample, QString& error);
    void reset();
    void clearHistory();

    bool updateLoad(int node, long long value, QString& error);
    bool queryPath(int from, int to, long long& total, QString& error);

signals:
    void changed();

private:
    QString timestamp() const;

    PowerGrid grid_;
    std::vector<HistoryEntry> history_;
};
