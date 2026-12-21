#ifndef GAME_PAGE_H
#define GAME_PAGE_H

#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QTableWidget>
#include <QTimer>
#include <QElapsedTimer>
#include <vector>
#include <string>
#include "page.h"
#include "app_context.h"
using namespace std;

class GamePage : public Page {
    Q_OBJECT

private:
    AppContext* ctx;
    QTimer* timer;
    QElapsedTimer clock;
    qint64 lastTickMs;
    bool paused;
    int rowsShown;
    int rowsFitted;   
    bool fitScheduled;
    string selectedIp;   

    QTableWidget* table;
    QLabel* clockLabel;
    QLabel* infoLabel;
    QLabel* marksLabel;
    QLabel* detailLabel;
    QLabel* hintLabel;
    QCheckBox* highlightBox;
    QPushButton* pauseButton;
    QPushButton* finishButton;
    vector<QPushButton*> typeButtons;

    void addRow(const LogLine& line);
    void paintRow(int row);
    void paintAllRows();
    void updateLabels();
    void updateButtons();
    void showHint(const QString& text, bool error);
    void finishShift();
    void scheduleFit();
    void fitRows();
    void adjustColumns();   

protected:
    void resizeEvent(QResizeEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void onTick();
    void onSelectionChanged();
    void togglePause();
    void askFinish();
    void markSelected(int type);

public:
    GamePage(AppContext* context, QWidget* parent = nullptr);
    void onShow() override;

    void step(int deltaMs);
};

#endif
