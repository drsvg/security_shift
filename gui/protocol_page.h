#ifndef PROTOCOL_PAGE_H
#define PROTOCOL_PAGE_H

#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QPushButton>
#include <QTableWidget>
#include <vector>
#include "page.h"
#include "app_context.h"
#include "result_query.h"
using namespace std;

class ProtocolPage : public Page {
    Q_OBJECT

private:
    AppContext* ctx;
    bool ascending;
    bool updating;
    vector<ResultRecord> shown;

    QComboBox* modeCombo;
    QLineEdit* loginEdit;
    QComboBox* depthFilter;
    QSpinBox* percentSpin;
    QComboBox* sortCombo;
    QPushButton* orderButton;
    QTableWidget* table;
    QLabel* countLabel;
    QLabel* detailLabel;
    QLabel* statusLabel;
    QPushButton* repeatButton;
    QPushButton* deleteButton;

    bool recordsMode() const;
    bool isAdmin() const;
    void refresh();
    void updateButtons();
    void showStatus(const QString& text, bool error);
    int selectedRow() const;

private slots:
    void onSelectionChanged();
    void toggleOrder();
    void repeatShift();
    void deleteResult();

public:
    ProtocolPage(AppContext* context, QWidget* parent = nullptr);
    void onShow() override;
};

#endif
