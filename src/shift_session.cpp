#include "shift_session.h"
#include "app_error.h"
using namespace std;

ShiftSession::ShiftSession()
    : elapsedMs(0), visibleCount(0), started(false), finished(false) {
}

void ShiftSession::reset(const Journal& newJournal) {
    journal = newJournal;
    marks.clear();
    lineMarked.assign(journal.lines.size() + 1, false);
    lineType.assign(journal.lines.size() + 1, 0);
    elapsedMs = 0;
    visibleCount = 0;
    started = true;
    finished = false;
}

bool ShiftSession::isStarted() const {
    return started;
}

const Journal& ShiftSession::getJournal() const {
    return journal;
}

void ShiftSession::advance(int deltaMs) {
    if (!started || finished || deltaMs <= 0) {
        return;
    }
    elapsedMs += deltaMs;

    int limit = journal.settings.durationSec * 1000;
    if (elapsedMs >= limit) {
        elapsedMs = limit;
        finished = true;
    }

    int total = static_cast<int>(journal.lines.size());
    while (visibleCount < total && journal.lines[visibleCount].timeSec * 1000 <= elapsedMs) {
        visibleCount++;
    }
}

int ShiftSession::elapsedMs_() const {
    return elapsedMs;
}

int ShiftSession::elapsedSec() const {
    return elapsedMs / 1000;
}

int ShiftSession::remainingSec() const {
    int left = journal.settings.durationSec - elapsedMs / 1000;
    if (elapsedMs % 1000 != 0) {
        left--;   
    }
    return left < 0 ? 0 : left;
}

bool ShiftSession::isFinished() const {
    return finished;
}

int ShiftSession::visibleLineCount() const {
    return visibleCount;
}

bool ShiftSession::isMarked(int lineNumber) const {
    if (lineNumber < 1 || lineNumber >= static_cast<int>(lineMarked.size())) {
        return false;
    }
    return lineMarked[lineNumber];
}

int ShiftSession::markedType(int lineNumber) const {
    if (!isMarked(lineNumber)) {
        return 0;
    }
    return lineType[lineNumber];
}

const vector<Mark>& ShiftSession::getMarks() const {
    return marks;
}

void ShiftSession::addMark(int lineNumber, int type) {
    if (finished) {
        throw ValidationError("Смена уже завершена");
    }
    if (lineNumber < 1 || lineNumber > visibleCount) {
        throw ValidationError("Эта строка ещё не появилась в журнале");
    }
    if (type < 1 || type > TYPE_COUNT) {
        throw ValidationError("Неизвестная причина отметки");
    }
    if (lineMarked[lineNumber]) {
        throw ValidationError("Эта строка уже отмечена");
    }

    Mark m;
    m.lineNumber = lineNumber;
    m.chosenType = type;
    m.timeSec = elapsedMs / 1000;
    marks.push_back(m);
    lineMarked[lineNumber] = true;
    lineType[lineNumber] = type;
}

ShiftResult ShiftSession::finish() {
    if (!started) {
        throw ValidationError("Смена не начата");
    }
    finished = true;
    return evaluateShift(journal, marks);
}
