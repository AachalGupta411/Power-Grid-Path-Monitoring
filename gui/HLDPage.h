#pragma once

#include <QWidget>

class GridSession;
class QLabel;
class QPlainTextEdit;
class QTableWidget;
class QVBoxLayout;

class HLDPage : public QWidget {
    Q_OBJECT

public:
    explicit HLDPage(GridSession* session, QWidget* parent = nullptr);

private:
    void refresh();
    void clearChainLayout();

    GridSession* session_ = nullptr;
    QVBoxLayout* chainLayout_ = nullptr;
    QPlainTextEdit* flatView_ = nullptr;
    QTableWidget* table_ = nullptr;
    QLabel* summary_ = nullptr;
};
