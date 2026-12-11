#include "GridSession.h"

#include <QDateTime>

GridSession::GridSession(QObject* parent) : QObject(parent) {}

QString GridSession::timestamp() const {
    return QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
}

bool GridSession::loadNetwork(int nodeCount, const std::vector<long long>& loads,
                              const std::vector<std::pair<int, int>>& edges, QString& error) {
    std::string message;
    if (!grid_.loadNetwork(nodeCount, loads, edges, message)) {
        error = QString::fromStdString(message);
        return false;
    }
    history_.clear();
    emit changed();
    return true;
}

bool GridSession::loadSample(QString& error) {
    const std::vector<SampleCase> cases = builtInCases();
    if (cases.empty()) {
        error = QStringLiteral("No sample network is available.");
        return false;
    }
    return loadNetwork(cases.front().nodeCount, cases.front().loads, cases.front().edges, error);
}

bool GridSession::applySample(const SampleCase& sample, QString& error) {
    if (!loadNetwork(sample.nodeCount, sample.loads, sample.edges, error)) {
        return false;
    }
    for (const GridOp& op : sample.operations) {
        if (op.type == GridOp::Type::Query) {
            long long total = 0;
            if (!queryPath(op.a, op.b, total, error)) {
                return false;
            }
        } else if (!updateLoad(op.a, op.value, error)) {
            return false;
        }
    }
    return true;
}

void GridSession::reset() {
    grid_.reset();
    history_.clear();
    emit changed();
}

void GridSession::clearHistory() {
    history_.clear();
    emit changed();
}

bool GridSession::updateLoad(int node, long long value, QString& error) {
    std::string message;
    if (!grid_.updateLoad(node, value, message)) {
        error = QString::fromStdString(message);
        return false;
    }
    const UpdateTrace& trace = grid_.lastUpdate();
    HistoryEntry entry;
    entry.number = grid_.operationCount();
    entry.type = QStringLiteral("Update");
    entry.details = QString("Station %1").arg(node);
    entry.previousLoad = QString::number(trace.previousLoad);
    entry.newLoad = QString::number(trace.newLoad);
    entry.queryResult = QStringLiteral("—");
    entry.timestamp = timestamp();
    history_.push_back(entry);
    emit changed();
    return true;
}

bool GridSession::queryPath(int from, int to, long long& total, QString& error) {
    std::string message;
    if (!grid_.queryPath(from, to, total, message)) {
        error = QString::fromStdString(message);
        return false;
    }
    HistoryEntry entry;
    entry.number = grid_.operationCount();
    entry.type = QStringLiteral("Query");
    entry.details = QString("Path %1 → %2").arg(from).arg(to);
    entry.previousLoad = QStringLiteral("—");
    entry.newLoad = QStringLiteral("—");
    entry.queryResult = QString::number(total);
    entry.timestamp = timestamp();
    history_.push_back(entry);
    emit changed();
    return true;
}
