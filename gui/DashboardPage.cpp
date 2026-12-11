#include "DashboardPage.h"

#include "GridSession.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QStyle>

namespace {

QFrame* makeCard(const QString& title, QLabel** valueOut, QLabel** hintOut, QWidget* parent) {
    auto* card = new QFrame(parent);
    card->setObjectName(QStringLiteral("card"));
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(4);
    auto* heading = new QLabel(title, card);
    heading->setObjectName(QStringLiteral("cardTitle"));
    heading->setWordWrap(true);
    auto* value = new QLabel(QStringLiteral("0"), card);
    value->setObjectName(QStringLiteral("cardValue"));
    layout->addWidget(heading);
    layout->addWidget(value);
    if (hintOut != nullptr) {
        auto* hint = new QLabel(card);
        hint->setObjectName(QStringLiteral("hint"));
        hint->setWordWrap(true);
        layout->addWidget(hint);
        *hintOut = hint;
    }
    *valueOut = value;
    return card;
}

bool parseNetworkText(int nodeCount, const QString& loadText, const QString& edgeText,
                      std::vector<long long>& loads, std::vector<std::pair<int, int>>& edges, QString& error) {
    const QStringList loadParts = loadText.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
    if (loadParts.size() != nodeCount) {
        error = QString("Enter exactly %1 loads. Found %2.").arg(nodeCount).arg(loadParts.size());
        return false;
    }
    loads.assign(static_cast<std::size_t>(nodeCount + 1), 0);
    for (int i = 0; i < nodeCount; ++i) {
        bool ok = false;
        const long long value = loadParts.at(i).toLongLong(&ok);
        if (!ok) {
            error = QString("Load %1 is not an integer.").arg(loadParts.at(i));
            return false;
        }
        loads[static_cast<std::size_t>(i + 1)] = value;
    }

    edges.clear();
    const QStringList lines = edgeText.split(QRegularExpression(QStringLiteral("\\r?\\n")));
    for (QString line : lines) {
        line = line.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }
        line.replace(QLatin1Char('-'), QLatin1Char(' '));
        line.replace(QLatin1Char(','), QLatin1Char(' '));
        const QStringList parts = line.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
        if (parts.size() != 2) {
            error = QString("Could not read connection \"%1\". Use two station IDs.").arg(line);
            return false;
        }
        bool okU = false;
        bool okV = false;
        const int u = parts.at(0).toInt(&okU);
        const int v = parts.at(1).toInt(&okV);
        if (!okU || !okV) {
            error = QString("Connection \"%1\" must use integer station IDs.").arg(line);
            return false;
        }
        edges.push_back({u, v});
    }
    return true;
}

}  // namespace

DashboardPage::DashboardPage(GridSession* session, QWidget* parent) : QWidget(parent), session_(session) {
    setObjectName(QStringLiteral("page"));
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto* content = new QWidget;
    content->setObjectName(QStringLiteral("content"));
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(16);

    auto* title = new QLabel(QStringLiteral("Dashboard"), content);
    title->setObjectName(QStringLiteral("pageTitle"));
    auto* subtitle = new QLabel(
        QStringLiteral("A power grid is stored as a tree. Heavy-Light Decomposition and a segment tree answer path loads."),
        content);
    subtitle->setObjectName(QStringLiteral("pageSubtitle"));
    subtitle->setWordWrap(true);
    layout->addWidget(title);
    layout->addWidget(subtitle);

    statusLine_ = new QLabel(content);
    statusLine_->setObjectName(QStringLiteral("bannerInfo"));
    statusLine_->setWordWrap(true);
    layout->addWidget(statusLine_);

    auto* cards = new QGridLayout;
    cards->setSpacing(14);
    cards->addWidget(makeCard(QStringLiteral("TOTAL POWER STATIONS"), &stationsValue_, nullptr, content), 0, 0);
    cards->addWidget(makeCard(QStringLiteral("TOTAL CONNECTIONS"), &connectionsValue_, nullptr, content), 0, 1);
    cards->addWidget(makeCard(QStringLiteral("HEAVY CHAINS"), &chainsValue_, nullptr, content), 0, 2);
    cards->addWidget(makeCard(QStringLiteral("TOTAL OPERATIONS"), &operationsValue_, nullptr, content), 1, 0);
    cards->addWidget(makeCard(QStringLiteral("CURRENT QUERY RESULT"), &queryValue_, &queryHint_, content), 1, 1);
    for (int column = 0; column < 3; ++column) {
        cards->setColumnStretch(column, 1);
    }
    layout->addLayout(cards);

    auto* about = new QFrame(content);
    about->setObjectName(QStringLiteral("card"));
    auto* aboutLayout = new QVBoxLayout(about);
    aboutLayout->setContentsMargins(18, 16, 18, 16);
    auto* aboutTitle = new QLabel(QStringLiteral("Project objective"), about);
    aboutTitle->setObjectName(QStringLiteral("cardTitle"));
    auto* aboutBody = new QLabel(
        QStringLiteral("Each node is a power station and each edge is a connection. Every station has an electrical load, "
                       "and there is exactly one path between any two stations. An update changes one station's load. "
                       "A query asks for the sum of loads on the path between two stations.\n\n"
                       "Heavy-Light Decomposition roots the tree at station 1, marks the heavy child of every station, "
                       "and lays the stations into chains. A segment tree then stores the loads in that flattened order. "
                       "Changing a load touches one leaf and its ancestors. A path query becomes a handful of range sums. "
                       "The number you see is computed by those structures, not by a separate scan written only for the screen."),
        about);
    aboutBody->setWordWrap(true);
    aboutLayout->addWidget(aboutTitle);
    aboutLayout->addWidget(aboutBody);
    layout->addWidget(about);

    auto* buttons = new QHBoxLayout;
    buttons->setSpacing(10);
    auto* sampleButton = new QPushButton(QStringLiteral("Load Sample Network"), content);
    auto* createButton = new QPushButton(QStringLiteral("Create New Network"), content);
    auto* resetButton = new QPushButton(QStringLiteral("Reset Network"), content);
    createButton->setObjectName(QStringLiteral("secondary"));
    resetButton->setObjectName(QStringLiteral("danger"));
    sampleButton->setCursor(Qt::PointingHandCursor);
    createButton->setCursor(Qt::PointingHandCursor);
    resetButton->setCursor(Qt::PointingHandCursor);
    buttons->addWidget(sampleButton);
    buttons->addWidget(createButton);
    buttons->addWidget(resetButton);
    buttons->addStretch();
    layout->addLayout(buttons);

    actionLine_ = new QLabel(QStringLiteral("The sample 7-station network is loaded so the views are ready to explore."), content);
    actionLine_->setObjectName(QStringLiteral("bannerInfo"));
    actionLine_->setWordWrap(true);
    layout->addWidget(actionLine_);
    layout->addStretch();

    scroll->setWidget(content);
    auto* pageLayout = new QVBoxLayout(this);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->addWidget(scroll);

    connect(session_, &GridSession::changed, this, [this]() { refresh(); });
    connect(sampleButton, &QPushButton::clicked, this, [this]() { loadSample(); });
    connect(createButton, &QPushButton::clicked, this, [this]() { createNetwork(); });
    connect(resetButton, &QPushButton::clicked, this, [this]() { resetNetwork(); });
    refresh();
}

void DashboardPage::refresh() {
    const PowerGrid& grid = session_->grid();
    stationsValue_->setText(QString::number(grid.nodeCount()));
    connectionsValue_->setText(QString::number(grid.edgeCount()));
    chainsValue_->setText(QString::number(grid.heavyChainCount()));
    operationsValue_->setText(QString::number(grid.operationCount()));
    operationsValue_->setToolTip(QStringLiteral("Updates and queries performed on the current network. Clearing the history table does not reset this counter."));
    if (!grid.hasNetwork()) {
        queryValue_->setText(QStringLiteral("—"));
        queryHint_->setText(QStringLiteral("No query yet"));
        statusLine_->setText(QStringLiteral("No network loaded. Create a network or load the sample."));
        return;
    }
    statusLine_->setText(QString("%1 stations and %2 connections are active. %3 heavy chains were built from the real decomposition.")
                             .arg(grid.nodeCount())
                             .arg(grid.edgeCount())
                             .arg(grid.heavyChainCount()));
    if (!grid.lastQuery().valid) {
        queryValue_->setText(QStringLiteral("—"));
        queryHint_->setText(QStringLiteral("Run a path query from Operations"));
        return;
    }
    queryValue_->setText(QString::number(grid.lastQuery().total));
    QString hint = QString("Stations %1 to %2").arg(grid.lastQuery().u).arg(grid.lastQuery().v);
    if (grid.highlightMode() == HighlightMode::Update) {
        hint += QStringLiteral(", from before a later update");
    }
    queryHint_->setText(hint);
}

void DashboardPage::setAction(const QString& text, bool ok) {
    actionLine_->setText(text);
    actionLine_->setObjectName(ok ? QStringLiteral("bannerOk") : QStringLiteral("bannerErr"));
    actionLine_->style()->unpolish(actionLine_);
    actionLine_->style()->polish(actionLine_);
}

void DashboardPage::loadSample() {
    if (session_->grid().operationCount() > 0) {
        const auto answer = QMessageBox::question(
            this, QStringLiteral("Load sample network"),
            QStringLiteral("Replace the current network and clear the operation history?"));
        if (answer != QMessageBox::Yes) {
            return;
        }
    }
    QString error;
    if (!session_->loadSample(error)) {
        setAction(error, false);
        QMessageBox::warning(this, QStringLiteral("Could not load the sample"), error);
        return;
    }
    setAction(QStringLiteral("Sample 7-station network loaded. Open Power Grid to see heavy and light edges."), true);
    emit requestPage(1);
}

void DashboardPage::resetNetwork() {
    if (!session_->grid().hasNetwork()) {
        setAction(QStringLiteral("The workspace is already empty."), true);
        return;
    }
    const auto answer = QMessageBox::question(this, QStringLiteral("Reset network"),
                                              QStringLiteral("Clear every station, connection, and recorded operation?"));
    if (answer != QMessageBox::Yes) {
        return;
    }
    session_->reset();
    setAction(QStringLiteral("Network cleared."), true);
}

void DashboardPage::createNetwork() {
    if (session_->grid().operationCount() > 0) {
        const auto answer = QMessageBox::question(
            this, QStringLiteral("Create network"),
            QStringLiteral("Replace the current network and clear the operation history?"));
        if (answer != QMessageBox::Yes) {
            return;
        }
    }

    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Create network"));
    dialog.setMinimumWidth(540);
    auto* count = new QSpinBox(&dialog);
    count->setRange(1, 2000);
    count->setValue(7);
    auto* loads = new QLineEdit(&dialog);
    loads->setPlaceholderText(QStringLiteral("1 2 3 4 5 6 7"));
    auto* edges = new QPlainTextEdit(&dialog);
    edges->setPlaceholderText(QStringLiteral("1 2\n1 3\n2 4\n2 5\n3 6\n3 7"));
    edges->setMinimumHeight(150);
    auto* form = new QFormLayout;
    form->addRow(QStringLiteral("Stations"), count);
    form->addRow(QStringLiteral("Loads"), loads);
    form->addRow(QStringLiteral("Connections"), edges);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    auto* hint = new QLabel(
        QStringLiteral("Loads are listed from station 1. Each connection is two station IDs. "
                       "A space or a dash both work. The network must be a tree: exactly N−1 connections, "
                       "no cycles, and every station reachable from station 1."),
        &dialog);
    hint->setWordWrap(true);
    hint->setObjectName(QStringLiteral("hint"));
    auto* dialogLayout = new QVBoxLayout(&dialog);
    dialogLayout->addWidget(hint);
    dialogLayout->addLayout(form);
    dialogLayout->addWidget(buttons);

    bool loaded = false;
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [this, &dialog, &loaded, count, loads, edges]() {
        QString error;
        std::vector<long long> loadValues;
        std::vector<std::pair<int, int>> edgeValues;
        if (!parseNetworkText(count->value(), loads->text(), edges->toPlainText(), loadValues, edgeValues, error) ||
            !session_->loadNetwork(count->value(), loadValues, edgeValues, error)) {
            QMessageBox::warning(&dialog, QStringLiteral("Invalid network"), error);
            return;
        }
        loaded = true;
        dialog.accept();
    });

    if (dialog.exec() == QDialog::Accepted && loaded) {
        setAction(QString("Network with %1 stations loaded.").arg(session_->grid().nodeCount()), true);
        emit requestPage(1);
    }
}
