#include "game_page.h"
#include "assets.h"
#include "theme.h"
#include "scenario.h"
#include "app_error.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QShortcut>
#include <QScrollBar>
#include <QKeySequence>
#include <QEvent>
using namespace std;

const int COL_NUMBER = 0;
const int COL_TIME = 1;
const int COL_IP = 2;
const int COL_USER = 3;
const int COL_EVENT = 4;
const int COL_MARK = 5;

static QString clockText(int seconds) {
    int m = seconds / 60;
    int s = seconds % 60;
    return QString("%1:%2").arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0'));
}

static QString typeIconName(int type) {
    switch (type) {
        case TYPE_BRUTE_FORCE:   return "type_brute";
        case TYPE_PORT_SCAN:     return "type_scan";
        case TYPE_SQL_INJECTION: return "type_sql";
        case TYPE_PRIVILEGE:     return "type_priv";
        case TYPE_DATA_LEAK:     return "type_leak";
        default:                 return "type_night";
    }
}

GamePage::GamePage(AppContext* context, QWidget* parent)
    : Page("bg_game", parent), ctx(context), lastTickMs(0), paused(false), rowsShown(0), rowsFitted(0), fitScheduled(false) {

    QFrame* top = new QFrame();
    top->setObjectName("panel");
    clockLabel = new QLabel("00:00");
    clockLabel->setObjectName("clock");
    infoLabel = new QLabel();
    infoLabel->setObjectName("subtitle");
    marksLabel = new QLabel();
    pauseButton = new QPushButton("Пауза");
    finishButton = new QPushButton("Завершить смену");
    pauseButton->setCursor(Qt::PointingHandCursor);
    finishButton->setCursor(Qt::PointingHandCursor);
    pauseButton->setIcon(Assets::icon("pause"));
    finishButton->setIcon(Assets::icon("exit"));

    QVBoxLayout* infoBox = new QVBoxLayout();
    infoBox->setSpacing(2);
    infoBox->addWidget(infoLabel);
    infoBox->addWidget(marksLabel);

    QHBoxLayout* topLayout = new QHBoxLayout(top);
    topLayout->setContentsMargins(20, 12, 20, 12);
    topLayout->addWidget(clockLabel);
    topLayout->addSpacing(24);
    topLayout->addLayout(infoBox, 1);
    topLayout->addWidget(pauseButton);
    topLayout->addWidget(finishButton);

    table = new QTableWidget(0, 6);
    QStringList headers;
    headers << "№" << "Время" << "Адрес" << "Пользователь" << "Событие" << "Отметка";
    table->setHorizontalHeaderLabels(headers);
    table->verticalHeader()->setVisible(false);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setShowGrid(false);
    table->setFocusPolicy(Qt::StrongFocus);
    table->horizontalHeader()->setStretchLastSection(false);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    table->setColumnWidth(COL_NUMBER, 48);
    table->setColumnWidth(COL_TIME, 86);
    table->setColumnWidth(COL_IP, 130);
    table->setColumnWidth(COL_USER, 126);
    table->setColumnWidth(COL_MARK, 160);
    table->setStyleSheet("QTableWidget { font-size: 13px; }");
    table->setWordWrap(true);                     
    table->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);

    QFrame* side = new QFrame();
    side->setObjectName("panel");
    side->setFixedWidth(350);

    QLabel* detailTitle = new QLabel("ВЫБРАННАЯ СТРОКА");
    detailTitle->setObjectName("subtitle");
    detailLabel = new QLabel();
    detailLabel->setWordWrap(true);
    detailLabel->setMinimumHeight(110);
    detailLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);

    highlightBox = new QCheckBox("Подсвечивать этот адрес");
    highlightBox->setChecked(true);
    highlightBox->setStyleSheet("QCheckBox { color: " + COLOR_GREEN + "; }");

    QLabel* reasonTitle = new QLabel("ПОЧЕМУ ПОДОЗРИТЕЛЬНО");
    reasonTitle->setObjectName("subtitle");

    QVBoxLayout* sideLayout = new QVBoxLayout(side);
    sideLayout->setContentsMargins(18, 16, 18, 16);
    sideLayout->setSpacing(8);
    sideLayout->addWidget(detailTitle);
    sideLayout->addWidget(detailLabel);
    sideLayout->addWidget(highlightBox);
    sideLayout->addSpacing(8);
    sideLayout->addWidget(reasonTitle);

    for (int type = 1; type <= TYPE_COUNT; type++) {
        QPushButton* b = new QPushButton(QString("%1   %2").arg(type).arg(qs(incidentTypeName(type))));
        b->setIcon(Assets::icon(typeIconName(type)));
        b->setIconSize(QSize(24, 24));
        b->setCursor(Qt::PointingHandCursor);
        b->setStyleSheet("text-align: left; padding: 9px 10px; font-size: 13px;");
        typeButtons.push_back(b);
        sideLayout->addWidget(b);
        connect(b, &QPushButton::clicked, this, [this, type]() { markSelected(type); });
    }

    hintLabel = new QLabel();
    hintLabel->setObjectName("hint");
    hintLabel->setWordWrap(true);
    hintLabel->setMinimumHeight(48);
    sideLayout->addStretch();
    sideLayout->addWidget(hintLabel);

    QHBoxLayout* middle = new QHBoxLayout();
    middle->setSpacing(14);
    middle->addWidget(table, 1);
    middle->addWidget(side);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(14);
    layout->addWidget(top);
    layout->addLayout(middle, 1);

    timer = new QTimer(this);
    timer->setInterval(100);
    connect(timer, &QTimer::timeout, this, &GamePage::onTick);

    table->viewport()->installEventFilter(this);
    connect(table, &QTableWidget::currentCellChanged, this, [this](int, int, int, int) {
        onSelectionChanged();
    });
    connect(highlightBox, &QCheckBox::toggled, this, [this](bool) { paintAllRows(); });
    connect(pauseButton, &QPushButton::clicked, this, &GamePage::togglePause);
    connect(finishButton, &QPushButton::clicked, this, &GamePage::askFinish);

    for (int type = 1; type <= TYPE_COUNT; type++) {
        QShortcut* key = new QShortcut(QKeySequence(Qt::Key_0 + type), this);
        key->setContext(Qt::WidgetWithChildrenShortcut);
        connect(key, &QShortcut::activated, this, [this, type]() { markSelected(type); });
    }
    QShortcut* space = new QShortcut(QKeySequence(Qt::Key_Space), this);
    space->setContext(Qt::WidgetWithChildrenShortcut);
    connect(space, &QShortcut::activated, this, [this]() {
        if (ctx->shift.training) {
            togglePause();
        }
    });
}

void GamePage::resizeEvent(QResizeEvent* event) {
    Page::resizeEvent(event);
    rowsFitted = 0;       
    scheduleFit();
}

void GamePage::scheduleFit() {
    if (fitScheduled) {
        return;
    }
    fitScheduled = true;
    QTimer::singleShot(0, this, [this]() { fitRows(); });
}

bool GamePage::eventFilter(QObject* watched, QEvent* event) {
    if (watched == table->viewport() && event->type() == QEvent::Resize) {
        adjustColumns();
    }
    return Page::eventFilter(watched, event);
}

void GamePage::adjustColumns() {
    int others = 0;
    for (int col = 0; col < table->columnCount(); col++) {
        if (col != COL_EVENT) {
            others += table->columnWidth(col);
        }
    }
    int width = table->viewport()->width() - others;
    if (width < 200) {
        width = 200;
    }
    if (table->columnWidth(COL_EVENT) != width) {
        table->setColumnWidth(COL_EVENT, width);
        rowsFitted = 0;
        scheduleFit();
    }
}

void GamePage::fitRows() {
    fitScheduled = false;
    adjustColumns();
    bool atBottom = table->verticalScrollBar()->value() >= table->verticalScrollBar()->maximum() - 4;
    for (int row = rowsFitted; row < table->rowCount(); row++) {
        table->resizeRowToContents(row);
    }
    rowsFitted = table->rowCount();
    if (atBottom) {
        table->scrollToBottom();
    }
}

void GamePage::onShow() {
    table->setRowCount(0);
    rowsShown = 0;
    rowsFitted = 0;
    selectedIp.clear();
    paused = false;
    pauseButton->setText("Пауза");
    pauseButton->setVisible(ctx->shift.training);

    const ShiftSettings& s = ctx->shift.settings;
    QString mode = ctx->shift.training ? "Тренировка" : "Смена";
    infoLabel->setText(mode + "  ·  Seed: " + QString::number(s.seed) + "  ·  Глубина до "
                       + QString::number(s.maxDepth));
    showHint(ctx->shift.training ? "Клавиши 1-6: причина.  Пробел: пауза."
                                 : "Клавиши 1-6: причина.  Пауза в смене недоступна.", false);

    onSelectionChanged();
    updateLabels();
    updateButtons();

    clock.start();
    lastTickMs = 0;
    timer->start();
    table->setFocus();
}

void GamePage::onTick() {
    qint64 now = clock.elapsed();
    int delta = static_cast<int>(now - lastTickMs);
    lastTickMs = now;
    if (!paused) {
        step(delta);
    }
}

void GamePage::step(int deltaMs) {
    ShiftSession& session = ctx->shift.session;
    session.advance(deltaMs);

    bool atBottom = table->verticalScrollBar()->value() >= table->verticalScrollBar()->maximum() - 4;
    const vector<LogLine>& lines = session.getJournal().lines;
    int visible = session.visibleLineCount();
    while (rowsShown < visible) {
        addRow(lines[rowsShown]);
        rowsShown++;
    }
    if (rowsFitted < rowsShown) {
        scheduleFit();
    }
    if (atBottom) {
        table->scrollToBottom();
    }

    updateLabels();
    if (session.isFinished()) {
        finishShift();
    }
}

void GamePage::addRow(const LogLine& line) {
    int row = table->rowCount();
    table->insertRow(row);

    QStringList cells;
    cells << QString::number(line.number) << qs(formatLineTime(line.timeSec)) << qs(line.ip)
          << qs(line.user) << qs(line.message) << "";
    for (int col = 0; col < cells.size(); col++) {
        QTableWidgetItem* item = new QTableWidgetItem(cells[col]);
        item->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
        table->setItem(row, col, item);
    }
    table->item(row, COL_EVENT)->setToolTip(qs(line.message));
    paintRow(row);
}

void GamePage::paintRow(int row) {
    const ShiftSession& session = ctx->shift.session;
    const LogLine& line = session.getJournal().lines[row];

    QColor background(0, 0, 0, 0);
    if (session.isMarked(line.number)) {
        background = QColor(255, 77, 77, 45);
    } else if (highlightBox->isChecked() && !selectedIp.empty() && line.ip == selectedIp) {
        background = QColor(0, 255, 102, 38);
    }

    for (int col = 0; col < table->columnCount(); col++) {
        QTableWidgetItem* item = table->item(row, col);
        if (item != nullptr) {
            item->setBackground(background);
        }
    }

    QTableWidgetItem* markItem = table->item(row, COL_MARK);
    int type = session.markedType(line.number);
    if (markItem != nullptr) {
        markItem->setText(type > 0 ? "[!] " + qs(incidentTypeName(type)) : "");
        markItem->setForeground(QColor(COLOR_RED));
    }
}

void GamePage::paintAllRows() {
    for (int row = 0; row < table->rowCount(); row++) {
        paintRow(row);
    }
}

void GamePage::onSelectionChanged() {
    int row = table->currentRow();
    const ShiftSession& session = ctx->shift.session;

    string newIp;
    if (row < 0 || row >= rowsShown) {
        detailLabel->setText("Выберите строку журнала.");
    } else {
        const LogLine& line = session.getJournal().lines[row];
        newIp = line.ip;
        detailLabel->setText("Строка №" + QString::number(line.number) + "  ·  " + qs(formatLineTime(line.timeSec))
                             + "\nАдрес: " + qs(line.ip) + "\nУчётная запись: " + qs(line.user)
                             + "\n\n" + qs(line.message));
    }

    bool ipChanged = (newIp != selectedIp);
    selectedIp = newIp;
    if (ipChanged) {
        paintAllRows();
    }
    updateButtons();
}

void GamePage::updateButtons() {
    int row = table->currentRow();
    const ShiftSession& session = ctx->shift.session;
    bool canMark = false;
    if (row >= 0 && row < rowsShown && !session.isFinished()) {
        canMark = !session.isMarked(session.getJournal().lines[row].number);
    }
    for (size_t i = 0; i < typeButtons.size(); i++) {
        typeButtons[i]->setEnabled(canMark);
    }
}

void GamePage::updateLabels() {
    const ShiftSession& session = ctx->shift.session;
    int left = session.remainingSec();
    clockLabel->setText(clockText(left));
    clockLabel->setStyleSheet(left <= 10 ? "color: " + COLOR_RED + ";" : "");
    marksLabel->setText("Отметок: " + QString::number(session.getMarks().size())
                        + "   Строк в журнале: " + QString::number(session.visibleLineCount()));
}

void GamePage::showHint(const QString& text, bool error) {
    hintLabel->setStyleSheet(error ? "color: " + COLOR_RED + ";" : "");
    hintLabel->setText(text);
}

void GamePage::markSelected(int type) {
    int row = table->currentRow();
    if (row < 0 || row >= rowsShown) {
        showHint("Сначала выберите строку журнала.", true);
        return;
    }

    ShiftSession& session = ctx->shift.session;
    int lineNumber = session.getJournal().lines[row].number;
    try {
        session.addMark(lineNumber, type);
        paintRow(row);
        scheduleFit();
        showHint("Строка " + QString::number(lineNumber) + " отмечена: " + qs(incidentTypeName(type)), false);
    } catch (const AppError& e) {
        showHint(qs(e.what()), true);
    }
    updateLabels();
    updateButtons();
}

void GamePage::togglePause() {
    if (!ctx->shift.training) {
        return;
    }
    paused = !paused;
    pauseButton->setText(paused ? "Продолжить" : "Пауза");
    showHint(paused ? "Пауза. Время остановлено." : "Клавиши 1-6: причина.  Пробел: пауза.", false);
}

void GamePage::askFinish() {
    bool sure = Theme::askQuestion(this, "Завершить смену",
        "Завершить смену досрочно? Инциденты, которые вы не нашли, будут засчитаны как пропущенные.");
    if (sure) {
        ctx->shift.session.advance(0);
        finishShift();
    }
}

void GamePage::finishShift() {
    timer->stop();
    ctx->finishShift();
    emit navigate(PAGE_RESULT);
}
