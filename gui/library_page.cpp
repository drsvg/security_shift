#include "library_page.h"
#include "scenario_dialog.h"
#include "theme.h"
#include "assets.h"
#include "app_error.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QIntValidator>
using namespace std;

const int LIB_COL_ID = 0;
const int LIB_COL_NAME = 1;
const int LIB_COL_TYPE = 2;
const int LIB_COL_DEPTH = 3;
const int LIB_COL_LINES = 4;
const int LIB_COL_INTERVAL = 5;

LibraryPage::LibraryPage(AppContext* context, QWidget* parent)
    : Page("bg_main", parent), ctx(context), ascending(true), updating(false) {

    QLabel* title = new QLabel("БИБЛИОТЕКА СЦЕНАРИЕВ");
    title->setObjectName("title");

    sourceCombo = new QComboBox();
    sourceCombo->setObjectName("sourceCombo");
    sourceCombo->addItem("Основная библиотека");
    sourceCombo->addItem("Пакет смены (второй файл)");

    QPushButton* backButton = new QPushButton("Назад");
    backButton->setIcon(Assets::icon("back"));
    backButton->setCursor(Qt::PointingHandCursor);

    QFrame* top = new QFrame();
    top->setObjectName("panel");
    QHBoxLayout* topLayout = new QHBoxLayout(top);
    topLayout->setContentsMargins(20, 12, 20, 12);
    topLayout->addWidget(title);
    topLayout->addStretch();
    topLayout->addWidget(sourceCombo);
    topLayout->addWidget(backButton);

    searchEdit = new QLineEdit();
    searchEdit->setObjectName("searchEdit");
    searchEdit->setPlaceholderText("Поиск по названию");
    searchEdit->setClearButtonEnabled(true);

    typeFilter = new QComboBox();
    typeFilter->setObjectName("typeFilter");
    typeFilter->addItem("Любой тип");
    for (int t = 1; t <= TYPE_COUNT; t++) {
        typeFilter->addItem(qs(incidentTypeName(t)));
    }

    depthFilter = new QComboBox();
    depthFilter->setObjectName("depthFilter");
    depthFilter->addItem("Любая глубина");
    for (int d = 1; d <= MAX_DEPTH; d++) {
        depthFilter->addItem("Глубина " + QString::number(d));
    }

    sortCombo = new QComboBox();
    sortCombo->setObjectName("sortCombo");
    for (int f = SORT_BY_ID; f <= SORT_BY_LINES; f++) {
        sortCombo->addItem("Сортировка: " + qs(sortFieldName(f)));
    }
    orderButton = new QPushButton("По возрастанию");
    orderButton->setCursor(Qt::PointingHandCursor);

    QFrame* filters = new QFrame();
    filters->setObjectName("panel");
    QHBoxLayout* filterLayout = new QHBoxLayout(filters);
    filterLayout->setContentsMargins(20, 12, 20, 12);
    filterLayout->addWidget(searchEdit, 2);
    filterLayout->addWidget(typeFilter, 2);
    filterLayout->addWidget(depthFilter, 1);
    filterLayout->addWidget(sortCombo, 2);
    filterLayout->addWidget(orderButton);

    table = new QTableWidget(0, 6);
    QStringList headers;
    headers << "№" << "Название" << "Тип" << "Глубина" << "Строк" << "Интервал";
    table->setHorizontalHeaderLabels(headers);
    table->verticalHeader()->setVisible(false);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setShowGrid(false);
    table->setStyleSheet("QTableWidget { font-size: 13px; }");
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    table->horizontalHeader()->setSectionResizeMode(LIB_COL_NAME, QHeaderView::Stretch);
    table->setColumnWidth(LIB_COL_ID, 56);
    table->setColumnWidth(LIB_COL_TYPE, 230);
    table->setColumnWidth(LIB_COL_DEPTH, 90);
    table->setColumnWidth(LIB_COL_LINES, 80);
    table->setColumnWidth(LIB_COL_INTERVAL, 100);

    countLabel = new QLabel();
    countLabel->setObjectName("hint");
    statusLabel = new QLabel();
    statusLabel->setObjectName("hint");
    statusLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    QVBoxLayout* left = new QVBoxLayout();
    left->setSpacing(8);
    left->addWidget(table, 1);
    QHBoxLayout* bottomLine = new QHBoxLayout(); 
    bottomLine->addWidget(countLabel);
    bottomLine->addStretch();
    bottomLine->addWidget(statusLabel);
    left->addLayout(bottomLine);

    QFrame* side = new QFrame();
    side->setObjectName("panel");
    side->setFixedWidth(340);

    QLabel* detailTitle = new QLabel("ВЫБРАННЫЙ СЦЕНАРИЙ");
    detailTitle->setObjectName("subtitle");
    detailLabel = new QLabel();
    detailLabel->setWordWrap(true);
    detailLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    detailLabel->setMinimumHeight(200);

    addButton = new QPushButton("Добавить");
    addButton->setIcon(Assets::icon("add"));
    editButton = new QPushButton("Изменить");
    editButton->setIcon(Assets::icon("edit"));
    deleteButton = new QPushButton("Удалить");
    deleteButton->setIcon(Assets::icon("delete"));
    packButton = new QPushButton("Сформировать пакет смены");
    packButton->setToolTip("В пакет попадают сценарии, которые сейчас показаны в таблице");
    QPushButton* actions[] = {addButton, editButton, deleteButton, packButton};
    for (int i = 0; i < 4; i++) {
        actions[i]->setCursor(Qt::PointingHandCursor);
        actions[i]->setMinimumHeight(42);
    }

    idEdit = new QLineEdit();
    idEdit->setObjectName("idEdit");
    idEdit->setPlaceholderText("Номер");
    idEdit->setValidator(new QIntValidator(1, 999999, this));
    QPushButton* findButton = new QPushButton("Найти по номеру");
    findButton->setCursor(Qt::PointingHandCursor);
    QHBoxLayout* findRow = new QHBoxLayout();
    findRow->addWidget(idEdit, 1);
    findRow->addWidget(findButton, 2);

    QVBoxLayout* sideLayout = new QVBoxLayout(side);
    sideLayout->setContentsMargins(18, 16, 18, 16);
    sideLayout->setSpacing(8);
    sideLayout->addWidget(detailTitle);
    sideLayout->addWidget(detailLabel);
    sideLayout->addWidget(addButton);
    sideLayout->addWidget(editButton);
    sideLayout->addWidget(deleteButton);
    sideLayout->addSpacing(6);
    sideLayout->addLayout(findRow);
    sideLayout->addWidget(packButton);
    sideLayout->addStretch();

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
    connect(sourceCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { if (!updating) refresh(); });
    connect(searchEdit, &QLineEdit::textChanged, this, [this](const QString&) { if (!updating) refresh(); });
    connect(typeFilter, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { if (!updating) refresh(); });
    connect(depthFilter, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { if (!updating) refresh(); });
    connect(sortCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { if (!updating) refresh(); });
    connect(orderButton, &QPushButton::clicked, this, &LibraryPage::toggleOrder);
    connect(table, &QTableWidget::currentCellChanged, this, [this](int, int, int, int) { onSelectionChanged(); });
    connect(addButton, &QPushButton::clicked, this, &LibraryPage::addScenario);
    connect(editButton, &QPushButton::clicked, this, &LibraryPage::editScenario);
    connect(deleteButton, &QPushButton::clicked, this, &LibraryPage::deleteScenario);
    connect(findButton, &QPushButton::clicked, this, &LibraryPage::findById);
    connect(idEdit, &QLineEdit::returnPressed, this, &LibraryPage::findById);
    connect(packButton, &QPushButton::clicked, this, &LibraryPage::buildPack);
}

void LibraryPage::onShow() {
    if (ctx->currentUser.role != ROLE_ADMIN) {
        emit navigate(PAGE_MENU);
        return;
    }

    updating = true;
    sourceCombo->setCurrentIndex(0);
    searchEdit->clear();
    typeFilter->setCurrentIndex(0);
    depthFilter->setCurrentIndex(0);
    sortCombo->setCurrentIndex(0);
    idEdit->clear();
    ascending = true;
    orderButton->setText("По возрастанию");
    updating = false;

    statusLabel->clear();
    refresh();
}

bool LibraryPage::packMode() const {
    return sourceCombo->currentIndex() == 1;
}

ScenarioFilter LibraryPage::currentFilter() const {
    ScenarioFilter f;
    f.text = searchEdit->text().trimmed().toStdString();
    f.type = typeFilter->currentIndex();           
    if (depthFilter->currentIndex() > 0) {
        f.minDepth = depthFilter->currentIndex();
        f.maxDepth = depthFilter->currentIndex();
    }
    return f;
}

void LibraryPage::showStatus(const QString& text, bool error) {
    statusLabel->setStyleSheet(error ? "color: " + COLOR_RED + ";" : "");
    statusLabel->setText(text);
}

int LibraryPage::selectedRow() const {
    int row = table->currentRow();
    if (row < 0 || row >= static_cast<int>(shown.size())) {
        return -1;
    }
    return row;
}

void LibraryPage::refresh(int selectId) {
    table->blockSignals(true);
    table->setRowCount(0);
    shown.clear();
    int total = 0;
    bool problem = false;

    try {
        if (packMode() && !ctx->pack.exists()) {
            showStatus("Пакет смены ещё не создан. Сформируйте его из основной библиотеки.", false);
            problem = true;
        } else {
            const ScenarioFile& file = packMode() ? ctx->pack : ctx->scenarios;
            total = file.count();
            shown = loadScenarios(file, currentFilter());
            sortScenarios(shown, sortCombo->currentIndex() + SORT_BY_ID, ascending);
        }
    } catch (const AppError& e) {
        showStatus(qs(e.what()), true);
        problem = true;
    }

    table->setRowCount(static_cast<int>(shown.size()));
    for (size_t i = 0; i < shown.size(); i++) {
        const Scenario& s = shown[i];
        QStringList cells;
        cells << QString::number(s.id) << qs(s.name) << qs(incidentTypeName(s.type))
              << QString::number(s.depth) << QString::number(s.lineCount) << QString::number(s.intervalSec) + " с";
        for (int col = 0; col < cells.size(); col++) {
            QTableWidgetItem* item = new QTableWidgetItem(cells[col]);
            item->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
            table->setItem(static_cast<int>(i), col, item);
        }
        if (s.id == selectId) {
            table->setCurrentCell(static_cast<int>(i), 0);
        }
    }
    if (selectId == 0) {
        table->setCurrentCell(-1, -1);
    }
    table->blockSignals(false);

    if (!problem) {
        countLabel->setText("Показано " + QString::number(shown.size()) + " из " + QString::number(total));
    } else {
        countLabel->setText("");
    }
    onSelectionChanged();
    updateButtons();
}

void LibraryPage::updateButtons() {
    bool library = !packMode();
    bool hasSelection = (selectedRow() >= 0);
    addButton->setEnabled(library);
    editButton->setEnabled(library && hasSelection);
    deleteButton->setEnabled(library && hasSelection);
    packButton->setEnabled(library);
}

void LibraryPage::onSelectionChanged() {
    int row = selectedRow();
    if (row < 0) {
        detailLabel->setText("Выберите сценарий в таблице.");
    } else {
        const Scenario& s = shown[row];
        detailLabel->setText("№" + QString::number(s.id) + "  " + qs(s.name)
                             + "\nТип: " + qs(incidentTypeName(s.type))
                             + "\nГлубина: " + QString::number(s.depth)
                             + "\nСтрок: " + QString::number(s.lineCount)
                             + ", интервал " + QString::number(s.intervalSec) + " с"
                             + "\n\n" + qs(s.explanation));
    }
    updateButtons();
}

void LibraryPage::toggleOrder() {
    ascending = !ascending;
    orderButton->setText(ascending ? "По возрастанию" : "По убыванию");
    refresh();
}

void LibraryPage::addScenario() {
    ScenarioDialog dialog(this, nullptr);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    try {
        int id = ctx->scenarios.add(dialog.getScenario());
        refresh(id);
        showStatus("Сценарий №" + QString::number(id) + " добавлен.", false);
    } catch (const AppError& e) {
        Theme::showMessage(this, "Не удалось добавить", qs(e.what()));
    }
}

void LibraryPage::editScenario() {
    int row = selectedRow();
    if (row < 0) {
        return;
    }
    Scenario current = shown[row];
    ScenarioDialog dialog(this, &current);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    try {
        Scenario changed = dialog.getScenario();
        int index = ctx->scenarios.findIndexById(current.id);
        if (index == -1) {
            throw ValidationError("Сценарий уже удалён");
        }
        ctx->scenarios.update(index, changed);
        refresh(current.id);
        showStatus("Сценарий №" + QString::number(current.id) + " изменён.", false);
    } catch (const AppError& e) {
        Theme::showMessage(this, "Не удалось изменить", qs(e.what()));
    }
}

void LibraryPage::deleteScenario() {
    int row = selectedRow();
    if (row < 0) {
        return;
    }
    Scenario s = shown[row];
    bool sure = Theme::askQuestion(this, "Удаление",
        "Удалить сценарий №" + QString::number(s.id) + " «" + qs(s.name) + "»?");
    if (!sure) {
        return;
    }
    try {
        ctx->scenarios.removeById(s.id);
        refresh();
        showStatus("Сценарий №" + QString::number(s.id) + " удалён.", false);
    } catch (const AppError& e) {
        Theme::showMessage(this, "Не удалось удалить", qs(e.what()));
    }
}

void LibraryPage::findById() {
    QString text = idEdit->text().trimmed();
    if (text.isEmpty()) {
        showStatus("Введите номер сценария.", true);
        return;
    }
    int id = text.toInt();

    try {
        const ScenarioFile& file = packMode() ? ctx->pack : ctx->scenarios;
        if (packMode() && !ctx->pack.exists()) {
            showStatus("Пакет смены ещё не создан.", true);
            return;
        }
        Scenario found;
        if (!findScenarioById(file, id, found)) {
            showStatus("Сценария с номером " + QString::number(id) + " нет.", true);
            return;
        }
        for (size_t i = 0; i < shown.size(); i++) {
            if (shown[i].id == id) {
                table->setCurrentCell(static_cast<int>(i), 0);
                showStatus("Найден сценарий №" + QString::number(id) + ".", false);
                return;
            }
        }
        showStatus("Сценарий №" + QString::number(id) + " есть, но скрыт условиями отбора.", true);
    } catch (const AppError& e) {
        showStatus(qs(e.what()), true);
    }
}

void LibraryPage::buildPack() {
    try {
        if (ctx->pack.exists() && ctx->pack.count() > 0) {
            bool sure = Theme::askQuestion(this, "Пакет смены", "Пакет смены уже существует. Заменить его?");
            if (!sure) {
                return;
            }
        }
        int copied = buildSelection(ctx->scenarios, ctx->pack.getPath(), currentFilter());
        if (copied == 0) {
            showStatus("Под условие ничего не подошло: пакет пуст.", true);
        } else {
            showStatus("Пакет смены сформирован: " + QString::number(copied) + " сценариев. "
                       "Его можно выбрать при запуске смены.", false);
        }
    } catch (const AppError& e) {
        Theme::showMessage(this, "Не удалось сформировать пакет", qs(e.what()));
    }
}
