#ifndef SETTINGS_PAGE_H
#define SETTINGS_PAGE_H

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QSpinBox>
#include <vector>
#include "page.h"
#include "app_context.h"
#include "journal.h"
using namespace std;

class SettingsPage : public Page {
    Q_OBJECT

private:
    AppContext* ctx;
    bool applyingPreset;  
	
    vector<QPushButton*> presetButtons;
    QSpinBox* durationSpin;
    QSpinBox* speedSpin;
    QSpinBox* depthSpin;
    QSpinBox* incidentSpin;
    QSpinBox* trapSpin;
    QLineEdit* seedEdit;
    QCheckBox* trainingBox;
    QCheckBox* packBox;
    QLabel* libraryLabel;

    void applyPreset(int level);
    void clearPresetSelection();
    void updateLibraryInfo();
    ShiftSettings readSettings();

private slots:
    void startShift();

protected:
    void keyPressEvent(QKeyEvent* event) override;

public:
    SettingsPage(AppContext* context, QWidget* parent = nullptr);
    void onShow() override;
};

#endif
