#ifndef REVIEW_PAGE_H
#define REVIEW_PAGE_H

#include <QTextBrowser>
#include "page.h"
#include "app_context.h"
using namespace std;

class ReviewPage : public Page {
    Q_OBJECT

private:
    AppContext* ctx;
    QTextBrowser* browser;

public:
    ReviewPage(AppContext* context, QWidget* parent = nullptr);
    void onShow() override;
};

#endif
