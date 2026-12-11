#pragma once

#include <QWidget>

class GridSession;
class QLabel;

class DashboardPage : public QWidget {
    Q_OBJECT

public:
    explicit DashboardPage(GridSession* session, QWidget* parent = nullptr);

signals:
    void requestPage(int index);

private:
    void refresh();
    void loadSample();
    void createNetwork();
    void resetNetwork();
    void setAction(const QString& text, bool ok);

    GridSession* session_ = nullptr;
    QLabel* stationsValue_ = nullptr;
    QLabel* connectionsValue_ = nullptr;
    QLabel* chainsValue_ = nullptr;
    QLabel* operationsValue_ = nullptr;
    QLabel* queryValue_ = nullptr;
    QLabel* queryHint_ = nullptr;
    QLabel* statusLine_ = nullptr;
    QLabel* actionLine_ = nullptr;
};
