#include "TestCasesPage.h"

#include "GridSession.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QStyle>
#include <QVBoxLayout>

namespace {

QString stepReport(const CaseResult& result) {
    if (!result.built) {
        return QString("FAIL\nCould not build the network: %1").arg(QString::fromStdString(result.buildError));
    }
    QString text = result.passed ? QStringLiteral("PASS\n") : QStringLiteral("FAIL\n");
    for (const StepResult& step : result.steps) {
        if (step.isQuery) {
            text += QString("%1  expected %2  actual %3  %4\n")
                        .arg(QString::fromStdString(step.description), -12)
                        .arg(step.expected)
                        .arg(step.actual)
                        .arg(step.passed ? QStringLiteral("PASS") : QStringLiteral("FAIL"));
        } else {
            text += QString("%1  %2\n")
                        .arg(QString::fromStdString(step.description), -12)
                        .arg(step.passed ? QStringLiteral("applied  PASS") : QStringLiteral("FAIL"));
        }
        if (!step.error.empty()) {
            text += QString("  %1\n").arg(QString::fromStdString(step.error));
        }
    }
    return text.trimmed();
}

}  // namespace

TestCasesPage::TestCasesPage(GridSession* session, QWidget* parent) : QWidget(parent), session_(session) {
    setObjectName(QStringLiteral("page"));
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto* content = new QWidget;
    content->setObjectName(QStringLiteral("content"));
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(14);

    auto* title = new QLabel(QStringLiteral("Test Cases"), content);
    title->setObjectName(QStringLiteral("pageTitle"));
    auto* subtitle = new QLabel(
        QStringLiteral("Each case builds a real PowerGrid and checks the path sums returned by Heavy-Light Decomposition. "
                       "Load & visualize also applies the operations to the open network so the tree, chains, and segment tree update."),
        content);
    subtitle->setObjectName(QStringLiteral("pageSubtitle"));
    subtitle->setWordWrap(true);
    layout->addWidget(title);
    layout->addWidget(subtitle);

    auto* topRow = new QHBoxLayout;
    auto* runAllButton = new QPushButton(QStringLiteral("Run all test cases"), content);
    runAllButton->setCursor(Qt::PointingHandCursor);
    summary_ = new QLabel(QStringLiteral("Not run yet."), content);
    summary_->setObjectName(QStringLiteral("bannerInfo"));
    topRow->addWidget(runAllButton);
    topRow->addWidget(summary_, 1);
    layout->addLayout(topRow);

    const std::vector<SampleCase> cases = builtInCases();
    for (const SampleCase& sample : cases) {
        auto* card = new QFrame(content);
        card->setObjectName(QStringLiteral("card"));
        auto* cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(18, 16, 18, 16);
        cardLayout->setSpacing(8);
        auto* heading = new QLabel(QString::fromStdString(sample.title), card);
        heading->setObjectName(QStringLiteral("cardValue"));
        heading->setStyleSheet(QStringLiteral("font-size: 16px;"));
        auto* body = new QLabel(QString::fromStdString(sample.description), card);
        body->setWordWrap(true);
        QString script;
        script += QString("Stations: %1\nLoads:").arg(sample.nodeCount);
        for (int i = 1; i <= sample.nodeCount; ++i) {
            script += QString(" %1").arg(sample.loads[static_cast<std::size_t>(i)]);
        }
        script += QStringLiteral("\nConnections:");
        if (sample.edges.empty()) {
            script += QStringLiteral(" none");
        }
        for (const auto& edge : sample.edges) {
            script += QString("\n%1 - %2").arg(edge.first).arg(edge.second);
        }
        script += QStringLiteral("\nExpected queries:");
        for (const GridOp& op : sample.operations) {
            if (op.type == GridOp::Type::Query) {
                script += QString("\nQ %1 %2  →  %3").arg(op.a).arg(op.b).arg(op.value);
            } else {
                script += QString("\nU %1 %2").arg(op.a).arg(op.value);
            }
        }
        auto* preview = new QLabel(script, card);
        preview->setTextInteractionFlags(Qt::TextSelectableByMouse);
        QFont mono(QStringLiteral("Menlo"));
        mono.setStyleHint(QFont::Monospace);
        mono.setPointSize(11);
        preview->setFont(mono);
        auto* result = new QLabel(QStringLiteral("Not run yet."), card);
        result->setWordWrap(true);
        result->setTextInteractionFlags(Qt::TextSelectableByMouse);
        result->setFont(mono);

        const int index = static_cast<int>(cards_.size());
        auto* runButton = new QPushButton(QStringLiteral("Run"), card);
        auto* loadButton = new QPushButton(QStringLiteral("Load and visualize"), card);
        loadButton->setObjectName(QStringLiteral("secondary"));
        runButton->setCursor(Qt::PointingHandCursor);
        loadButton->setCursor(Qt::PointingHandCursor);
        auto* buttons = new QHBoxLayout;
        buttons->addWidget(runButton);
        buttons->addWidget(loadButton);
        buttons->addStretch();

        cardLayout->addWidget(heading);
        cardLayout->addWidget(body);
        cardLayout->addWidget(preview);
        cardLayout->addLayout(buttons);
        cardLayout->addWidget(result);
        layout->addWidget(card);
        cards_.push_back(CaseCard{sample, result});

        connect(runButton, &QPushButton::clicked, this, [this, index]() { runOne(index, false); });
        connect(loadButton, &QPushButton::clicked, this, [this, index]() { runOne(index, true); });
    }
    layout->addStretch();
    scroll->setWidget(content);
    auto* pageLayout = new QVBoxLayout(this);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->addWidget(scroll);

    connect(runAllButton, &QPushButton::clicked, this, [this]() { runAll(); });
}

void TestCasesPage::showResult(QLabel* label, const CaseResult& result) {
    label->setText(stepReport(result));
    label->setStyleSheet(result.passed ? QStringLiteral("color: #86efac;") : QStringLiteral("color: #fca5a5;"));
}

void TestCasesPage::runOne(int index, bool loadIntoWorkspace) {
    if (index < 0 || index >= static_cast<int>(cards_.size())) {
        return;
    }
    const CaseResult result = runSampleCase(cards_[static_cast<std::size_t>(index)].sample);
    showResult(cards_[static_cast<std::size_t>(index)].result, result);
    summary_->setText(result.passed ? QString("%1 passed.").arg(QString::fromStdString(cards_[static_cast<std::size_t>(index)].sample.title))
                                    : QString("%1 failed.").arg(QString::fromStdString(cards_[static_cast<std::size_t>(index)].sample.title)));
    summary_->setObjectName(result.passed ? QStringLiteral("bannerOk") : QStringLiteral("bannerErr"));
    summary_->style()->unpolish(summary_);
    summary_->style()->polish(summary_);
    if (!loadIntoWorkspace) {
        return;
    }
    if (!result.passed) {
        QMessageBox::warning(this, QStringLiteral("Test failed"),
                             QStringLiteral("The case did not match the expected path sums, so it was not loaded into the workspace."));
        return;
    }
    QString error;
    if (!session_->applySample(cards_[static_cast<std::size_t>(index)].sample, error)) {
        QMessageBox::warning(this, QStringLiteral("Could not load the case"), error);
        return;
    }
    emit requestPage(1);
}

void TestCasesPage::runAll() {
    int passed = 0;
    for (int index = 0; index < static_cast<int>(cards_.size()); ++index) {
        const CaseResult result = runSampleCase(cards_[static_cast<std::size_t>(index)].sample);
        showResult(cards_[static_cast<std::size_t>(index)].result, result);
        if (result.passed) {
            ++passed;
        }
    }
    const bool allPassed = passed == static_cast<int>(cards_.size());
    summary_->setText(QString("%1 of %2 test cases passed.").arg(passed).arg(static_cast<int>(cards_.size())));
    summary_->setObjectName(allPassed ? QStringLiteral("bannerOk") : QStringLiteral("bannerErr"));
    summary_->style()->unpolish(summary_);
    summary_->style()->polish(summary_);
}
