#include "ZoomView.h"

#include <QResizeEvent>
#include <QShowEvent>
#include <QTimer>
#include <QWheelEvent>

ZoomView::ZoomView(QWidget* parent) : QGraphicsView(parent) {
    setRenderHint(QPainter::Antialiasing, true);
    setRenderHint(QPainter::TextAntialiasing, true);
    // Wheel zoom stays under the cursor. Resizing and fitting use the center.
    // AnchorUnderMouse during fitInView throws the drawing off the canvas when
    // the cursor is over a dialog or the sidebar, which is what happens right
    // after Create New Network.
    setTransformationAnchor(QGraphicsView::AnchorViewCenter);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
    setAlignment(Qt::AlignCenter);
    setDragMode(QGraphicsView::NoDrag);
    setBackgroundBrush(QColor("#0b1220"));
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setMinimumSize(240, 240);
}

void ZoomView::requestFit() {
    needsFit_ = true;
    tryFit();
    QTimer::singleShot(0, this, [this]() { tryFit(); });
}

void ZoomView::fitNow() {
    needsFit_ = true;
    if (!tryFit()) {
        QTimer::singleShot(0, this, [this]() { tryFit(); });
    }
}

bool ZoomView::tryFit() {
    if (!needsFit_ || scene() == nullptr) {
        return false;
    }
    // A hidden or not-yet-laid-out view reports a tiny viewport. Fitting then
    // scales the drawing down to a speck, and it stays that way after the
    // page grows. Wait until the widget has a real size.
    if (viewport()->width() < 80 || viewport()->height() < 80) {
        return false;
    }
    QRectF bounds = scene()->itemsBoundingRect();
    if (!bounds.isValid() || bounds.width() < 1.0 || bounds.height() < 1.0) {
        return false;
    }
    bounds.adjust(-48, -48, 48, 48);
    resetTransform();
    fitInView(bounds, Qt::KeepAspectRatio);
    centerOn(bounds.center());
    needsFit_ = false;
    return true;
}

void ZoomView::wheelEvent(QWheelEvent* event) {
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    const double factor = event->angleDelta().y() > 0 ? 1.12 : 1.0 / 1.12;
    scale(factor, factor);
    setTransformationAnchor(QGraphicsView::AnchorViewCenter);
    event->accept();
}

void ZoomView::resizeEvent(QResizeEvent* event) {
    QGraphicsView::resizeEvent(event);
    if (needsFit_) {
        tryFit();
    }
}

void ZoomView::showEvent(QShowEvent* event) {
    QGraphicsView::showEvent(event);
    if (needsFit_) {
        QTimer::singleShot(0, this, [this]() { tryFit(); });
    }
}
