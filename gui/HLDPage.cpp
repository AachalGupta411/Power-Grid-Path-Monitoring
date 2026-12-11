#include "HLDPage.h"

#include "ChainPalette.h"
#include "GridSession.h"

#include <algorithm>

#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QScrollArea>
#include <QTableWidget>
#include <QVBoxLayout>

#include <map>
#include <vector>

HLDPage::HLDPage(GridSession* session, QWidget* parent) : QWidget(parent), session_(session) {
    setObjectName(QStringLiteral("page"));
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(12);

    auto* title = new QLabel(QStringLiteral("HLD Visualization"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    auto* subtitle = new QLabel(
        QStringLiteral("Every value in this table is read from the Heavy-Light Decomposition after it roots the tree at station 1. "
                       "When two children have the same subtree size, the earlier child in the connection list becomes the heavy child."),
        this);
    subtitle->setObjectName(QStringLiteral("pageSubtitle"));
    subtitle->setWordWrap(true);
    summary_ = new QLabel(this);
    summary_->setObjectName(QStringLiteral("bannerInfo"));
    summary_->setWordWrap(true);
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addWidget(summary_);

    auto* chainCard = new QFrame(this);
    chainCard->setObjectName(QStringLiteral("card"));
    auto* chainCardLayout = new QVBoxLayout(chainCard);
    chainCardLayout->setContentsMargins(16, 14, 16, 14);
    auto* chainTitle = new QLabel(QStringLiteral("Heavy chains"), chainCard);
    chainTitle->setObjectName(QStringLiteral("cardTitle"));
    chainCardLayout->addWidget(chainTitle);
    auto* chainHost = new QWidget(chainCard);
    chainLayout_ = new QVBoxLayout(chainHost);
    chainLayout_->setContentsMargins(0, 0, 0, 0);
    chainLayout_->setSpacing(8);
    auto* chainScroll = new QScrollArea(chainCard);
    chainScroll->setWidgetResizable(true);
    chainScroll->setFrameShape(QFrame::NoFrame);
    chainScroll->setWidget(chainHost);
    chainScroll->setMinimumHeight(120);
    chainScroll->setMaximumHeight(190);
    chainCardLayout->addWidget(chainScroll);
    layout->addWidget(chainCard);

    auto* flatCard = new QFrame(this);
    flatCard->setObjectName(QStringLiteral("card"));
    auto* flatLayout = new QVBoxLayout(flatCard);
    flatLayout->setContentsMargins(16, 14, 16, 14);
    auto* flatTitle = new QLabel(QStringLiteral("Flattened array"), flatCard);
    flatTitle->setObjectName(QStringLiteral("cardTitle"));
    flatView_ = new QPlainTextEdit(flatCard);
    flatView_->setReadOnly(true);
    flatView_->setMaximumHeight(88);
    QFont mono(QStringLiteral("Menlo"));
    mono.setStyleHint(QFont::Monospace);
    mono.setPointSize(12);
    flatView_->setFont(mono);
    flatLayout->addWidget(flatTitle);
    flatLayout->addWidget(flatView_);
    layout->addWidget(flatCard);

    table_ = new QTableWidget(this);
    table_->setColumnCount(8);
    table_->setHorizontalHeaderLabels({QStringLiteral("Node"), QStringLiteral("Parent"), QStringLiteral("Depth"),
                                       QStringLiteral("Subtree Size"), QStringLiteral("Heavy Child"),
                                       QStringLiteral("Chain Head"), QStringLiteral("Position"), QStringLiteral("Load")});
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table_->verticalHeader()->setVisible(false);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setAlternatingRowColors(true);
    table_->setShowGrid(false);
    layout->addWidget(table_, 1);

    connect(session_, &GridSession::changed, this, [this]() { refresh(); });
    refresh();
}

void HLDPage::clearChainLayout() {
    while (QLayoutItem* child = chainLayout_->takeAt(0)) {
        delete child->widget();
        delete child;
    }
}

void HLDPage::refresh() {
    clearChainLayout();
    const PowerGrid& grid = session_->grid();
    if (!grid.hasNetwork()) {
        summary_->setText(QStringLiteral("No network loaded."));
        flatView_->setPlainText(QStringLiteral("Node order:  [ ]\nLoad array:  [ ]"));
        table_->setRowCount(0);
        return;
    }

    const HeavyLightDecomposition& hld = grid.decomposition();
    const int n = hld.nodeCount();
    summary_->setText(QString("%1 stations decomposed into %2 heavy chains. A heavy edge joins a station to its heavy child. "
                              "Every other edge is light, and a light child starts a new chain.")
                          .arg(n)
                          .arg(hld.heavyChainCount()));

    std::map<int, std::vector<int>> chains;
    for (int node = 1; node <= n; ++node) {
        chains[hld.getChainHead(node)].push_back(node);
    }
    const std::map<int, QColor> colors = chainColors(hld);
    int chainNumber = 1;
    for (auto& entry : chains) {
        const int head = entry.first;
        std::vector<int>& nodes = entry.second;
        std::sort(nodes.begin(), nodes.end(), [&](int a, int b) {
            return hld.getPosition(a) < hld.getPosition(b);
        });
        auto* row = new QWidget;
        auto* rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(8);
        auto* name = new QLabel(QString("Chain %1  ·  head %2").arg(chainNumber).arg(head), row);
        name->setMinimumWidth(150);
        rowLayout->addWidget(name);
        const QColor color = colors.count(head) ? colors.at(head) : QColor("#22c55e");
        for (int node : nodes) {
            auto* chip = new QLabel(QString::number(node), row);
            chip->setAlignment(Qt::AlignCenter);
            chip->setMinimumWidth(32);
            chip->setStyleSheet(QString("background: %1; color: #0b1220; border-radius: 10px; padding: 4px 8px; font-weight: 700;")
                                    .arg(color.name()));
            rowLayout->addWidget(chip);
        }
        rowLayout->addStretch();
        chainLayout_->addWidget(row);
        ++chainNumber;
    }

    QStringList order;
    QStringList loads;
    for (int position = 1; position <= n; ++position) {
        order << QString::number(hld.getNodeAtPosition(position));
        loads << QString::number(hld.getBaseValue(position));
    }
    flatView_->setPlainText(QString("Node order:  [%1]\nLoad array:  [%2]")
                                .arg(order.join(QStringLiteral(", ")))
                                .arg(loads.join(QStringLiteral(", "))));

    table_->setRowCount(n);
    for (int node = 1; node <= n; ++node) {
        const QStringList cells = {
            QString::number(node),
            dashOrId(hld.getParent(node)),
            QString::number(hld.getDepth(node)),
            QString::number(hld.getSubtreeSize(node)),
            dashOrId(hld.getHeavyChild(node)),
            QString::number(hld.getChainHead(node)),
            QString::number(hld.getPosition(node)),
            QString::number(hld.getNodeLoad(node)),
        };
        for (int column = 0; column < cells.size(); ++column) {
            auto* item = new QTableWidgetItem(cells.at(column));
            item->setTextAlignment(Qt::AlignCenter);
            item->setFlags(item->flags() & ~Qt::ItemIsEditable);
            table_->setItem(node - 1, column, item);
        }
    }
}
