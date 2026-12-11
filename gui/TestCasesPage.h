#pragma once

#include "SampleCases.h"

#include <QWidget>

#include <vector>

class GridSession;
class QLabel;

class TestCasesPage : public QWidget {
    Q_OBJECT

public:
    explicit TestCasesPage(GridSession* session, QWidget* parent = nullptr);

signals:
    void requestPage(int index);

private:
    struct CaseCard {
        SampleCase sample;
        QLabel* result = nullptr;
    };

    void runOne(int index, bool loadIntoWorkspace);
    void runAll();
    void showResult(QLabel* label, const CaseResult& result);

    GridSession* session_ = nullptr;
    QLabel* summary_ = nullptr;
    std::vector<CaseCard> cards_;
};
