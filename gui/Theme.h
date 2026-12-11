#pragma once

#include <QString>

namespace Theme {

inline QString styleSheet() {
    return QStringLiteral(R"qss(
QMainWindow, QDialog {
    background: #0b1220;
    color: #e8eef7;
}
QWidget#page, QWidget#content {
    background: #0b1220;
}
QWidget#header {
    background: #0e1729;
    border-bottom: 1px solid #1e293b;
}
QWidget#sidebar {
    background: #0e1729;
    border-right: 1px solid #1e293b;
}
QLabel {
    background: transparent;
    color: #e8eef7;
}
QLabel#appTitle {
    font-size: 20px;
    font-weight: 700;
    letter-spacing: 0.4px;
}
QLabel#appSubtitle, QLabel#pageSubtitle, QLabel#cardTitle, QLabel#hint, QLabel#navLabel {
    color: #94a3b8;
}
QLabel#pageTitle {
    font-size: 22px;
    font-weight: 700;
}
QLabel#cardValue {
    font-size: 26px;
    font-weight: 700;
}
QLabel#resultTitle {
    font-size: 20px;
    font-weight: 700;
    color: #86efac;
}
QFrame#card {
    background: #152033;
    border: 1px solid #243049;
    border-radius: 14px;
}
QFrame#accent {
    background: #38bdf8;
    border: none;
    border-radius: 2px;
}
QListWidget {
    background: transparent;
    border: none;
    outline: none;
    padding-top: 6px;
}
QListWidget::item {
    color: #cbd5e1;
    padding: 11px 12px;
    margin: 2px 10px;
    border-radius: 8px;
}
QListWidget::item:hover {
    background: #1e293b;
}
QListWidget::item:selected {
    background: #1d4ed8;
    color: #ffffff;
}
QPushButton {
    background: #2563eb;
    color: #ffffff;
    border: none;
    border-radius: 8px;
    padding: 10px 16px;
    font-weight: 600;
}
QPushButton:hover { background: #1d4ed8; }
QPushButton:pressed { background: #1e40af; }
QPushButton:disabled { background: #1e293b; color: #64748b; }
QPushButton#secondary {
    background: #1e293b;
    color: #e2e8f0;
    border: 1px solid #334155;
}
QPushButton#secondary:hover { background: #334155; }
QPushButton#danger {
    background: #7f1d1d;
    color: #fee2e2;
}
QPushButton#danger:hover { background: #991b1b; }
QLineEdit, QPlainTextEdit, QSpinBox, QTextBrowser, QTextEdit {
    background: #0f172a;
    color: #f8fafc;
    border: 1px solid #334155;
    border-radius: 8px;
    padding: 8px;
    selection-background-color: #2563eb;
}
QSpinBox::up-button, QSpinBox::down-button {
    width: 18px;
}
QTableWidget {
    background: #121b2e;
    alternate-background-color: #182338;
    color: #e2e8f0;
    gridline-color: #243049;
    border: 1px solid #243049;
    border-radius: 10px;
    selection-background-color: #1d4ed8;
    selection-color: #ffffff;
}
QHeaderView::section {
    background: #1e293b;
    color: #e2e8f0;
    padding: 8px;
    border: none;
    border-right: 1px solid #243049;
    font-weight: 600;
}
QTableCornerButton::section { background: #1e293b; border: none; }
QScrollArea { border: none; background: transparent; }
QScrollBar:vertical { background: #0b1220; width: 12px; margin: 0; }
QScrollBar:horizontal { background: #0b1220; height: 12px; margin: 0; }
QScrollBar::handle:vertical, QScrollBar::handle:horizontal {
    background: #334155;
    border-radius: 5px;
    min-height: 24px;
    min-width: 24px;
}
QScrollBar::add-line, QScrollBar::sub-line { height: 0; width: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
QStatusBar {
    background: #0e1729;
    color: #94a3b8;
}
QSplitter::handle { background: #1e293b; }
QToolTip {
    background: #152033;
    color: #f8fafc;
    border: 1px solid #334155;
    padding: 4px;
}
QLabel#bannerInfo {
    background: #172033;
    color: #cbd5e1;
    border: 1px solid #243049;
    border-radius: 10px;
    padding: 10px 12px;
}
QLabel#bannerOk {
    background: #052e1a;
    color: #86efac;
    border: 1px solid #166534;
    border-radius: 10px;
    padding: 10px 12px;
}
QLabel#bannerErr {
    background: #3f1212;
    color: #fecaca;
    border: 1px solid #991b1b;
    border-radius: 10px;
    padding: 10px 12px;
}
)qss");
}

}  // namespace Theme
