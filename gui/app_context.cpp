#include "app_context.h"
#include "default_scenarios.h"
#include "query.h"
#include "result.h"
#include "app_error.h"
#include <cstring>
using namespace std;

AppContext::AppContext(const string& dataDir)
    : scenarios(dataDir + "/scenarios.bin"),
      pack(dataDir + "/pack.bin"),
      users(dataDir + "/users.bin"),
      results(dataDir + "/results.bin"),
      auth(users),
      loggedIn(false) {
    memset(&currentUser, 0, sizeof(currentUser));
}

void AppContext::prepareFiles() {
    scenarios.createIfMissing();
    users.createIfMissing();
    results.createIfMissing();

    if (scenarios.count() == 0) {
        fillDefaultScenarios(scenarios);
    }
    users.count();
    results.count();

    if (pack.exists()) {
        pack.count();
    }
}

bool AppContext::packReady() const {
    return pack.exists() && pack.count() > 0;
}

void AppContext::startShift(const ShiftSettings& settings, bool training, bool usePack) {
    if (usePack && !packReady()) {
        throw ValidationError("Пакет смены ещё не создан или пуст");
    }
    const ScenarioFile& source = usePack ? pack : scenarios;
    vector<Scenario> all = loadScenarios(source, ScenarioFilter());
    Journal journal = generateJournal(all, settings);

    shift.settings = settings;
    shift.training = training;
    shift.usedPack = usePack;
    shift.scenarioCount = source.count();
    shift.session.reset(journal);
    shift.result = ShiftResult();
    shift.hasResult = false;
    shift.saved = false;
    shift.endTimestamp = 0;
}

void AppContext::finishShift() {
    shift.result = shift.session.finish();
    shift.endTimestamp = currentTimestamp();
    shift.hasResult = true;
    shift.saved = false;
}

void AppContext::saveShiftResult() {
    if (!shift.hasResult) {
        throw ValidationError("Смена ещё не завершена");
    }
    if (shift.training) {
        throw ValidationError("Результаты тренировки не сохраняются");
    }
    if (shift.saved) {
        throw ValidationError("Результаты этой смены уже сохранены");
    }
    ResultRecord record = makeResultRecord(string(currentUser.login), shift.endTimestamp,
                                           shift.settings, shift.scenarioCount, shift.result);
    record.usedPack = shift.usedPack ? 1 : 0;
    results.add(record);
    shift.saved = true;
}
