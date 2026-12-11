#include "Icons.h"

#include <QPainter>
#include <QPixmap>

namespace {

QIcon paintIcon(const QColor& ink, void (*draw)(QPainter&)) {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(ink, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    draw(painter);
    return QIcon(pixmap);
}

void drawDashboard(QPainter& painter) {
    painter.drawRoundedRect(QRectF(5, 5, 9, 9), 2, 2);
    painter.drawRoundedRect(QRectF(18, 5, 9, 9), 2, 2);
    painter.drawRoundedRect(QRectF(5, 18, 9, 9), 2, 2);
    painter.drawRoundedRect(QRectF(18, 18, 9, 9), 2, 2);
}

void drawGrid(QPainter& painter) {
    painter.setBrush(QColor("#93c5fd"));
    painter.drawEllipse(QPointF(16, 7), 3.2, 3.2);
    painter.drawEllipse(QPointF(7, 22), 3.2, 3.2);
    painter.drawEllipse(QPointF(25, 22), 3.2, 3.2);
    painter.setBrush(Qt::NoBrush);
    painter.drawLine(QPointF(16, 10), QPointF(8, 19));
    painter.drawLine(QPointF(16, 10), QPointF(24, 19));
}

void drawHld(QPainter& painter) {
    painter.setPen(QPen(QColor("#4ade80"), 2.4, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(8, 24), QPointF(16, 16));
    painter.drawLine(QPointF(16, 16), QPointF(24, 8));
    painter.setPen(QPen(QColor("#fb923c"), 2.2, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(16, 16), QPointF(26, 22));
}

void drawSegment(QPainter& painter) {
    painter.drawLine(QPointF(16, 6), QPointF(8, 16));
    painter.drawLine(QPointF(16, 6), QPointF(24, 16));
    painter.drawLine(QPointF(8, 16), QPointF(5, 26));
    painter.drawLine(QPointF(8, 16), QPointF(12, 26));
    painter.drawLine(QPointF(24, 16), QPointF(20, 26));
    painter.drawLine(QPointF(24, 16), QPointF(27, 26));
    painter.setBrush(QColor("#93c5fd"));
    painter.drawEllipse(QPointF(16, 6), 2.2, 2.2);
    painter.drawEllipse(QPointF(8, 16), 2.2, 2.2);
    painter.drawEllipse(QPointF(24, 16), 2.2, 2.2);
}

void drawOperations(QPainter& painter) {
    painter.drawRoundedRect(QRectF(6, 8, 20, 4), 1, 1);
    painter.drawRoundedRect(QRectF(6, 15, 14, 4), 1, 1);
    painter.drawRoundedRect(QRectF(6, 22, 18, 4), 1, 1);
}

void drawTests(QPainter& painter) {
    painter.drawRoundedRect(QRectF(6, 6, 20, 20), 4, 4);
    painter.drawLine(QPointF(11, 16), QPointF(15, 20));
    painter.drawLine(QPointF(15, 20), QPointF(22, 12));
}

void drawInfo(QPainter& painter) {
    painter.drawEllipse(QRectF(6, 6, 20, 20));
    painter.drawLine(QPointF(16, 14), QPointF(16, 22));
    painter.setBrush(QColor("#e2e8f0"));
    painter.drawEllipse(QPointF(16, 11), 1.3, 1.3);
}

}  // namespace

namespace Icons {

QIcon dashboard() { return paintIcon(QColor("#e2e8f0"), drawDashboard); }
QIcon grid() { return paintIcon(QColor("#e2e8f0"), drawGrid); }
QIcon hld() { return paintIcon(QColor("#e2e8f0"), drawHld); }
QIcon segment() { return paintIcon(QColor("#e2e8f0"), drawSegment); }
QIcon operations() { return paintIcon(QColor("#e2e8f0"), drawOperations); }
QIcon tests() { return paintIcon(QColor("#e2e8f0"), drawTests); }
QIcon info() { return paintIcon(QColor("#e2e8f0"), drawInfo); }

QIcon app() {
    QPixmap pixmap(64, 64);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#1d4ed8"));
    painter.drawRoundedRect(QRectF(0, 0, 64, 64), 14, 14);
    painter.setPen(QPen(QColor("#4ade80"), 4, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(18, 46), QPointF(32, 28));
    painter.drawLine(QPointF(32, 28), QPointF(46, 18));
    painter.setPen(QPen(QColor("#fb923c"), 4, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(32, 28), QPointF(48, 40));
    return QIcon(pixmap);
}

}  // namespace Icons
