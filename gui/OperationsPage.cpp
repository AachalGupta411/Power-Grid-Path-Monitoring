#include "OperationsPage.h"

#include "GridSession.h"
#include "TraceFormat.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSplitter>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {

QFrame* formCard(const QString& title, const QString& body, QWidget* parent) {
    auto* card = new QFrame(parent);
    card->setObjectName(QStringLiteral("card"));
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(10);
    auto* heading = new QLabel(title, card);
    heading->setObjectName(QStringLiteral("cardTitle"));
    auto* text = new QLabel(body, card);
    text->setWordWrap(true);
    text->setObjectName(QStringLiteral("hint"));
    layout->addWidget(heading);
    layout->addWidget(text);
    return card;
}

bool readInt(const QLineEdit* edit, int& value, QString& error, const QString& label) {
    bool ok = false;
    value = edit->text().trimmed().toInt(&ok);
    if (!ok) {
        error = QString("Enter an integer for %1.").arg(label);
        return false;
    }
    return true;
}

bool readLong(const QLineEdit* edit, long long& value, QString& error, const QString& label) {
    bool ok = false;
    value = edit->text().trimmed().toLongLong(&ok);
    if (!ok) {
        error = QString("Enter an integer for %1. Negative loads are allowed.").arg(label);
        return false;
    }
    return true;
}

void styleResult(QPlainTextEdit* box, bool ok) {
    box->setStyleSheet(ok ? QStringLiteral("QPlainTextEdit { background: #052e1a; border: 1px solid #166534; color: #dcfce7; }")
                          : QStringLiteral("QPlainTextEdit { background: #3f1212; border: 1px solid #991b1b; color: #fee2e2; }"));
}

}  // namespace

OperationsPage::OperationsPage(GridSession* session, QWidget* parent) : QWidget(parent), session_(session) {
    setObjectName(QStringLiteral("page"));
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(12);

    auto* title = new QLabel(QStringLiteral("Operations"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    auto* subtitle = new QLabel(
        QStringLiteral("Updates and queries call the C++ backend. The path total is the value returned by Heavy-Light Decomposition."),
        this);
    subtitle->setObjectName(QStringLiteral("pageSubtitle"));
    subtitle->setWordWrap(true);
    layout->addWidget(title);
    layout->addWidget(subtitle);

    auto* updateCard = formCard(
        QStringLiteral("UPDATE STATION LOAD"),
        QStringLiteral("Writes one station and updates the matching segment-tree leaf. Chains, parents, and positions stay the same."),
        this);
    updateNode_ = new QLineEdit(updateCard);
    updateLoad_ = new QLineEdit(updateCard);
    updateNode_->setPlaceholderText(QStringLiteral("Station ID"));
    updateLoad_->setPlaceholderText(QStringLiteral("New load"));
    auto* updateButton = new QPushButton(QStringLiteral("UPDATE LOAD"), updateCard);
    updateButton->setCursor(Qt::PointingHandCursor);
    auto* updateForm = new QGridLayout;
    updateForm->addWidget(new QLabel(QStringLiteral("Node ID"), updateCard), 0, 0);
    updateForm->addWidget(updateNode_, 0, 1);
    updateForm->addWidget(new QLabel(QStringLiteral("New load"), updateCard), 1, 0);
    updateForm->addWidget(updateLoad_, 1, 1);
    qobject_cast<QVBoxLayout*>(updateCard->layout())->addLayout(updateForm);
    qobject_cast<QVBoxLayout*>(updateCard->layout())->addWidget(updateButton);

    auto* queryCard = formCard(
        QStringLiteral("PATH SUM QUERY"),
        QStringLiteral("Splits the unique path into heavy-chain ranges and sums each range in the segment tree."),
        this);
    queryFrom_ = new QLineEdit(queryCard);
    queryTo_ = new QLineEdit(queryCard);
    queryFrom_->setPlaceholderText(QStringLiteral("Starting station"));
    queryTo_->setPlaceholderText(QStringLiteral("Destination station"));
    auto* queryButton = new QPushButton(QStringLiteral("CALCULATE PATH LOAD"), queryCard);
    queryButton->setCursor(Qt::PointingHandCursor);
    auto* queryForm = new QGridLayout;
    queryForm->addWidget(new QLabel(QStringLiteral("Starting node (u)"), queryCard), 0, 0);
    queryForm->addWidget(queryFrom_, 0, 1);
    queryForm->addWidget(new QLabel(QStringLiteral("Destination node (v)"), queryCard), 1, 0);
    queryForm->addWidget(queryTo_, 1, 1);
    qobject_cast<QVBoxLayout*>(queryCard->layout())->addLayout(queryForm);
    qobject_cast<QVBoxLayout*>(queryCard->layout())->addWidget(queryButton);

    auto* forms = new QHBoxLayout;
    forms->setSpacing(14);
    forms->addWidget(updateCard, 1);
    forms->addWidget(queryCard, 1);
    layout->addLayout(forms);

    resultTitle_ = new QLabel(QStringLiteral("Run an update or a path query."), this);
    resultTitle_->setObjectName(QStringLiteral("resultTitle"));
    resultTitle_->setWordWrap(true);
    resultDetails_ = new QPlainTextEdit(this);
    resultDetails_->setReadOnly(true);
    resultDetails_->setPlaceholderText(QStringLiteral("Chain segments and segment-tree ranges will appear here."));
    resultDetails_->setMinimumHeight(140);
    QFont mono(QStringLiteral("Menlo"));
    mono.setStyleHint(QFont::Monospace);
    mono.setPointSize(11);
    resultDetails_->setFont(mono);
    layout->addWidget(resultTitle_);
    layout->addWidget(resultDetails_);

    auto* historyHeader = new QHBoxLayout;
    auto* historyTitle = new QLabel(QStringLiteral("Operation history"), this);
    historyTitle->setObjectName(QStringLiteral("pageTitle"));
    auto* clearButton = new QPushButton(QStringLiteral("Clear history"), this);
    clearButton->setObjectName(QStringLiteral("secondary"));
    clearButton->setCursor(Qt::PointingHandCursor);
    historyHeader->addWidget(historyTitle);
    historyHeader->addStretch();
    historyHeader->addWidget(clearButton);
    layout->addLayout(historyHeader);

    history_ = new QTableWidget(this);
    history_->setColumnCount(7);
    history_->setHorizontalHeaderLabels({QStringLiteral("#"), QStringLiteral("Type"), QStringLiteral("Details"),
                                         QStringLiteral("Previous load"), QStringLiteral("New load"),
                                         QStringLiteral("Query result"), QStringLiteral("Timestamp")});
    history_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    history_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    history_->verticalHeader()->setVisible(false);
    history_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    history_->setSelectionBehavior(QAbstractItemView::SelectRows);
    history_->setAlternatingRowColors(true);
    history_->setShowGrid(false);
    layout->addWidget(history_, 1);

    connect(updateButton, &QPushButton::clicked, this, [this]() { updateStation(); });
    connect(queryButton, &QPushButton::clicked, this, [this]() { calculatePath(); });
    connect(updateLoad_, &QLineEdit::returnPressed, updateButton, &QPushButton::click);
    connect(updateNode_, &QLineEdit::returnPressed, updateButton, &QPushButton::click);
    connect(queryFrom_, &QLineEdit::returnPressed, queryButton, &QPushButton::click);
    connect(queryTo_, &QLineEdit::returnPressed, queryButton, &QPushButton::click);
    connect(clearButton, &QPushButton::clicked, this, [this]() { session_->clearHistory(); });
    connect(session_, &GridSession::changed, this, [this]() { refreshHistory(); });
    refreshHistory();
}

void OperationsPage::showSuccess(const QString& title, const QString& details) {
    resultTitle_->setText(title);
    resultTitle_->setStyleSheet(QStringLiteral("color: #86efac; font-size: 20px; font-weight: 700;"));
    resultDetails_->setPlainText(details);
    styleResult(resultDetails_, true);
}

void OperationsPage::showError(const QString& message) {
    resultTitle_->setText(QStringLiteral("The operation was not applied."));
    resultTitle_->setStyleSheet(QStringLiteral("color: #fca5a5; font-size: 20px; font-weight: 700;"));
    resultDetails_->setPlainText(message);
    styleResult(resultDetails_, false);
}

void OperationsPage::updateStation() {
    QString error;
    int node = 0;
    long long value = 0;
    if (!readInt(updateNode_, node, error, QStringLiteral("the station ID")) ||
        !readLong(updateLoad_, value, error, QStringLiteral("the new load"))) {
        showError(error);
        return;
    }
    if (!session_->updateLoad(node, value, error)) {
        showError(error);
        return;
    }
    const UpdateTrace& trace = session_->grid().lastUpdate();
    showSuccess(QString("Station %1 load updated to %2").arg(trace.node).arg(trace.newLoad),
                formatUpdateReport(session_->grid()));
}

void OperationsPage::calculatePath() {
    QString error;
    int from = 0;
    int to = 0;
    if (!readInt(queryFrom_, from, error, QStringLiteral("the starting station")) ||
        !readInt(queryTo_, to, error, QStringLiteral("the destination station"))) {
        showError(error);
        return;
    }
    long long total = 0;
    if (!session_->queryPath(from, to, total, error)) {
        showError(error);
        return;
    }
    showSuccess(QString("Total load from Station %1 to Station %2 = %3").arg(from).arg(to).arg(total),
                formatQueryReport(session_->grid()));
}

void OperationsPage::refreshHistory() {
    if (session_->history().empty() && session_->grid().operationCount() == 0) {
        resultTitle_->setText(QStringLiteral("Run an update or a path query."));
        resultTitle_->setStyleSheet(QStringLiteral("color: #86efac; font-size: 20px; font-weight: 700;"));
        resultDetails_->clear();
        resultDetails_->setStyleSheet(QString());
    }
    const std::vector<HistoryEntry>& rows = session_->history();
    const bool grew = static_cast<int>(rows.size()) > lastHistoryRows_;
    history_->setRowCount(static_cast<int>(rows.size()));
    for (int row = 0; row < static_cast<int>(rows.size()); ++row) {
        const HistoryEntry& entry = rows[static_cast<std::size_t>(row)];
        const QStringList cells = {QString::number(entry.number), entry.type, entry.details, entry.previousLoad,
                                   entry.newLoad, entry.queryResult, entry.timestamp};
        for (int column = 0; column < cells.size(); ++column) {
            auto* item = new QTableWidgetItem(cells.at(column));
            item->setFlags(item->flags() & ~Qt::ItemIsEditable);
            item->setTextAlignment(column == 2 || column == 6 ? Qt::AlignLeft | Qt::AlignVCenter : Qt::AlignCenter);
            history_->setItem(row, column, item);
        }
    }
    lastHistoryRows_ = static_cast<int>(rows.size());
    if (grew) {
        history_->scrollToBottom();
    }
}
