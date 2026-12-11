#include "MainWindow.h"

#include <QApplication>
#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QPolygonF>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>

#include <iostream>
#include <string>

namespace {

int g_failed = 0;

void expect(bool condition, const std::string& message) {
    if (condition) {
        return;
    }
    std::cerr << "FAIL " << message << "\n";
    ++g_failed;
}

QPushButton* button(QWidget* root, const QString& text) {
    const auto buttons = root->findChildren<QPushButton*>();
    for (QPushButton* candidate : buttons) {
        if (candidate->text() == text) {
            return candidate;
        }
    }
    return nullptr;
}

QLineEdit* field(QWidget* root, const QString& placeholder) {
    const auto edits = root->findChildren<QLineEdit*>();
    for (QLineEdit* candidate : edits) {
        if (candidate->placeholderText() == placeholder) {
            return candidate;
        }
    }
    return nullptr;
}

QString cardValue(QWidget* root, const QString& title) {
    const auto labels = root->findChildren<QLabel*>();
    for (QLabel* label : labels) {
        if (label->text() != title) {
            continue;
        }
        QWidget* card = label->parentWidget();
        if (card == nullptr) {
            continue;
        }
        const auto values = card->findChildren<QLabel*>(QStringLiteral("cardValue"));
        if (!values.isEmpty()) {
            return values.first()->text();
        }
    }
    return {};
}

QTableWidget* hldTable(QWidget* root) {
    const auto tables = root->findChildren<QTableWidget*>();
    for (QTableWidget* table : tables) {
        QTableWidgetItem* header = table->horizontalHeaderItem(4);
        if (header != nullptr && header->text() == QStringLiteral("Heavy Child")) {
            return table;
        }
    }
    return nullptr;
}

bool drawingFits(QGraphicsView* view) {
    if (view == nullptr || view->scene() == nullptr || view->viewport() == nullptr) {
        return false;
    }
    const QRectF sceneBounds = view->scene()->itemsBoundingRect();
    const QRect viewport = view->viewport()->rect();
    if (sceneBounds.width() < 1.0 || viewport.width() < 80 || viewport.height() < 80) {
        return false;
    }
    const QRectF shown = view->mapFromScene(sceneBounds).boundingRect();
    const QRectF overlap = shown.intersected(QRectF(viewport));
    return overlap.width() > viewport.width() * 0.45 && overlap.height() > viewport.height() * 0.35;
}

bool plainTextContains(QWidget* root, const QString& needle) {
    const auto edits = root->findChildren<QPlainTextEdit*>();
    for (QPlainTextEdit* edit : edits) {
        if (edit->toPlainText().contains(needle)) {
            return true;
        }
    }
    return false;
}

}  // namespace

int main(int argc, char** argv) {
    qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
    QApplication app(argc, argv);
    MainWindow window;
    window.resize(1440, 900);
    window.show();
    app.processEvents();

    expect(cardValue(&window, QStringLiteral("TOTAL POWER STATIONS")) == QStringLiteral("7"),
           "sample network should show 7 stations");
    expect(cardValue(&window, QStringLiteral("TOTAL CONNECTIONS")) == QStringLiteral("6"),
           "sample network should show 6 connections");
    expect(cardValue(&window, QStringLiteral("HEAVY CHAINS")) == QStringLiteral("4"),
           "sample network should show 4 heavy chains");
    expect(cardValue(&window, QStringLiteral("TOTAL OPERATIONS")) == QStringLiteral("0"),
           "a freshly loaded sample has no operations yet");

    auto* navigation = window.findChild<QListWidget*>();
    expect(navigation != nullptr, "sidebar list exists");
    if (navigation == nullptr) {
        return 1;
    }

    navigation->setCurrentRow(2);
    app.processEvents();
    QTableWidget* table = hldTable(&window);
    expect(table != nullptr && table->rowCount() == 7, "HLD table lists all 7 stations");
    if (table != nullptr && table->rowCount() == 7) {
        expect(table->item(0, 4)->text() == QStringLiteral("2"), "station 1 heavy child is 2");
        expect(table->item(1, 4)->text() == QStringLiteral("4"), "station 2 heavy child is 4");
        expect(table->item(2, 4)->text() == QStringLiteral("6"), "station 3 heavy child is 6");
        expect(table->item(3, 6)->text() == QStringLiteral("3"), "station 4 flattened position is 3");
        expect(table->item(6, 6)->text() == QStringLiteral("7"), "station 7 flattened position is 7");
        expect(table->item(0, 1)->text() == QStringLiteral("—"), "root parent is blank");
    }
    expect(plainTextContains(&window, QStringLiteral("1, 2, 4, 5, 3, 6, 7")),
           "flattened node order is shown");

    navigation->setCurrentRow(4);
    app.processEvents();
    QLineEdit* from = field(&window, QStringLiteral("Starting station"));
    QLineEdit* to = field(&window, QStringLiteral("Destination station"));
    QPushButton* calculate = button(&window, QStringLiteral("CALCULATE PATH LOAD"));
    expect(from && to && calculate, "path query controls exist");
    if (from && to && calculate) {
        from->setText(QStringLiteral("4"));
        to->setText(QStringLiteral("7"));
        calculate->click();
        app.processEvents();
    }
    auto* result = window.findChild<QLabel*>(QStringLiteral("resultTitle"));
    expect(result != nullptr && result->text() == QStringLiteral("Total load from Station 4 to Station 7 = 17"),
           "first path query returns 17 from the backend");
    expect(plainTextContains(&window, QStringLiteral("Segment-tree range sum: 7")),
           "query report includes a real segment-tree range");

    QLineEdit* station = field(&window, QStringLiteral("Station ID"));
    QLineEdit* load = field(&window, QStringLiteral("New load"));
    QPushButton* update = button(&window, QStringLiteral("UPDATE LOAD"));
    expect(station && load && update, "update controls exist");
    if (station && load && update) {
        station->setText(QStringLiteral("3"));
        load->setText(QStringLiteral("10"));
        update->click();
        app.processEvents();
    }
    expect(result != nullptr && result->text().contains(QStringLiteral("updated to 10")),
           "update reports the new load");
    if (table != nullptr) {
        expect(table->item(2, 7)->text() == QStringLiteral("10"), "HLD table shows the updated load");
    }
    expect(plainTextContains(&window, QStringLiteral("1, 2, 4, 5, 10, 6, 7")),
           "flattened loads change only at station 3's position");

    if (from && to && calculate) {
        from->setText(QStringLiteral("4"));
        to->setText(QStringLiteral("7"));
        calculate->click();
        app.processEvents();
    }
    expect(result != nullptr && result->text() == QStringLiteral("Total load from Station 4 to Station 7 = 24"),
           "path query after the update returns 24");

    if (station && load && update) {
        station->setText(QStringLiteral("99"));
        load->setText(QStringLiteral("1"));
        update->click();
        app.processEvents();
    }
    expect(result != nullptr && result->text().contains(QStringLiteral("not applied")),
           "an invalid station is rejected");
    expect(cardValue(&window, QStringLiteral("TOTAL OPERATIONS")) == QStringLiteral("3"),
           "a rejected update is not counted");

    navigation->setCurrentRow(1);
    app.processEvents();
    int stationItems = 0;
    const auto views = window.findChildren<QGraphicsView*>();
    for (QGraphicsView* view : views) {
        if (view->scene() == nullptr) {
            continue;
        }
        const auto items = view->scene()->items();
        for (QGraphicsItem* item : items) {
            if (item->type() == QGraphicsItem::UserType + 1) {
                ++stationItems;
            }
        }
    }
    expect(stationItems == 7, "power grid draws all 7 stations");

    navigation->setCurrentRow(3);
    app.processEvents();
    QPushButton* fitSegment = nullptr;
    const auto fitButtons = window.findChildren<QPushButton*>();
    for (QPushButton* candidate : fitButtons) {
        if (candidate->text() == QStringLiteral("Fit to view") && candidate->isVisible()) {
            fitSegment = candidate;
        }
    }
    expect(fitSegment != nullptr, "segment tree page has a Fit to view button");
    if (fitSegment != nullptr) {
        fitSegment->click();
        app.processEvents();
    }
    bool segmentFits = false;
    for (QGraphicsView* view : window.findChildren<QGraphicsView*>()) {
        if (view->isVisible() && drawingFits(view)) {
            segmentFits = true;
        }
    }
    expect(segmentFits, "segment tree drawing fits inside the page after a network is shown");
    expect(plainTextContains(&window, QStringLiteral("Total load from Station 4 to Station 7 = 24")),
           "segment tree page explains the latest query");
    int segmentNodes = 0;
    for (QGraphicsView* view : window.findChildren<QGraphicsView*>()) {
        if (view->scene() != nullptr) {
            segmentNodes += view->scene()->items().size();
        }
    }
    expect(segmentNodes > 20, "segment tree and grid scenes both contain drawn items");

    navigation->setCurrentRow(5);
    app.processEvents();
    QPushButton* runAll = button(&window, QStringLiteral("Run all test cases"));
    expect(runAll != nullptr, "run-all button exists");
    if (runAll != nullptr) {
        runAll->click();
        app.processEvents();
    }
    bool allPassed = false;
    const auto labels = window.findChildren<QLabel*>();
    for (QLabel* label : labels) {
        if (label->text().contains(QStringLiteral("3 of 3 test cases passed"))) {
            allPassed = true;
        }
    }
    expect(allPassed, "all three built-in cases pass from the test page");

    QPushButton* loadCase = button(&window, QStringLiteral("Load and visualize"));
    expect(loadCase != nullptr, "load-and-visualize button exists");
    if (loadCase != nullptr) {
        loadCase->click();
        app.processEvents();
    }
    expect(cardValue(&window, QStringLiteral("CURRENT QUERY RESULT")) == QStringLiteral("24"),
           "loading case 1 leaves the last HLD query result on the dashboard");
    expect(navigation->currentRow() == 1, "visualizing a case opens the power grid");

    if (g_failed == 0) {
        std::cout << "GUI smoke test passed\n";
        return 0;
    }
    std::cout << "GUI smoke failures: " << g_failed << "\n";
    return 1;
}
