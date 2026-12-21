#include "review_page.h"
#include "theme.h"
#include "scenario.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
using namespace std;

static QString colored(const QString& color, const QString& text) {
    return "<span style='color:" + color + ";'>" + text.toHtmlEscaped() + "</span>";
}

ReviewPage::ReviewPage(AppContext* context, QWidget* parent)
    : Page("bg_results", parent), ctx(context) {

    QLabel* title = new QLabel("РАЗБОР СМЕНЫ");
    title->setObjectName("title");

    browser = new QTextBrowser();
    browser->setOpenLinks(false);

    QPushButton* backButton = new QPushButton("Назад к итогам");
    backButton->setMinimumHeight(46);
    backButton->setCursor(Qt::PointingHandCursor);
    connect(backButton, &QPushButton::clicked, this, [this]() { emit navigate(PAGE_RESULT); });

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(80, 30, 80, 30);
    layout->setSpacing(14);
    layout->addWidget(title);
    layout->addWidget(browser, 1);
    layout->addWidget(backButton, 0, Qt::AlignHCenter);
}

void ReviewPage::onShow() {
    const Journal& journal = ctx->shift.session.getJournal();
    const ShiftResult& result = ctx->shift.result;
    const vector<Mark>& marks = ctx->shift.session.getMarks();

    QString html;

    html += "<h3 style='color:" + COLOR_GREEN + ";'>Инциденты</h3>";
    for (size_t i = 0; i < journal.incidents.size(); i++) {
        const Incident& inc = journal.incidents[i];
        const IncidentReport& rep = result.reports[i];

        QString color = COLOR_RED;
        if (rep.found) {
            color = rep.correctReason ? COLOR_GREEN : COLOR_AMBER;
        }

        int first = inc.lineNumbers.front();
        int last = inc.lineNumbers.back();
        QString title = "Инцидент №" + QString::number(inc.number) + "  ·  " + qs(inc.name)
                        + "  ·  " + qs(incidentTypeName(inc.type));
        html += "<p>" + colored(color, title) + "<br>";
        QString where = (first == last)
            ? "Строка журнала " + QString::number(first)
            : "Строки журнала с " + QString::number(first) + " по " + QString::number(last)
              + " (" + QString::number(inc.lineNumbers.size()) + " шт.)";
        html += colored(COLOR_DIM, where + ", заметен с " + qs(formatLineTime(inc.visibleTimeSec))
                        + ", глубина " + QString::number(inc.depth)) + "<br>";

        QString verdict;
        if (!rep.found) {
            verdict = "Пропущен: " + QString::number(rep.points) + " очков";
        } else if (rep.correctReason) {
            verdict = "Найден, причина названа верно. Реакция " + QString::number(rep.delaySec)
                      + " с, +" + QString::number(rep.points) + " очков";
        } else {
            verdict = "Найден, но причина названа неверно: вы выбрали «" + qs(incidentTypeName(rep.chosenType))
                      + "». Реакция " + QString::number(rep.delaySec) + " с, +" + QString::number(rep.points)
                      + " очков";
        }
        html += colored(color, verdict) + "<br>";
        html += colored(COLOR_GREEN, qs(inc.explanation)) + "</p>";
    }

    html += "<h3 style='color:" + COLOR_GREEN + ";'>Ложные тревоги</h3>";
    if (result.falseLines.empty()) {
        html += colored(COLOR_GREEN, "Ложных тревог не было.");
    }
    for (size_t i = 0; i < result.falseLines.size(); i++) {
        int number = result.falseLines[i];
        const LogLine& line = journal.lines[number - 1];

        int chosen = 0;
        for (size_t m = 0; m < marks.size(); m++) {
            if (marks[m].lineNumber == number) {
                chosen = marks[m].chosenType;
            }
        }

        QString why = line.benign ? "безобидная странность: похоже на атаку, но это обычная работа"
                                  : "обычное событие";
        html += "<p>" + colored(COLOR_AMBER, "Строка " + QString::number(number) + " (" + qs(formatLineTime(line.timeSec))
                                + "): " + qs(line.message)) + "<br>";
        html += colored(COLOR_DIM, "Вы выбрали «" + qs(incidentTypeName(chosen)) + "». Это " + why + ". Штраф "
                        + QString::number(PENALTY_FALSE_ALARM) + " очков.") + "</p>";
    }

    browser->setHtml(html);
    browser->moveCursor(QTextCursor::Start);
}
