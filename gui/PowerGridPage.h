#pragma once

#include <QWidget>

class GridSession;
class QGraphicsScene;
class QLabel;
class ZoomView;

class PowerGridPage : public QWidget {
    Q_OBJECT

public:
    explicit PowerGridPage(GridSession* session, QWidget* parent = nullptr);

private:
    void refresh();
    void updateDetails();
    void onSelectionChanged();

    GridSession* session_ = nullptr;
    QGraphicsScene* scene_ = nullptr;
    ZoomView* view_ = nullptr;
    QLabel* details_ = nullptr;
    QLabel* pathLabel_ = nullptr;
    int selectedId_ = 0;
    int fittedCount_ = -2;
    bool rebuilding_ = false;
};
