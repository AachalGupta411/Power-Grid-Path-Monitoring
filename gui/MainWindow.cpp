#include "MainWindow.h"

#include "AlgorithmPage.h"
#include "DashboardPage.h"
#include "GridSession.h"
#include "HLDPage.h"
#include "Icons.h"
#include "OperationsPage.h"
#include "PowerGridPage.h"
#include "SegmentTreePage.h"
#include "TestCasesPage.h"
#include "Theme.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    qApp->setStyleSheet(Theme::styleSheet());
    setWindowTitle(QStringLiteral("Power Grid Path Monitoring"));
    setWindowIcon(Icons::app());
    resize(1440, 900);
    setMinimumSize(1100, 700);

    session_ = new GridSession(this);

    auto* header = new QWidget;
    header->setObjectName(QStringLiteral("header"));
    header->setFixedHeight(78);
    auto* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(22, 12, 22, 12);
    headerLayout->setSpacing(14);
    auto* accent = new QWidget;
    accent->setObjectName(QStringLiteral("accent"));
    accent->setFixedWidth(4);
    auto* titles = new QVBoxLayout;
    titles->setSpacing(2);
    auto* title = new QLabel(QStringLiteral("POWER GRID PATH MONITORING"));
    title->setObjectName(QStringLiteral("appTitle"));
    auto* subtitle = new QLabel(QStringLiteral("Heavy-Light Decomposition + Segment Tree"));
    subtitle->setObjectName(QStringLiteral("appSubtitle"));
    titles->addWidget(title);
    titles->addWidget(subtitle);
    headerLayout->addWidget(accent);
    headerLayout->addLayout(titles);
    headerLayout->addStretch();

    navigation_ = new QListWidget;
    navigation_->setFixedWidth(248);
    navigation_->setIconSize(QSize(18, 18));
    navigation_->setSpacing(2);
    navigation_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    const QList<QPair<QString, QIcon>> entries = {
        {QStringLiteral("Dashboard"), Icons::dashboard()},
        {QStringLiteral("Power Grid"), Icons::grid()},
        {QStringLiteral("HLD Visualization"), Icons::hld()},
        {QStringLiteral("Segment Tree"), Icons::segment()},
        {QStringLiteral("Operations"), Icons::operations()},
        {QStringLiteral("Test Cases"), Icons::tests()},
        {QStringLiteral("Algorithm Information"), Icons::info()},
    };
    for (const auto& entry : entries) {
        auto* item = new QListWidgetItem(entry.second, entry.first);
        item->setSizeHint(QSize(220, 42));
        navigation_->addItem(item);
    }

    auto* sidebar = new QWidget;
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(248);
    auto* sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(0, 16, 0, 12);
    sidebarLayout->setSpacing(8);
    auto* navLabel = new QLabel(QStringLiteral("  NAVIGATION"));
    navLabel->setObjectName(QStringLiteral("navLabel"));
    sidebarLayout->addWidget(navLabel);
    sidebarLayout->addWidget(navigation_, 1);

    pages_ = new QStackedWidget;
    auto* dashboard = new DashboardPage(session_);
    auto* tests = new TestCasesPage(session_);
    pages_->addWidget(dashboard);
    pages_->addWidget(new PowerGridPage(session_));
    pages_->addWidget(new HLDPage(session_));
    pages_->addWidget(new SegmentTreePage(session_));
    pages_->addWidget(new OperationsPage(session_));
    pages_->addWidget(tests);
    pages_->addWidget(new AlgorithmPage);

    connect(navigation_, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row >= 0 && row < pages_->count()) {
            pages_->setCurrentIndex(row);
        }
    });
    connect(dashboard, &DashboardPage::requestPage, this, &MainWindow::showPage);
    connect(tests, &TestCasesPage::requestPage, this, &MainWindow::showPage);
    connect(session_, &GridSession::changed, this, [this]() {
        const PowerGrid& grid = session_->grid();
        if (!grid.hasNetwork()) {
            statusBar()->showMessage(QStringLiteral("No network loaded"));
            return;
        }
        statusBar()->showMessage(QString("%1 stations · %2 connections · %3 heavy chains")
                                     .arg(grid.nodeCount())
                                     .arg(grid.edgeCount())
                                     .arg(grid.heavyChainCount()));
    });

    auto* body = new QWidget;
    auto* bodyLayout = new QHBoxLayout(body);
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(0);
    bodyLayout->addWidget(sidebar);
    bodyLayout->addWidget(pages_, 1);

    auto* root = new QWidget;
    auto* rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);
    rootLayout->addWidget(header);
    rootLayout->addWidget(body, 1);
    setCentralWidget(root);

    navigation_->setCurrentRow(0);
    QString error;
    session_->loadSample(error);
    if (!error.isEmpty() && !session_->grid().hasNetwork()) {
        statusBar()->showMessage(error);
    }
}

void MainWindow::showPage(int index) {
    if (index < 0 || index >= navigation_->count()) {
        return;
    }
    navigation_->setCurrentRow(index);
}
