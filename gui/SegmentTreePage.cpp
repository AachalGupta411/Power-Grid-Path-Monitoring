#include "SegmentTreePage.h"

#include "GridSession.h"
#include "TraceFormat.h"
#include "ZoomView.h"

#include <QFrame>
#include <QGraphicsItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSimpleTextItem>
#include <QGraphicsTextItem>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QStyleOptionGraphicsItem>
#include <QVBoxLayout>

#include <algorithm>
#include <unordered_set>

namespace {

enum class NodeMark { Normal, UpdatedAncestor, UpdatedLeaf, Queried };

class SegNodeItem : public QGraphicsItem {
public:
    SegNodeItem(long long sum, int left, int right, NodeMark mark) : sum_(sum), left_(left), right_(right), mark_(mark) {}

    QRectF boundingRect() const override { return QRectF(-46, -30, 92, 60); }

    void paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override {
        painter->setRenderHint(QPainter::Antialiasing, true);
        QColor fill("#152033");
        QColor border("#334155");
        QColor text("#f8fafc");
        if (mark_ == NodeMark::Queried) {
            fill = QColor("#7f1d1d");
            border = QColor("#ef4444");
        } else if (mark_ == NodeMark::UpdatedLeaf) {
            fill = QColor("#facc15");
            border = QColor("#fde047");
            text = QColor("#1f2937");
        } else if (mark_ == NodeMark::UpdatedAncestor) {
            fill = QColor("#3f3410");
            border = QColor("#facc15");
        }
        painter->setBrush(fill);
        painter->setPen(QPen(border, 1.6));
        painter->drawRoundedRect(QRectF(-42, -26, 84, 52), 8, 8);

        QFont sumFont = painter->font();
        sumFont.setBold(true);
        sumFont.setPixelSize(13);
        painter->setFont(sumFont);
        painter->setPen(text);
        painter->drawText(QRectF(-40, -22, 80, 22), Qt::AlignCenter, QString::number(sum_));

        QFont rangeFont = painter->font();
        rangeFont.setBold(false);
        rangeFont.setPixelSize(10);
        painter->setFont(rangeFont);
        painter->setPen(mark_ == NodeMark::UpdatedLeaf ? QColor("#374151") : QColor("#94a3b8"));
        painter->drawText(QRectF(-40, 0, 80, 18), Qt::AlignCenter, QString("[%1, %2]").arg(left_).arg(right_));
    }

private:
    long long sum_ = 0;
    int left_ = 0;
    int right_ = 0;
    NodeMark mark_ = NodeMark::Normal;
};

}  // namespace

SegmentTreePage::SegmentTreePage(GridSession* session, QWidget* parent) : QWidget(parent), session_(session) {
    setObjectName(QStringLiteral("page"));
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(12);

    auto* title = new QLabel(QStringLiteral("Segment Tree"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    auto* subtitle = new QLabel(
        QStringLiteral("Each box stores the sum of a range in the flattened load array. "
                       "Yellow marks the leaf and ancestors touched by the latest update. "
                       "Red marks the canonical nodes used by the latest path query. Wheel to zoom, scroll to move."),
        this);
    subtitle->setObjectName(QStringLiteral("pageSubtitle"));
    subtitle->setWordWrap(true);
    layout->addWidget(title);
    layout->addWidget(subtitle);

    auto* fitButton = new QPushButton(QStringLiteral("Fit to view"), this);
    fitButton->setObjectName(QStringLiteral("secondary"));
    fitButton->setCursor(Qt::PointingHandCursor);
    auto* fitRow = new QHBoxLayout;
    fitRow->addWidget(fitButton);
    fitRow->addStretch();
    layout->addLayout(fitRow);

    scene_ = new QGraphicsScene(this);
    view_ = new ZoomView(this);
    view_->setScene(scene_);

    report_ = new QPlainTextEdit(this);
    report_->setReadOnly(true);
    report_->setMinimumWidth(340);
    QFont mono(QStringLiteral("Menlo"));
    mono.setStyleHint(QFont::Monospace);
    mono.setPointSize(11);
    report_->setFont(mono);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(view_);
    splitter->addWidget(report_);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    layout->addWidget(splitter, 1);

    connect(session_, &GridSession::changed, this, [this]() { refresh(); });
    connect(fitButton, &QPushButton::clicked, this, [this]() { view_->fitNow(); });
    refresh();
}

void SegmentTreePage::refresh() {
    scene_->clear();
    const PowerGrid& grid = session_->grid();
    if (!grid.hasNetwork()) {
        auto* empty = scene_->addText(QStringLiteral("No network loaded."));
        empty->setDefaultTextColor(QColor("#94a3b8"));
        report_->setPlainText(QStringLiteral("Load a network to build the segment tree."));
        if (fittedCount_ != 0) {
            fittedCount_ = 0;
            view_->requestFit();
        }
        return;
    }

    const SegmentTree& tree = grid.decomposition().segmentTree();
    const std::vector<SegmentTree::NodeView> views = tree.snapshot();
    const HeavyLightDecomposition& hld = grid.decomposition();

    std::unordered_set<int> queried;
    std::unordered_set<int> updated;
    int updatedLeaf = -1;
    std::unordered_set<int> queriedPositions;
    int updatedPosition = -1;
    if (grid.highlightMode() == HighlightMode::Query && grid.lastQuery().valid) {
        for (const ChainSegment& segment : grid.lastQuery().segments) {
            for (const SegmentTree::CoverNode& cover : segment.cover) {
                queried.insert(cover.index);
            }
            for (int position = segment.leftPos; position <= segment.rightPos; ++position) {
                queriedPositions.insert(position);
            }
        }
        report_->setPlainText(formatQueryReport(grid));
    } else if (grid.highlightMode() == HighlightMode::Update && grid.lastUpdate().valid) {
        for (int index : grid.lastUpdate().affectedTreeNodes) {
            updated.insert(index);
        }
        if (!grid.lastUpdate().affectedTreeNodes.empty()) {
            updatedLeaf = grid.lastUpdate().affectedTreeNodes.back();
        }
        updatedPosition = grid.lastUpdate().position;
        report_->setPlainText(formatUpdateReport(grid));
    } else {
        report_->setPlainText(QStringLiteral("The segment tree is built from the flattened loads.\n"
                                             "Update a station or calculate a path to highlight the nodes that change."));
    }

    struct Place {
        double x = 0;
        double y = 0;
    };
    std::vector<std::pair<int, Place>> places;
    places.reserve(views.size());
    int maxDepth = 0;
    auto locate = [&](const SegmentTree::NodeView& view) {
        int depth = 0;
        int index = view.index;
        while (index > 1) {
            index /= 2;
            ++depth;
        }
        maxDepth = std::max(maxDepth, depth);
        Place place;
        place.x = (view.rangeL + view.rangeR) / 2.0 * 100.0;
        place.y = depth * 110.0;
        return place;
    };
    for (const SegmentTree::NodeView& view : views) {
        places.push_back({view.index, locate(view)});
    }
    auto at = [&](int index) {
        for (const auto& entry : places) {
            if (entry.first == index) {
                return entry.second;
            }
        }
        return Place{};
    };

    for (const SegmentTree::NodeView& view : views) {
        if (view.leaf) {
            continue;
        }
        const Place parent = at(view.index);
        const Place left = at(view.leftChild);
        const Place right = at(view.rightChild);
        scene_->addLine(QLineF(parent.x, parent.y + 26, left.x, left.y - 26), QPen(QColor("#334155"), 1.4));
        scene_->addLine(QLineF(parent.x, parent.y + 26, right.x, right.y - 26), QPen(QColor("#334155"), 1.4));
    }

    for (const SegmentTree::NodeView& view : views) {
        NodeMark mark = NodeMark::Normal;
        if (queried.count(view.index) != 0) {
            mark = NodeMark::Queried;
        } else if (view.index == updatedLeaf) {
            mark = NodeMark::UpdatedLeaf;
        } else if (updated.count(view.index) != 0) {
            mark = NodeMark::UpdatedAncestor;
        }
        auto* item = new SegNodeItem(view.sum, view.rangeL, view.rangeR, mark);
        const Place place = at(view.index);
        item->setPos(place.x, place.y);
        item->setZValue(1);
        scene_->addItem(item);
    }

    const double arrayY = (maxDepth + 1) * 110.0 + 24.0;
    auto* arrayLabel = scene_->addSimpleText(QStringLiteral("Flattened array  ·  station id and load"));
    arrayLabel->setBrush(QColor("#94a3b8"));
    arrayLabel->setPos(24, arrayY - 4);

    QFont arrayFont(QStringLiteral("Menlo"));
    arrayFont.setStyleHint(QFont::Monospace);
    arrayFont.setPixelSize(11);
    for (int position = 1; position <= hld.nodeCount(); ++position) {
        const double x = position * 100.0;
        QColor fill("#0f172a");
        QColor border("#334155");
        QColor ink("#f8fafc");
        if (queriedPositions.count(position) != 0) {
            fill = QColor("#7f1d1d");
            border = QColor("#ef4444");
        }
        if (position == updatedPosition) {
            fill = QColor("#facc15");
            border = QColor("#fde047");
            ink = QColor("#1f2937");
        }
        scene_->addRect(QRectF(x - 32, arrayY + 28, 64, 40), QPen(border, 1.4), QBrush(fill));
        auto* text = scene_->addSimpleText(QString("%1\n%2").arg(hld.getNodeAtPosition(position)).arg(hld.getBaseValue(position)));
        text->setFont(arrayFont);
        text->setBrush(ink);
        const QRectF textBounds = text->boundingRect();
        text->setPos(x - textBounds.width() / 2.0, arrayY + 28 + (40 - textBounds.height()) / 2.0);
        text->setZValue(2);
    }

    scene_->setSceneRect(scene_->itemsBoundingRect().adjusted(-30, -30, 40, 40));
    unsigned signature = static_cast<unsigned>(hld.nodeCount());
    for (int node = 1; node <= hld.nodeCount(); ++node) {
        signature = signature * 131u + static_cast<unsigned>(hld.getParent(node));
    }
    if (fittedCount_ != static_cast<int>(signature)) {
        fittedCount_ = static_cast<int>(signature);
        view_->requestFit();
    }
}
