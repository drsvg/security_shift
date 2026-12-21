#ifndef PAGE_H
#define PAGE_H

#include <QWidget>
#include <QString>
using namespace std;

enum PageId {
    PAGE_SPLASH = 0,
    PAGE_LOGIN,
    PAGE_MENU,
    PAGE_SETTINGS,
    PAGE_GAME,
    PAGE_RESULT,
    PAGE_REVIEW,
    PAGE_PROTOCOL,
    PAGE_LIBRARY,
    PAGE_COUNT
};

class Page : public QWidget {
    Q_OBJECT

private:
    QString backgroundName; 

protected:
    void paintEvent(QPaintEvent* event) override;
    void placeInCenter(QWidget* panel);   
	
public:
    Page(const QString& background, QWidget* parent = nullptr);
    virtual ~Page() {}

    virtual void onShow() {}

signals:
    void navigate(int pageId);
};

#endif
