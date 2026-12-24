#ifndef MENU_PAGE_H
#define MENU_PAGE_H

#include <QLabel>
#include <QPushButton>
#include "page.h"
#include "app_context.h"
using namespace std;

class MenuPage : public Page {
    Q_OBJECT

private:
    AppContext* ctx;
    QLabel* userLabel;
    QLabel* statsLabel;
    QPushButton* startButton;
    QPushButton* resultsButton;
    QPushButton* libraryButton;
    QPushButton* switchUserButton;
    QPushButton* exitButton;

    QPushButton* makeButton(const QString& text, const QString& iconName);

private slots:
    void switchUser();

protected:
    void resizeEvent(QResizeEvent* event) override;

public:
    MenuPage(AppContext* context, QWidget* parent = nullptr);
    void onShow() override;
};

#endif
