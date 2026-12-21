#include "settings_page.h"
#include "theme.h"
#include "widgets.h"
#include "query.h"
#include "rng.h"
#include "app_error.h"
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>
using namespace std;

SettingsPage::SettingsPage(AppContext* context, QWidget* parent)
    : Page("bg_main", parent), ctx(context), applyingPreset(false) {

    QFrame* panel = new QFrame();
    panel->setObjectName("panel");
    panel->setFixedWidth(620);

    QLabel* title = new QLabel("ПАРАМЕТРЫ СМЕНЫ");
    title->setObjectName("title");
    QLabel* subtitle = new QLabel("Выберите уровень сложности или настройте смену вручную.");
    subtitle->setObjectName("subtitle");
    subtitle->setWordWrap(true);

    QHBoxLayout* presets = new QHBoxLayout();
    for (int level = 1; level <= 3; level++) {
        QPushButton* b = new QPushButton(qs(presetName(level)));
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        presetButtons.push_back(b);
        presets->addWidget(b);
        connect(b, &QPushButton::clicked, this, [this, level]() { applyPreset(level); });
    }

    durationSpin = new QSpinBox();
    durationSpin->setRange(60, 1800);
    durationSpin->setSingleStep(30);
    durationSpin->setSuffix(" с");
    speedSpin = new QSpinBox();
    speedSpin->setRange(1, 5);
    depthSpin = new QSpinBox();
    depthSpin->setRange(1, MAX_DEPTH);
    incidentSpin = new QSpinBox();
    incidentSpin->setRange(1, 20);
    trapSpin = new QSpinBox();
    trapSpin->setRange(0, 50);
    trapSpin->setSuffix(" %");

    seedEdit = new QLineEdit();
    seedEdit->setPlaceholderText("случайный");
    seedEdit->setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]{0,9}"), this));

    trainingBox = new QCheckBox("Тренировка: можно ставить на паузу, результаты не сохраняются");
    trainingBox->setStyleSheet("QCheckBox { color: " + COLOR_GREEN + "; }");

    packBox = new QCheckBox("Брать сценарии из пакета смены");
    packBox->setStyleSheet("QCheckBox { color: " + COLOR_GREEN + "; }");

    QGridLayout* form = new QGridLayout();
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);
    form->addWidget(new QLabel("Длительность смены"), 0, 0);
    form->addWidget(spinWithButtons(durationSpin), 0, 1);
    form->addWidget(new QLabel("Скорость журнала (1-5)"), 1, 0);
    form->addWidget(spinWithButtons(speedSpin), 1, 1);
    form->addWidget(new QLabel("Глубина инцидентов (1-3)"), 2, 0);
    form->addWidget(spinWithButtons(depthSpin), 2, 1);
    form->addWidget(new QLabel("Число инцидентов"), 3, 0);
    form->addWidget(spinWithButtons(incidentSpin), 3, 1);
    form->addWidget(new QLabel("Безобидные странности"), 4, 0);
    form->addWidget(spinWithButtons(trapSpin), 4, 1);
    form->addWidget(new QLabel("Seed (повтор смены)"), 5, 0);
    form->addWidget(seedEdit, 5, 1);
    form->addWidget(trainingBox, 6, 0, 1, 2);
    form->addWidget(packBox, 7, 0, 1, 2);
    form->setColumnStretch(1, 1);

    libraryLabel = new QLabel();
    libraryLabel->setObjectName("hint");

    QPushButton* startButton = new QPushButton("Начать смену");
    startButton->setMinimumHeight(46);
    startButton->setCursor(Qt::PointingHandCursor);
    QPushButton* backButton = new QPushButton("Назад");
    backButton->setMinimumHeight(46);
    backButton->setCursor(Qt::PointingHandCursor);

    QHBoxLayout* buttons = new QHBoxLayout();
    buttons->addWidget(backButton);
    buttons->addWidget(startButton, 1);

    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(32, 28, 32, 28);
    layout->setSpacing(10);
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(8);
    layout->addLayout(presets);
    layout->addSpacing(8);
    layout->addLayout(form);
    layout->addWidget(libraryLabel);
    layout->addSpacing(8);
    layout->addLayout(buttons);

    placeInCenter(panel);

    QSpinBox* spins[] = {durationSpin, speedSpin, depthSpin, incidentSpin, trapSpin};
    for (int i = 0; i < 5; i++) {
        connect(spins[i], qOverload<int>(&QSpinBox::valueChanged), this, [this](int) {
            clearPresetSelection();
        });
    }
    connect(depthSpin, qOverload<int>(&QSpinBox::valueChanged), this, [this](int) {
        updateLibraryInfo();
    });
    connect(startButton, &QPushButton::clicked, this, &SettingsPage::startShift);
    connect(backButton, &QPushButton::clicked, this, [this]() { emit navigate(PAGE_MENU); });
}

void SettingsPage::onShow() {
    applyPreset(2);
    seedEdit->clear();
    trainingBox->setChecked(false);

    bool ready = false;
    try {
        ready = ctx->packReady();
    } catch (const AppError& e) {
        ready = false;
    }
    packBox->setChecked(false);
    packBox->setEnabled(ready);
    packBox->setToolTip(ready ? "" : "Пакет смены ещё не создан (его формирует администратор в библиотеке сценариев)");
}

void SettingsPage::applyPreset(int level) {
    ShiftSettings s = makePreset(level);
    applyingPreset = true;
    durationSpin->setValue(s.durationSec);
    speedSpin->setValue(s.speed);
    depthSpin->setValue(s.maxDepth);
    incidentSpin->setValue(s.incidentCount);
    trapSpin->setValue(s.falseAlarmPercent);
    applyingPreset = false;

    for (size_t i = 0; i < presetButtons.size(); i++) {
        presetButtons[i]->setChecked(static_cast<int>(i) + 1 == level);
    }
    updateLibraryInfo();
}

void SettingsPage::clearPresetSelection() {
    if (applyingPreset) {
        return;
    }
    for (size_t i = 0; i < presetButtons.size(); i++) {
        presetButtons[i]->setChecked(false);
    }
}

void SettingsPage::updateLibraryInfo() {
    try {
        ScenarioFilter f;
        f.maxDepth = depthSpin->value();
        int suitable = static_cast<int>(loadScenarios(ctx->scenarios, f).size());
        libraryLabel->setText("Сценариев в библиотеке: " + QString::number(ctx->scenarios.count())
                              + ", подходит по глубине: " + QString::number(suitable));
    } catch (const AppError& e) {
        libraryLabel->setText(qs(e.what()));
    }
}

ShiftSettings SettingsPage::readSettings() {
    ShiftSettings s;
    s.durationSec = durationSpin->value();
    s.speed = speedSpin->value();
    s.maxDepth = depthSpin->value();
    s.incidentCount = incidentSpin->value();
    s.falseAlarmPercent = trapSpin->value();

    QString text = seedEdit->text().trimmed();
    if (text.isEmpty()) {
        s.seed = makeRandomSeed();
    } else {
        s.seed = text.toUInt();
    }
    return s;
}

void SettingsPage::startShift() {
    try {
        ShiftSettings settings = readSettings();
        ctx->startShift(settings, trainingBox->isChecked(), packBox->isChecked());
        emit navigate(PAGE_GAME);
    } catch (const AppError& e) {
        Theme::showMessage(this, "Не удалось начать смену", qs(e.what()));
    }
}

void SettingsPage::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape) {
        emit navigate(PAGE_MENU);
        return;
    }
    Page::keyPressEvent(event);
}
