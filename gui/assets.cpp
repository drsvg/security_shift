#include "assets.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QMap>
using namespace std;

QString Assets::folder() {
    QStringList candidates;
    candidates << QCoreApplication::applicationDirPath() + "/assets"
               << QDir::currentPath() + "/assets"
               << QCoreApplication::applicationDirPath() + "/../assets";
    for (int i = 0; i < candidates.size(); i++) {
        if (QDir(candidates[i]).exists()) {
            return candidates[i];
        }
    }
    return "";
}

QPixmap Assets::pixmap(const QString& name) {
    static QMap<QString, QPixmap> cache;
    if (cache.contains(name)) {
        return cache[name];
    }

    QPixmap result;
    QString dir = folder();
    if (!dir.isEmpty()) {
        QString path = dir + "/" + name + ".png";
        if (QFile::exists(path)) {
            result.load(path);
        }
    }
    cache[name] = result;
    return result;
}

QIcon Assets::icon(const QString& name) {
    QPixmap p = pixmap(name);
    if (p.isNull()) {
        return QIcon();
    }
    return QIcon(p);
}
