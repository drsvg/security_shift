#include "protocol_page.h"
#include "theme.h"
#include "assets.h"
#include "widgets.h"
#include "app_error.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QHeaderView>
using namespace std;

const int RES_COL_DATE = 1;
const int RES_COL_LOGIN = 2;
const int RECORDS_LIMIT = 10;

static QString delayText(int tenths) {
    return QString::number(tenths / 10.0, 'f', 1).replace('.', ',') + " с";
}

ProtocolPage::ProtocolPage(AppContext* context, QWidget* parent)
    : Page("bg_results", parent), ctx(context), ascending(false), updating(false) {

    QLabel* title = new QLabel("РЕЗУЛЬТАТЫ");
    title->setObjectName("title");

    modeCombo = new QComboBox();
    modeCombo->setObjectName("modeCombo");
    modeCombo->addItem("Все смены");
    modeCombo->addItem("Рекорды (лучшие по очкам)");

    QPushButton* backButton = new QPushButton("Назад");
    backButton->setIcon(Assets::icon("back"));
    backButton->setCursor(Qt::PointingHandCursor);

    QFrame* top = new QFrame();
    top->setObjectName("panel");
    QHBoxLayout* topLayout = new QHBoxLayout(top);
    topLayout->setContentsMargins(20, 12, 20, 12);
    topLayout->addWidget(title);
    topLayout->addStretch();
    topLayout->addWidget(modeCombo);
    topLayout->addWidget(backButton);

    loginEdit = new QLineEdit();
    loginEdit->setObjectName("loginEdit");
    loginEdit->setPlaceholderText("Игрок (логин)");
    loginEdit->setClearButtonEnabled(true);

    depthFilter = new QComboBox();
    depthFilter->setObjectName("depthFilter");
    depthFilter->addItem("Любая глубина");
    for (int d = 1; d <= MAX_DEPTH; d++) {
        depthFilter->addItem("Глубина " + QString::number(d));
    }

    percentSpin = new QSpinBox();
    percentSpin->setObjectName("percentSpin");
    percentSpin->setRange(0, 100);
    percentSpin->setSingleStep(10);
    percentSpin->setPrefix("Не меньше ");
    percentSpin->setSuffix(" %");

    sortCombo = new QComboBox();
    sortCombo->setObjectName("sortCombo");
    for (int f = SORT_RES_DATE; f <= SORT_RES_FOUND; f++) {
        sortCombo->addItem("Сортировка: " + qs(resultSortName(f)));
    }
    orderButton = new QPushButton("По убыванию");
    orderButton->setCursor(Qt::PointingHandCursor);

    QFrame* filters = new QFrame();
    filters->setObjectName("panel");
    QHBoxLayout* filterLayout = new QHBoxLayout(filters);
    filterLayout->setContentsMargins(20, 12, 20, 12);
    filterLayout->addWidget(loginEdit, 2);
    filterLayout->addWidget(depthFilter, 2);
    filterLayout->addWidget(spinWithButtons(percentSpin), 3);
    filterLayout->addWidget(sortCombo, 2);
    filterLayout->addWidget(orderButton);

    table = new QTableWidget(0, 11);
    QStringList headers;
    headers << "№" << "Дата" << "Игрок" << "Очки" << "%" << "Найдено" << "Пропущ." << "Ложных"
            << "Реакция" << "Глуб." << "Seed";
    table->setHorizontalHeaderLabels(headers);
    table->verticalHeader()->setVisible(false);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setShowGrid(false);
    table->setStyleSheet("QTableWidget { font-size: 13px; }");
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    table->horizontalHeader()->setSectionResizeMode(RES_COL_LOGIN, QHeaderView::Stretch);
    int widths[] = {44, 142, 0, 62, 46, 78, 82, 74, 80, 58, 100};
    for (int col = 0; col < 11; col++) {
        if (widths[col] > 0) {
            table->setColumnWidth(col, widths[col]);
        }
    }

    countLabel = new QLabel();
    countLabel->setObjectName("hint");
    QVBoxLayout* left = new QVBoxLayout();
    left->setSpacing(8);
    left->addWidget(table, 1);
    left->addWidget(countLabel);

    QFrame* side = new QFrame();
    side->setObjectName("panel");
    side->setFixedWidth(310);

    QLabel* detailTitle = new QLabel("ВЫБРАННАЯ СМЕНА");
    detailTitle->setObjectName("subtitle");
    detailLabel = new QLabel();
    detailLabel->setWordWrap(true);
    detailLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    detailLabel->setMinimumHeight(230);

    repeatButton = new QPushButton("Повторить смену");
    repeatButton->setIcon(Assets::icon("start"));
    repeatButton->setToolTip("Та же смена с тем же seed и параметрами");
    deleteButton = new QPushButton("Удалить результат");
    deleteButton->setIcon(Assets::icon("delete"));
    repeatButton->setMinimumHeight(44);
    deleteButton->setMinimumHeight(44);
    repeatButton->setCursor(Qt::PointingHandCursor);
    deleteButton->setCursor(Qt::PointingHandCursor);

    statusLabel = new QLabel();
    statusLabel->setObjectName("hint");
    statusLabel->setWordWrap(true);
    statusLabel->setMinimumHeight(54);

    QVBoxLayout* sideLayout = new QVBoxLayout(side);
    sideLayout->setContentsMargins(18, 16, 18, 16);
    sideLayout->setSpacing(8);
    sideLayout->addWidget(detailTitle);
    sideLayout->addWidget(detailLabel);
    sideLayout->addWidget(repeatButton);
    sideLayout->addWidget(deleteButton);
    sideLayout->addStretch();
    sideLayout->addWidget(statusLabel);

    QHBoxLayout* middle = new QHBoxLayout();
    middle->setSpacing(14);
    middle->addLayout(left, 1);
    middle->addWidget(side);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(12);
    layout->addWidget(top);
    layout->addWidget(filters);
    layout->addLayout(middle, 1);

    connect(backButton, &QPushButton::clicked, this, [this]() { emit navigate(PAGE_MENU); });
    connect(modeCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { if (!updating) refresh(); });
    connect(loginEdit, &QLineEdit::textChanged, this, [this](const QString&) { if (!updating) refresh(); });
    connect(depthFilter, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { if (!updating) refresh(); });
    connect(percentSpin, qOverload<int>(&QSpinBox::valueChanged), this, [this](int) { if (!updating) refresh(); });
    connect(sortCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { if (!updating) refresh(); });
    connect(orderButton, &QPushButton::clicked, this, &ProtocolPage::toggleOrder);
    connect(table, &QTableWidget::currentCellChanged, this, [this](int, int, int, int) { onSelectionChanged(); });
    connect(repeatButton, &QPushButton::clicked, this, &ProtocolPage::repeatShift);
    connect(deleteButton, &QPushButton::clicked, this, &ProtocolPage::deleteResult);
}

bool ProtocolPage::isAdmin() const {
    return ctx->currentUser.role == ROLE_ADMIN;
}

bool ProtocolPage::recordsMode() const {
    return modeCombo->currentIndex() == 1;
}

void ProtocolPage::onShow() {
    updating = true;
    modeCombo->setCurrentIndex(0);
    loginEdit->clear();
    depthFilter->setCurrentIndex(0);
    percentSpin->setValue(0);
    sortCombo->setCurrentIndex(0);
    ascending = false;                
    orderButton->setText("По убыванию");
    updating = false;

    loginEdit->setVisible(isAdmin());
    deleteButton->setVisible(isAdmin());
    statusLabel->clear();
    refresh();
}

void ProtocolPage::showStatus(const QString& text, bool error) {
    statusLabel->setStyleSheet(error ? "color: " + COLOR_RED + ";" : "");
    statusLabel->setText(text);
}

int ProtocolPage::selectedRow() const {
    int row = table->currentRow();
    if (row < 0 || row >= static_cast<int>(shown.size())) {
        return -1;
    }
    return row;
}

void ProtocolPage::refresh() {
    table->blockSignals(true);
    table->setRowCount(0);
    shown.clear();
    int total = 0;
    bool problem = false;

    sortCombo->setEnabled(!recordsMode());
    orderButton->setEnabled(!recordsMode());

    try {
        ResultFilter f;
        if (isAdmin()) {
            f.login = loginEdit->text().trimmed().toStdString();
        } else if (!recordsMode()) {
            f.login = string(ctx->currentUser.login);
        }
        f.maxDepth = depthFilter->currentIndex();
        f.minPercent = percentSpin->value();

        total = ctx->results.count();
        shown = loadResults(ctx->results, f);
        if (recordsMode()) {
            sortResults(shown, SORT_RES_SCORE, false);
            if (static_cast<int>(shown.size()) > RECORDS_LIMIT) {
                shown.resize(RECORDS_LIMIT);
            }
        } else {
            sortResults(shown, sortCombo->currentIndex() + SORT_RES_DATE, ascending);
        }
    } catch (const AppError& e) {
        showStatus(qs(e.what()), true);
        problem = true;
    }

    table->setRowCount(static_cast<int>(shown.size()));
    for (size_t i = 0; i < shown.size(); i++) {
        const ResultRecord& r = shown[i];
        QStringList cells;
        cells << QString::number(r.id) << qs(formatTimestamp(r.timestamp)) << qs(r.login)
              << QString::number(r.score) << QString::number(r.percent) << QString::number(r.found)
              << QString::number(r.missed) << QString::number(r.falseAlarms) << delayText(r.avgDelayTenths)
              << QString::number(r.maxDepth) << QString::number(r.seed);
        for (int col = 0; col < cells.size(); col++) {
            QTableWidgetItem* item = new QTableWidgetItem(cells[col]);
            item->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
            table->setItem(static_cast<int>(i), col, item);
        }
    }
    table->setCurrentCell(-1, -1);
    table->blockSignals(false);

    if (!problem) {
        countLabel->setText("Показано " + QString::number(shown.size()) + " из " + QString::number(total)
                            + (recordsMode() ? "   (не больше " + QString::number(RECORDS_LIMIT) + ")" : QString()));
    } else {
        countLabel->setText("");
    }
    onSelectionChanged();
}

void ProtocolPage::updateButtons() {
    bool hasSelection = (selectedRow() >= 0);
    repeatButton->setEnabled(hasSelection);
    deleteButton->setEnabled(hasSelection);
}

void ProtocolPage::onSelectionChanged() {
    int row = selectedRow();
    if (row < 0) {
        detailLabel->setText("Выберите смену в таблице.");
    } else {
        const ResultRecord& r = shown[row];
        detailLabel->setText("Игрок: " + qs(r.login) + "\n" + qs(formatTimestamp(r.timestamp))
            + "\nSeed: " + QString::number(r.seed)
            + "\n\nДлительность: " + QString::number(r.durationSec) + " с"
            + "\nСкорость журнала: " + QString::number(r.speed)
            + "\nГлубина: до " + QString::number(r.maxDepth)
            + "\nИнцидентов: " + QString::number(r.incidentCount)
            + "\nБезобидных странностей: " + QString::number(r.falseAlarmPercent) + " %"
            + "\nСценарии: " + (r.usedPack ? "пакет смены" : "основная библиотека")
            + " (" + QString::number(r.scenarioCount) + ")");
    }
    updateButtons();
}

void ProtocolPage::toggleOrder() {
    ascending = !ascending;
    orderButton->setText(ascending ? "По возрастанию" : "По убыванию");
    refresh();
}

void ProtocolPage::repeatShift() {
    int row = selectedRow();
    if (row < 0) {
        return;
    }
    ResultRecord r = shown[row];

    try {
        bool fromPack = (r.usedPack == 1);
        if (fromPack && !ctx->packReady()) {
            Theme::showMessage(this, "Повтор смены",
                "Эта смена играла по пакету смены, а пакета сейчас нет. Повторить её нельзя.");
            return;
        }

        int now = fromPack ? ctx->pack.count() : ctx->scenarios.count();
        if (now != r.scenarioCount) {
            bool go = Theme::askQuestion(this, "Повтор смены",
                "С момента этой смены число сценариев изменилось (было " + QString::number(r.scenarioCount)
                + ", стало " + QString::number(now) + "). Журнал может отличаться. Всё равно начать?");
            if (!go) {
                return;
            }
        }

        ctx->startShift(settingsFromRecord(r), false, fromPack);
        emit navigate(PAGE_GAME);
    } catch (const AppError& e) {
        Theme::showMessage(this, "Не удалось повторить смену", qs(e.what()));
    }
}

void ProtocolPage::deleteResult() {
    int row = selectedRow();
    if (row < 0 || !isAdmin()) {
        return;
    }
    ResultRecord r = shown[row];
    bool sure = Theme::askQuestion(this, "Удаление",
        "Удалить результат №" + QString::number(r.id) + " (" + qs(r.login) + ", "
        + qs(formatTimestamp(r.timestamp)) + ")?");
    if (!sure) {
        return;
    }
    try {
        ctx->results.removeById(r.id);
        refresh();
        showStatus("Результат №" + QString::number(r.id) + " удалён.", false);
    } catch (const AppError& e) {
        Theme::showMessage(this, "Не удалось удалить", qs(e.what()));
    }
}
