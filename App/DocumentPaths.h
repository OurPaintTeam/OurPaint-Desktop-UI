#ifndef OURPAINT_APP_DOCUMENTPATHS_H
#define OURPAINT_APP_DOCUMENTPATHS_H

#include <QString>

namespace AppUI::DocumentPaths {
    QString readableProject(const QString& path);
    QString readableScript(const QString& path);
    bool isWritableProject(const QString& path);
    QString projectDestination(const QString& path);
}

#endif // OURPAINT_APP_DOCUMENTPATHS_H
