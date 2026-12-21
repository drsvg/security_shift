#include "result_page.h"
#include "assets.h"
#include "theme.h"
#include "scenario.h"
#include "app_error.h"
#include <QFrame>
#include <QHBoxLayout>
#include <QVBoxLayout>
using namespace std;

static QString dotLine(const QString& name, const QString& value) {
    const int WIDTH = 46;
    int dots = WIDTH - name.length() - value.length() - 2;
    if (dots < 3) {
        dots = 3;
    }
    return name + " " + QString(dots, '.') + " " + value;
}

static QString typeOrDash(int type) {
    return type == 0 ? QString("-") : qs(incidentTypeName(type));
}

ResultPage::ResultPage(AppContext* context, QWidget* parent)
    : Page("bg_results", parent), ctx(context) {

    QFrame* panel = new QFrame();
    panel->setObjectName("panel");
    panel->setFixedWidth(900);

    titleLabel = new QLabel();
    titleLabel->setObjectName("title");
    titleLabel->setAlignment(Qt::AlignCenter);
    rankLabel = new QLabel();
    rankLabel->setObjectName("subtitle");
    rankLabel->setAlignment(Qt::AlignCenter);
    rankIcon = new QLabel();
    rankIcon->setAlignment(Qt::AlignCenter);

    QFrame* line = new QFrame();
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet("color: " + COLOR_DIM + ";");

    seedLabel = new QLabel();
    seedLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

    groupOne = new QLabel();
    groupTwo = new QLabel();
    groupOne->setStyleSheet("line-height: 160%;");
    QVBoxLayout* stats = new QVBoxLayout();
    stats->setSpacing(22);
    stats->addWidget(groupOne);
    stats->addWidget(groupTwo);
    stats->addStretch();
	
    saveButton = new QPushButton("Сохранить\nрезультаты");
    saveButton->setIcon(Assets::icon("save"));
    saveButton->setIconSize(QSize(56, 56));
    saveButton->setFixedSize(190, 150);
    saveButton->setCursor(Qt::PointingHandCursor);
    statusLabel = new QLabel();
    statusLabel->setObjectName("hint");
    statusLabel->setWordWrap(true);
    statusLabel->setFixedWidth(190);
    statusLabel->setAlignment(Qt::AlignHCenter | Qt::AlignTop);

    QVBoxLayout* right = new QVBoxLayout();
    right->addWidget(saveButton);
    right->addWidget(statusLabel);
    right->addStretch();

    QHBoxLayout* middle = new QHBoxLayout();
    middle->addLayout(stats, 1);
    middle->addLayout(right);

    reviewButton = new QPushButton("Разбор смены");
    reviewButton->setIcon(Assets::icon("review"));
    exitButton = new QPushButton("Выход");
    exitButton->setIcon(Assets::icon("exit"));
    reviewButton->setMinimumHeight(46);
    exitButton->setMinimumHeight(46);
    reviewButton->setMinimumWidth(240);
    exitButton->setMinimumWidth(240);
    reviewButton->setCursor(Qt::PointingHandCursor);
    exitButton->setCursor(Qt::PointingHandCursor);

    QHBoxLayout* bottom = new QHBoxLayout();
    bottom->addStretch();
    bottom->addWidget(reviewButton);
    bottom->addSpacing(16);
    bottom->addWidget(exitButton);
    bottom->addStretch();

    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(36, 26, 36, 26);
    layout->setSpacing(12);
    layout->addWidget(titleLabel);
    layout->addWidget(rankIcon);
    layout->addWidget(rankLabel);
    layout->addWidget(line);
    layout->addWidget(seedLabel);
    layout->addSpacing(6);
    layout->addLayout(middle);
    layout->addSpacing(6);
    layout->addLayout(bottom);

    placeInCenter(panel);

    connect(saveButton, &QPushButton::clicked, this, &ResultPage::save);
    connect(reviewButton, &QPushButton::clicked, this, [this]() { emit navigate(PAGE_REVIEW); });
    connect(exitButton, &QPushButton::clicked, this, &ResultPage::leave);
}

void ResultPage::onShow() {
    const ShiftData& shift = ctx->shift;
    const ShiftResult& r = shift.result;

    titleLabel->setText(shift.training ? "ТРЕНИРОВКА ЗАВЕРШЕНА" : "СМЕНА ЗАВЕРШЕНА");
    rankLabel->setText("Звание: " + qs(r.rank) + "   ·   " + QString::number(r.percent) + "% от максимума очков");

    QPixmap icon = Assets::pixmap("rank_" + QString::number(rankLevel(r.percent)));
    rankIcon->setVisible(!icon.isNull());
    if (!icon.isNull()) {
        rankIcon->setPixmap(icon.scaledToHeight(72, Qt::SmoothTransformation));
    }

    seedLabel->setText("Seed: " + QString::number(shift.settings.seed)
                       + "     (введите его при запуске, чтобы повторить смену)");

    QString delay = r.found > 0 ? QString::number(r.avgDelaySec, 'f', 1).replace('.', ',') + " с" : QString("-");
    QStringList one;
    one << dotLine("Найдено инцидентов", QString::number(r.found))
        << dotLine("Пропущено", QString::number(r.missed))
        << dotLine("Ложных тревог", QString::number(r.falseAlarms))
        << dotLine("Точность / полнота", QString::number(r.precision) + "% / " + QString::number(r.recall) + "%");
    QStringList two;
    two << dotLine("Среднее время реакции", delay)
        << dotLine("Очки", QString::number(r.score))
        << dotLine("Лучший тип", typeOrDash(r.bestType))
        << dotLine("Хуже всего", typeOrDash(r.worstType));
    groupOne->setText(one.join("\n"));
    groupTwo->setText(two.join("\n"));

    statusLabel->setStyleSheet("");
    statusLabel->setText("");
    updateSaveButton();
}

void ResultPage::updateSaveButton() {
    const ShiftData& shift = ctx->shift;
    if (shift.training) {
        saveButton->setEnabled(false);
        saveButton->setText("Не сохраняется");
        saveButton->setToolTip("Результаты тренировки не сохраняются");
        statusLabel->setText("Тренировочные смены в протокол не записываются.");
    } else if (shift.saved) {
        saveButton->setEnabled(false);
        saveButton->setText("Сохранено");
    } else {
        saveButton->setEnabled(true);
        saveButton->setText("Сохранить\nрезультаты");
        saveButton->setToolTip("");
    }
}

void ResultPage::save() {
    try {
        ctx->saveShiftResult();
        statusLabel->setStyleSheet("color: " + COLOR_GREEN + ";");
        statusLabel->setText("Результаты записаны в протокол.");
    } catch (const AppError& e) {
        statusLabel->setStyleSheet("color: " + COLOR_RED + ";");
        statusLabel->setText(qs(e.what()));
    }
    updateSaveButton();
}

void ResultPage::leave() {
    if (!ctx->shift.training && !ctx->shift.saved) {
        bool sure = Theme::askQuestion(this, "Выход",
            "Результаты не сохранены. Выйти без сохранения?");
        if (!sure) {
            return;
        }
    }
    emit navigate(PAGE_MENU);
}
