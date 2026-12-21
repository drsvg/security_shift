#ifndef ASSETS_H
#define ASSETS_H

#include <QString>
#include <QPixmap>
#include <QIcon>
using namespace std;

namespace Assets {
    QString folder();                        
    QPixmap pixmap(const QString& name);  
    QIcon icon(const QString& name);
}

#endif
