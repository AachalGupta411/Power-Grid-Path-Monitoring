#pragma once

#include <QWidget>

class GridSession;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QTableWidget;

class OperationsPage : public QWidget {
    Q_OBJECT

public:
    explicit OperationsPage(GridSession* session, QWidget* parent = nullptr);

private:
    void refreshHistory();
    void updateStation();
    void calculatePath();
    void showSuccess(const QString& title, const QString& details);
    void showError(const QString& message);

    GridSession* session_ = nullptr;
    QLineEdit* updateNode_ = nullptr;
    QLineEdit* updateLoad_ = nullptr;
    QLineEdit* queryFrom_ = nullptr;
    QLineEdit* queryTo_ = nullptr;
    QLabel* resultTitle_ = nullptr;
    QPlainTextEdit* resultDetails_ = nullptr;
    QTableWidget* history_ = nullptr;
    int lastHistoryRows_ = 0;
};
