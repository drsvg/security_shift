#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include "main_window.h"
#include "theme.h"
#include "app_error.h"
using namespace std;

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setFont(Theme::baseFont());
    app.setStyleSheet(Theme::styleSheet());

    QString dataDir = QCoreApplication::applicationDirPath() + "/data";
    QDir().mkpath(dataDir);

    try {
        AppContext ctx(dataDir.toStdString());
        ctx.prepareFiles();

        MainWindow window(&ctx);
        window.showMaximized();
        return app.exec();
    } catch (const AppError& e) {
        Theme::showMessage(nullptr, "Ошибка запуска",
                           QString("Не удалось открыть файлы данных. Файлы не изменены.\n\n") + qs(e.what()));
        return 1;
    }
}
