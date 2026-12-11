#include "PowerGridPage.h"

#include "ChainPalette.h"
#include "GridSession.h"
#include "ZoomView.h"

#include <QFrame>
#include <QGraphicsItem>
#include <QGraphicsLineItem>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QStyleOptionGraphicsItem>
#include <QVBoxLayout>

#include <set>
#include <utility>
#include <vector>

namespace {

class StationNodeItem : public QGraphicsItem {
public:
    enum { Type = UserType + 1 };

    StationNodeItem(int id, long long load, bool onPath, bool updated, const QColor& chainColor)
        : id_(id), load_(load), onPath_(onPath), updated_(updated), chainColor_(chainColor) {
        setFlag(ItemIsSelectable, true);
        setAcceptHoverEvents(true);
        setToolTip(QString("Station %1, load %2").arg(id_).arg(load_));
    }

    int type() const override { return Type; }
    int stationId() const { return id_; }

    QRectF boundingRect() const override { return QRectF(-40, -40, 80, 80); }

    void paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override {
        painter->setRenderHint(QPainter::Antialiasing, true);
        QColor fill("#16324f");
        QColor border("#64748b");
        qreal width = 1.6;
        if (onPath_) {
            fill = QColor("#4c1d1d");
            border = QColor("#ef4444");
            width = 3.0;
        }
        if (updated_) {
            fill = QColor("#4a3c0a");
            border = QColor("#facc15");
            width = 3.2;
        }
        painter->setBrush(fill);
        painter->setPen(QPen(border, width));
        painter->drawEllipse(QRectF(-30, -30, 60, 60));

        painter->setPen(Qt::NoPen);
        painter->setBrush(chainColor_);
        painter->drawEllipse(QPointF(0, 20), 3.5, 3.5);

        painter->setPen(QColor("#f8fafc"));
        QFont idFont = painter->font();
        idFont.setBold(true);
        idFont.setPixelSize(15);
        painter->setFont(idFont);
        painter->drawText(QRectF(-28, -20, 56, 20), Qt::AlignCenter, QString::number(id_));

        QFont loadFont = painter->font();
        loadFont.setBold(false);
        loadFont.setPixelSize(11);
        painter->setFont(loadFont);
        painter->setPen(QColor("#cbd5e1"));
        painter->drawText(QRectF(-28, -2, 56, 16), Qt::AlignCenter, QString::number(load_));

        if (isSelected()) {
            painter->setBrush(Qt::NoBrush);
            painter->setPen(QPen(QColor("#7dd3fc"), 2.0));
            painter->drawEllipse(QRectF(-36, -36, 72, 72));
        }
    }

private:
    int id_ = 0;
    long long load_ = 0;
    bool onPath_ = false;
    bool updated_ = false;
    QColor chainColor_;
};

QFrame* legendRow(const QString& color, const QString& text, QWidget* parent) {
    auto* row = new QFrame(parent);
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 2, 0, 2);
    layout->setSpacing(8);
    auto* swatch = new QLabel(row);
    swatch->setFixedSize(28, 6);
    swatch->setStyleSheet(QString("background: %1; border-radius: 3px;").arg(color));
    auto* label = new QLabel(text, row);
    label->setObjectName(QStringLiteral("hint"));
    layout->addWidget(swatch);
    layout->addWidget(label, 1);
    return row;
}

}  // namespace

PowerGridPage::PowerGridPage(GridSession* session, QWidget* parent) : QWidget(parent), session_(session) {
    setObjectName(QStringLiteral("page"));
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(12);

    auto* title = new QLabel(QStringLiteral("Power Grid"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    auto* subtitle = new QLabel(
        QStringLiteral("Green edges are heavy, orange edges are light, and red edges are the queried path. "
                       "The dot on each station shows its heavy-chain colour. Scroll to move and use the wheel to zoom."),
        this);
    subtitle->setObjectName(QStringLiteral("pageSubtitle"));
    subtitle->setWordWrap(true);
    layout->addWidget(title);
    layout->addWidget(subtitle);

    scene_ = new QGraphicsScene(this);
    view_ = new ZoomView(this);
    view_->setScene(scene_);
    view_->setMinimumHeight(420);

    auto* panel = new QFrame(this);
    panel->setObjectName(QStringLiteral("card"));
    panel->setFixedWidth(320);
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(16, 16, 16, 16);
    panelLayout->setSpacing(8);
    auto* panelTitle = new QLabel(QStringLiteral("Station details"), panel);
    panelTitle->setObjectName(QStringLiteral("cardTitle"));
    details_ = new QLabel(panel);
    details_->setWordWrap(true);
    details_->setTextFormat(Qt::RichText);
    details_->setAlignment(Qt::AlignTop);
    pathLabel_ = new QLabel(panel);
    pathLabel_->setWordWrap(true);
    pathLabel_->setObjectName(QStringLiteral("hint"));
    auto* legendTitle = new QLabel(QStringLiteral("Edge legend"), panel);
    legendTitle->setObjectName(QStringLiteral("cardTitle"));
    auto* fitButton = new QPushButton(QStringLiteral("Fit to view"), panel);
    fitButton->setObjectName(QStringLiteral("secondary"));
    fitButton->setCursor(Qt::PointingHandCursor);
    panelLayout->addWidget(panelTitle);
    panelLayout->addWidget(details_);
    panelLayout->addWidget(pathLabel_);
    panelLayout->addSpacing(8);
    panelLayout->addWidget(legendTitle);
    panelLayout->addWidget(legendRow("#22c55e", QStringLiteral("Heavy edge"), panel));
    panelLayout->addWidget(legendRow("#f59e0b", QStringLiteral("Light edge"), panel));
    panelLayout->addWidget(legendRow("#ef4444", QStringLiteral("Queried path"), panel));
    panelLayout->addWidget(legendRow("#facc15", QStringLiteral("Updated station"), panel));
    panelLayout->addWidget(legendRow("#7dd3fc", QStringLiteral("Selected station"), panel));
    panelLayout->addStretch();
    panelLayout->addWidget(fitButton);

    auto* row = new QHBoxLayout;
    row->setSpacing(16);
    row->addWidget(view_, 1);
    row->addWidget(panel);
    layout->addLayout(row, 1);

    connect(scene_, &QGraphicsScene::selectionChanged, this, [this]() { onSelectionChanged(); });
    connect(session_, &GridSession::changed, this, [this]() { refresh(); });
    connect(fitButton, &QPushButton::clicked, this, [this]() { view_->fitNow(); });
    refresh();
}

void PowerGridPage::onSelectionChanged() {
    if (rebuilding_) {
        return;
    }
    selectedId_ = 0;
    const QList<QGraphicsItem*> items = scene_->selectedItems();
    for (QGraphicsItem* item : items) {
        if (item->type() == StationNodeItem::Type) {
            selectedId_ = static_cast<StationNodeItem*>(item)->stationId();
            break;
        }
    }
    updateDetails();
}

void PowerGridPage::updateDetails() {
    const PowerGrid& grid = session_->grid();
    if (!grid.hasNetwork()) {
        details_->setText(QStringLiteral("Load a network from the Dashboard."));
        pathLabel_->clear();
        return;
    }
    if (grid.highlightMode() == HighlightMode::Query && grid.lastQuery().valid) {
        QStringList names;
        for (int node : grid.lastQuery().pathNodes) {
            names << QString::number(node);
        }
        pathLabel_->setText(QString("Active path: %1\nPath load from the segment tree: %2")
                                .arg(names.join(QStringLiteral(" → ")))
                                .arg(grid.lastQuery().total));
    } else if (grid.highlightMode() == HighlightMode::Update && grid.lastUpdate().valid) {
        pathLabel_->setText(QString("Station %1 was just updated to %2.")
                                .arg(grid.lastUpdate().node)
                                .arg(grid.lastUpdate().newLoad));
    } else {
        pathLabel_->setText(QStringLiteral("Run a query or an update from Operations to highlight the tree."));
    }

    if (selectedId_ < 1 || selectedId_ > grid.nodeCount()) {
        details_->setText(QStringLiteral("Click a station. Its parent, depth, subtree, heavy child, chain, and load come from the backend."));
        return;
    }
    const HeavyLightDecomposition& hld = grid.decomposition();
    const int node = selectedId_;
    const int parent = hld.getParent(node);
    const QString edgeKind = parent == 0 ? QStringLiteral("Root")
                                         : (hld.isHeavyEdge(node, parent) ? QStringLiteral("Heavy") : QStringLiteral("Light"));
    details_->setText(QString("<p><b>Station %1</b></p>"
                              "<p>Load: %2</p>"
                              "<p>Parent: %3</p>"
                              "<p>Depth: %4</p>"
                              "<p>Subtree size: %5</p>"
                              "<p>Heavy child: %6</p>"
                              "<p>Chain head: %7</p>"
                              "<p>Flattened position: %8</p>"
                              "<p>Edge to parent: %9</p>")
                          .arg(node)
                          .arg(hld.getNodeLoad(node))
                          .arg(dashOrId(parent))
                          .arg(hld.getDepth(node))
                          .arg(hld.getSubtreeSize(node))
                          .arg(dashOrId(hld.getHeavyChild(node)))
                          .arg(hld.getChainHead(node))
                          .arg(hld.getPosition(node))
                          .arg(edgeKind));
}

void PowerGridPage::refresh() {
    rebuilding_ = true;
    scene_->blockSignals(true);
    scene_->clear();

    const PowerGrid& grid = session_->grid();
    if (selectedId_ > grid.nodeCount()) {
        selectedId_ = 0;
    }
    if (!grid.hasNetwork()) {
        auto* empty = scene_->addText(QStringLiteral("No network loaded.\nUse the Dashboard to load the sample or create a tree."));
        empty->setDefaultTextColor(QColor("#94a3b8"));
        scene_->blockSignals(false);
        rebuilding_ = false;
        updateDetails();
        if (fittedCount_ != 0) {
            fittedCount_ = 0;
            view_->requestFit();
        }
        return;
    }

    const HeavyLightDecomposition& hld = grid.decomposition();
    const int n = hld.nodeCount();
    std::vector<double> x(static_cast<std::size_t>(n + 1), 0);
    std::vector<double> y(static_cast<std::size_t>(n + 1), 0);
    struct Frame {
        int node;
        int next;
    };
    std::vector<Frame> stack;
    stack.push_back({1, 0});
    double cursor = 0;
    while (!stack.empty()) {
        const int node = stack.back().node;
        const int next = stack.back().next;
        const std::vector<int>& kids = hld.childrenOf(node);
        if (next < static_cast<int>(kids.size())) {
            stack.back().next = next + 1;
            stack.push_back({kids[static_cast<std::size_t>(next)], 0});
            continue;
        }
        stack.pop_back();
        y[static_cast<std::size_t>(node)] = hld.getDepth(node);
        if (kids.empty()) {
            x[static_cast<std::size_t>(node)] = cursor;
            cursor += 1.0;
        } else {
            x[static_cast<std::size_t>(node)] =
                (x[static_cast<std::size_t>(kids.front())] + x[static_cast<std::size_t>(kids.back())]) / 2.0;
        }
    }

    const double xGap = 120.0;
    const double yGap = 130.0;
    auto centerOf = [&](int node) {
        return QPointF(x[static_cast<std::size_t>(node)] * xGap, y[static_cast<std::size_t>(node)] * yGap);
    };

    std::set<int> pathNodes;
    std::set<std::pair<int, int>> pathEdges;
    if (grid.highlightMode() == HighlightMode::Query && grid.lastQuery().valid) {
        const std::vector<int>& path = grid.lastQuery().pathNodes;
        for (int node : path) {
            pathNodes.insert(node);
        }
        for (std::size_t i = 1; i < path.size(); ++i) {
            int a = path[i - 1];
            int b = path[i];
            if (a > b) {
                std::swap(a, b);
            }
            pathEdges.insert({a, b});
        }
    }
    const int updatedNode = (grid.highlightMode() == HighlightMode::Update && grid.lastUpdate().valid)
                                ? grid.lastUpdate().node
                                : 0;
    const std::map<int, QColor> colors = chainColors(hld);

    for (const auto& edge : grid.edges()) {
        int a = edge.first;
        int b = edge.second;
        const QPointF from = centerOf(a);
        const QPointF to = centerOf(b);
        if (a > b) {
            std::swap(a, b);
        }
        QColor color = hld.isHeavyEdge(edge.first, edge.second) ? QColor("#22c55e") : QColor("#f59e0b");
        qreal width = color == QColor("#22c55e") ? 3.2 : 2.2;
        if (pathEdges.count({a, b}) != 0) {
            color = QColor("#ef4444");
            width = 4.0;
        }
        auto* line = scene_->addLine(QLineF(from, to), QPen(color, width, Qt::SolidLine, Qt::RoundCap));
        line->setZValue(0);
    }

    for (int node = 1; node <= n; ++node) {
        const int head = hld.getChainHead(node);
        const QColor chain = colors.count(head) ? colors.at(head) : QColor("#22c55e");
        auto* item = new StationNodeItem(node, hld.getNodeLoad(node), pathNodes.count(node) != 0, node == updatedNode, chain);
        item->setPos(centerOf(node));
        item->setZValue(1);
        if (node == selectedId_) {
            item->setSelected(true);
        }
        scene_->addItem(item);
    }

    scene_->setSceneRect(scene_->itemsBoundingRect().adjusted(-80, -80, 80, 80));
    scene_->blockSignals(false);
    rebuilding_ = false;
    updateDetails();

    unsigned signature = static_cast<unsigned>(n);
    for (int node = 1; node <= n; ++node) {
        signature = signature * 131u + static_cast<unsigned>(hld.getParent(node));
    }
    if (fittedCount_ != static_cast<int>(signature)) {
        fittedCount_ = static_cast<int>(signature);
        view_->requestFit();
    }
}
