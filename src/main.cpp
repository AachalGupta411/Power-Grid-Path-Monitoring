#include "ConsoleApp.h"

#include <iostream>
#include <string>

#if defined(_WIN32)
#include <io.h>
#define POWERGRID_ISATTY _isatty
#define POWERGRID_FILENO _fileno
#else
#include <unistd.h>
#define POWERGRID_ISATTY isatty
#define POWERGRID_FILENO fileno
#endif

#ifdef POWERGRID_HAS_GUI
#include "MainWindow.h"

#include <QApplication>
#include <QPalette>
#include <QStyleFactory>

namespace {
void applyDarkPalette(QApplication& app) {
    QPalette palette;
    palette.setColor(QPalette::Window, QColor("#0b1220"));
    palette.setColor(QPalette::WindowText, QColor("#f8fafc"));
    palette.setColor(QPalette::Base, QColor("#0f172a"));
    palette.setColor(QPalette::AlternateBase, QColor("#152033"));
    palette.setColor(QPalette::Text, QColor("#f8fafc"));
    palette.setColor(QPalette::Button, QColor("#1e293b"));
    palette.setColor(QPalette::ButtonText, QColor("#f8fafc"));
    palette.setColor(QPalette::Highlight, QColor("#2563eb"));
    palette.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    palette.setColor(QPalette::ToolTipBase, QColor("#152033"));
    palette.setColor(QPalette::ToolTipText, QColor("#f8fafc"));
    palette.setColor(QPalette::PlaceholderText, QColor("#94a3b8"));
    app.setPalette(palette);
}
}  // namespace
#endif

namespace {

bool wantsConsole(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--console" || arg == "-c" || arg == "console") {
            return true;
        }
    }
    return false;
}

bool wantsHelp(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help" || arg == "-h" || arg == "help") {
            return true;
        }
    }
    return false;
}

}  // namespace

int main(int argc, char** argv) {
#ifdef POWERGRID_HAS_GUI
    if (wantsHelp(argc, argv)) {
        printUsage(std::cout, true);
        return 0;
    }
    if (wantsConsole(argc, argv)) {
        return runConsole(std::cin, std::cout, std::cerr);
    }
    QApplication app(argc, argv);
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    applyDarkPalette(app);
    app.setApplicationName("Power Grid Path Monitoring");
    app.setOrganizationName("DSA-III");
    MainWindow window;
    window.show();
    return app.exec();
#else
    if (wantsHelp(argc, argv)) {
        printUsage(std::cout, false);
        return 0;
    }
    if (!wantsConsole(argc, argv) && POWERGRID_ISATTY(POWERGRID_FILENO(stdin))) {
        printUsage(std::cout, false);
        return 0;
    }
    return runConsole(std::cin, std::cout, std::cerr);
#endif
}
