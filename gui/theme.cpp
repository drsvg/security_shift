#include "theme.h"
#include <QMessageBox>
#include <QPushButton>
#include <QDir>
#include <QPainter>
#include <QPixmap>
#include <QPolygonF>
using namespace std;

static QString arrowImagePath() {
    QString path = QDir::tempPath() + "/security_shift_arrow.png";
    QPixmap arrow(14, 9);
    arrow.fill(Qt::transparent);
    QPainter painter(&arrow);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(COLOR_GREEN));
    QPolygonF triangle;
    triangle << QPointF(1, 1) << QPointF(13, 1) << QPointF(7, 8);
    painter.drawPolygon(triangle);
    painter.end();
    arrow.save(path);
    return path;
}

QString Theme::styleSheet() {
    QString css;
    css += "QWidget { color: " + COLOR_GREEN + "; }";
    css += "QMainWindow { background: " + COLOR_BACKGROUND + "; }";

    css += "QFrame#panel { background-color: rgba(11, 20, 14, 225);"
           " border: 1px solid " + COLOR_DIM + "; border-radius: 6px; }";

    css += "QLabel { background: transparent; color: " + COLOR_GREEN + "; }";
    css += "QLabel#title { font-size: 26px; font-weight: bold; }";
    css += "QLabel#bigTitle { font-size: 44px; font-weight: bold; }";
    css += "QLabel#subtitle { color: " + COLOR_DIM + "; font-size: 15px; }";
    css += "QLabel#hint { color: " + COLOR_DIM + "; font-size: 13px; }";

    css += "QPushButton { background: " + COLOR_PANEL + "; border: 1px solid " + COLOR_DIM + ";"
           " border-radius: 4px; padding: 10px 18px; color: " + COLOR_GREEN + "; }";
    css += "QPushButton:hover { background: #10261A; border-color: " + COLOR_GREEN + "; }";
    css += "QPushButton:pressed { background: " + COLOR_GREEN + "; color: " + COLOR_BACKGROUND + "; }";
    css += "QPushButton:checked { background: #0F3A22; border-color: " + COLOR_GREEN + "; }";
    css += "QPushButton:disabled { color: #1F5F38; border-color: #12301F; }";
    css += "QPushButton#link { border: none; background: transparent; color: " + COLOR_DIM + ";"
           " text-decoration: underline; padding: 6px; }";
    css += "QPushButton#link:hover { color: " + COLOR_GREEN + "; }";

    css += "QPushButton#step { padding: 8px 0px; font-size: 18px; min-width: 40px; max-width: 40px; }";

    css += "QComboBox { background: #07110A; border: 1px solid " + COLOR_DIM + "; border-radius: 4px;"
           " padding: 7px 10px; color: " + COLOR_GREEN + "; }";
    css += "QComboBox:focus, QComboBox:on { border-color: " + COLOR_GREEN + "; }";
    css += "QComboBox::drop-down { border: none; width: 30px; }";
    css += "QComboBox::down-arrow { image: url(" + arrowImagePath() + "); width: 14px; height: 9px;"
           " margin-right: 10px; }";
    css += "QComboBox QAbstractItemView { background: " + COLOR_PANEL + "; border: 1px solid " + COLOR_DIM + ";"
           " color: " + COLOR_GREEN + "; selection-background-color: #0F4A28; selection-color: #7DFFB0; outline: 0; }";

    css += "QLineEdit, QSpinBox, QPlainTextEdit { background: #07110A; border: 1px solid " + COLOR_DIM + ";"
           " border-radius: 4px; padding: 8px; color: " + COLOR_GREEN + ";"
           " selection-background-color: " + COLOR_GREEN + "; selection-color: " + COLOR_BACKGROUND + "; }";
    css += "QLineEdit:focus, QSpinBox:focus, QPlainTextEdit:focus { border-color: " + COLOR_GREEN + "; }";

    css += "QComboBox:disabled, QLineEdit:disabled, QSpinBox:disabled { color: #1F5F38; border-color: #12301F; }";

    css += "QCheckBox { color: " + COLOR_DIM + "; spacing: 8px; }";
    css += "QCheckBox::indicator { width: 16px; height: 16px; border: 1px solid " + COLOR_DIM + ";"
           " background: #07110A; }";
    css += "QCheckBox::indicator:checked { background: " + COLOR_GREEN + "; }";

    css += "QLabel#clock { font-size: 34px; font-weight: bold; }";

    css += "QTableWidget { background-color: rgba(7, 17, 10, 235); border: 1px solid " + COLOR_DIM + ";"
           " gridline-color: #10261A; selection-background-color: #0F4A28;"
           " selection-color: #7DFFB0; outline: 0; }";
    css += "QTableWidget::item { padding: 4px; }";
    css += "QHeaderView::section { background: " + COLOR_PANEL + "; color: " + COLOR_DIM + ";"
           " border: none; border-bottom: 1px solid " + COLOR_DIM + "; padding: 6px; }";
    css += "QTableCornerButton::section { background: " + COLOR_PANEL + "; }";
    css += "QTextBrowser { background-color: rgba(7, 17, 10, 235); border: 1px solid " + COLOR_DIM + ";"
           " padding: 10px; color: " + COLOR_GREEN + "; }";

    css += "QScrollBar:vertical { background: #07110A; width: 12px; margin: 0; }";
    css += "QScrollBar::handle:vertical { background: " + COLOR_DIM + "; min-height: 24px; border-radius: 5px; }";
    css += "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }";
    css += "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: none; }";
    css += "QScrollBar:horizontal { background: #07110A; height: 12px; margin: 0; }";
    css += "QScrollBar::handle:horizontal { background: " + COLOR_DIM + "; min-width: 24px; border-radius: 5px; }";
    css += "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }";
    css += "QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: none; }";

    css += "QMessageBox, QDialog { background: " + COLOR_PANEL + "; }";
    css += "QToolTip { background: " + COLOR_PANEL + "; color: " + COLOR_GREEN + ";"
           " border: 1px solid " + COLOR_DIM + "; }";
    return css;
}

QFont Theme::baseFont() {
    QFont font;
    font.setFamilies(QStringList() << "DejaVu Sans Mono" << "Ubuntu Mono" << "Monospace");
    font.setStyleHint(QFont::Monospace);
    font.setPointSize(11);
    return font;
}

void Theme::showMessage(QWidget* parent, const QString& title, const QString& text) {
    QMessageBox box(QMessageBox::NoIcon, title, text, QMessageBox::Ok, parent);
    box.button(QMessageBox::Ok)->setText("Закрыть");
    box.exec();
}

bool Theme::askQuestion(QWidget* parent, const QString& title, const QString& text) {
    QMessageBox box(QMessageBox::NoIcon, title, text, QMessageBox::Yes | QMessageBox::No, parent);
    box.button(QMessageBox::Yes)->setText("Да");
    box.button(QMessageBox::No)->setText("Нет");
    return box.exec() == QMessageBox::Yes;
}
