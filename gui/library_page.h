#ifndef LIBRARY_PAGE_H
#define LIBRARY_PAGE_H

#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QTableWidget>
#include <vector>
#include "page.h"
#include "app_context.h"
#include "query.h"
using namespace std;

class LibraryPage : public Page {
    Q_OBJECT

private:
    AppContext* ctx;
    bool ascending;
    bool updating;             
    vector<Scenario> shown;     
	
    QComboBox* sourceCombo;
    QLineEdit* searchEdit;
    QComboBox* typeFilter;
    QComboBox* depthFilter;
    QComboBox* sortCombo;
    QPushButton* orderButton;
    QTableWidget* table;
    QLabel* countLabel;
    QLabel* detailLabel;
    QLabel* statusLabel;
    QLineEdit* idEdit;
    QPushButton* addButton;
    QPushButton* editButton;
    QPushButton* deleteButton;
    QPushButton* packButton;

    bool packMode() const;
    ScenarioFilter currentFilter() const;
    void refresh(int selectId = 0);
    void updateButtons();
    void showStatus(const QString& text, bool error);
    int selectedRow() const;

private slots:
    void onSelectionChanged();
    void toggleOrder();
    void addScenario();
    void editScenario();
    void deleteScenario();
    void findById();
    void buildPack();

public:
    LibraryPage(AppContext* context, QWidget* parent = nullptr);
    void onShow() override;
};

#endif
