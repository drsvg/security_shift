#ifndef RESULT_PAGE_H
#define RESULT_PAGE_H

#include <QLabel>
#include <QPushButton>
#include "page.h"
#include "app_context.h"
using namespace std;

class ResultPage : public Page {
    Q_OBJECT

private:
    AppContext* ctx;
    QLabel* titleLabel;
    QLabel* rankLabel;
    QLabel* rankIcon;
    QLabel* seedLabel;
    QLabel* groupOne;
    QLabel* groupTwo;
    QLabel* statusLabel;
    QPushButton* saveButton;
    QPushButton* reviewButton;
    QPushButton* exitButton;

    void updateSaveButton();

private slots:
    void save();
    void leave();

public:
    ResultPage(AppContext* context, QWidget* parent = nullptr);
    void onShow() override;
};

#endif
