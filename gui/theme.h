#ifndef THEME_H
#define THEME_H

#include <QString>
#include <QFont>
#include <string>
using namespace std;

class QWidget;

const QString COLOR_BACKGROUND = "#050A07";
const QString COLOR_PANEL = "#0B140E";
const QString COLOR_GREEN = "#00FF66";
const QString COLOR_DIM = "#1F8F4A";
const QString COLOR_RED = "#FF4D4D";
const QString COLOR_AMBER = "#FFD84D";

inline QString qs(const string& text) {
    return QString::fromUtf8(text.c_str());
}

namespace Theme {
    QString styleSheet();   
    QFont baseFont();  
	
    void showMessage(QWidget* parent, const QString& title, const QString& text);
    bool askQuestion(QWidget* parent, const QString& title, const QString& text);
}

#endif
