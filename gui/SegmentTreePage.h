#pragma once

#include <QWidget>

class GridSession;
class QGraphicsScene;
class QPlainTextEdit;
class ZoomView;

class SegmentTreePage : public QWidget {
    Q_OBJECT

public:
    explicit SegmentTreePage(GridSession* session, QWidget* parent = nullptr);

private:
    void refresh();

    GridSession* session_ = nullptr;
    QGraphicsScene* scene_ = nullptr;
    ZoomView* view_ = nullptr;
    QPlainTextEdit* report_ = nullptr;
    int fittedCount_ = -2;
};
