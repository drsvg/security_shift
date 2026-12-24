#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <vector>
#include "page.h"
#include "app_context.h"
using namespace std;

class MainWindow : public QMainWindow {
    Q_OBJECT

private:
    AppContext* ctx;
    QStackedWidget* stack;
    vector<Page*> pages;
    QWidget* foreground;   
    
protected:
    void resizeEvent(QResizeEvent* event) override;

public:
    MainWindow(AppContext* context, QWidget* parent = nullptr);
    Page* page(int id);

public slots:
    void showPage(int id);
};

#endif
