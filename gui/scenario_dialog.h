#ifndef SCENARIO_DIALOG_H
#define SCENARIO_DIALOG_H

#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QPlainTextEdit>
#include "scenario.h"
using namespace std;

class ScenarioDialog : public QDialog {
    Q_OBJECT

private:
    int editId;
    Scenario result;

    QLineEdit* nameEdit;
    QComboBox* typeCombo;
    QComboBox* depthCombo;
    QSpinBox* linesSpin;
    QSpinBox* intervalSpin;
    QPlainTextEdit* explanationEdit;
    QLabel* errorLabel;

private slots:
    void trySave();

public:
    ScenarioDialog(QWidget* parent, const Scenario* existing);
    Scenario getScenario() const;
};

#endif
