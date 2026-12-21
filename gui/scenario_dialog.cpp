#include "scenario_dialog.h"
#include "theme.h"
#include "widgets.h"
#include "app_error.h"
#include <QFormLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>
#include <cstring>
using namespace std;

ScenarioDialog::ScenarioDialog(QWidget* parent, const Scenario* existing)
    : QDialog(parent), editId(0) {
    memset(&result, 0, sizeof(result));
    setModal(true);
    setMinimumWidth(620);
    setWindowTitle(existing == nullptr ? "Новый сценарий" : "Изменение сценария");

    QLabel* title = new QLabel(existing == nullptr ? "НОВЫЙ СЦЕНАРИЙ"
                                                   : "СЦЕНАРИЙ №" + QString::number(existing->id));
    title->setObjectName("title");

    nameEdit = new QLineEdit();
    nameEdit->setObjectName("nameEdit");
    nameEdit->setMaxLength((NAME_SIZE - 1) / 2); 

    typeCombo = new QComboBox();
    typeCombo->setObjectName("typeCombo");
    for (int t = 1; t <= TYPE_COUNT; t++) {
        typeCombo->addItem(qs(incidentTypeName(t)));
    }

    depthCombo = new QComboBox();
    depthCombo->setObjectName("depthCombo");
    depthCombo->addItem("1 - очевидный признак в одной строке");
    depthCombo->addItem("2 - признак виден в серии строк");
    depthCombo->addItem("3 - нужен контекст");

    linesSpin = new QSpinBox();
    linesSpin->setObjectName("linesSpin");
    linesSpin->setRange(1, MAX_LINE_COUNT);
    intervalSpin = new QSpinBox();
    intervalSpin->setObjectName("intervalSpin");
    intervalSpin->setRange(1, MAX_INTERVAL);
    intervalSpin->setSuffix(" с");

    explanationEdit = new QPlainTextEdit();
    explanationEdit->setObjectName("explanationEdit");
    explanationEdit->setFixedHeight(110);
    explanationEdit->setPlaceholderText("Что это за атака и по каким признакам её видно. Текст показывается в разборе смены.");

    errorLabel = new QLabel();
    errorLabel->setWordWrap(true);
    errorLabel->setMinimumHeight(40);
    errorLabel->setStyleSheet("color: " + COLOR_RED + ";");

    QFormLayout* form = new QFormLayout();
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);
    form->addRow("Название", nameEdit);
    form->addRow("Тип инцидента", typeCombo);
    form->addRow("Глубина", depthCombo);
    form->addRow("Число строк", spinWithButtons(linesSpin));
    form->addRow("Интервал между строками", spinWithButtons(intervalSpin));
    form->addRow("Пояснение для разбора", explanationEdit);

    QPushButton* saveButton = new QPushButton("Сохранить");
    QPushButton* cancelButton = new QPushButton("Отмена");
    saveButton->setMinimumHeight(44);
    cancelButton->setMinimumHeight(44);
    QHBoxLayout* buttons = new QHBoxLayout();
    buttons->addStretch();
    buttons->addWidget(cancelButton);
    buttons->addWidget(saveButton);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 22);
    layout->setSpacing(10);
    layout->addWidget(title);
    layout->addLayout(form);
    layout->addWidget(errorLabel);
    layout->addLayout(buttons);

    if (existing != nullptr) {
        editId = existing->id;
        nameEdit->setText(qs(existing->name));
        typeCombo->setCurrentIndex(existing->type - 1);
        depthCombo->setCurrentIndex(existing->depth - 1);
        linesSpin->setValue(existing->lineCount);
        intervalSpin->setValue(existing->intervalSec);
        explanationEdit->setPlainText(qs(existing->explanation));
    } else {
        linesSpin->setValue(5);
        intervalSpin->setValue(2);
    }

    connect(saveButton, &QPushButton::clicked, this, &ScenarioDialog::trySave);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
}

void ScenarioDialog::trySave() {
    try {
        Scenario s = makeScenario(nameEdit->text().trimmed().toStdString(),
                                  typeCombo->currentIndex() + 1,
                                  depthCombo->currentIndex() + 1,
                                  linesSpin->value(),
                                  intervalSpin->value(),
                                  explanationEdit->toPlainText().trimmed().toStdString());
        s.id = (editId > 0) ? editId : 1;  
        validateScenario(s);
        result = s;
        accept();
    } catch (const AppError& e) {
        errorLabel->setText(qs(e.what()));
    }
}

Scenario ScenarioDialog::getScenario() const {
    return result;
}
