#include "DocumentPaths.h"

#include <QDir>
#include <QFileInfo>

namespace {
    bool isLocalPath(const QString& path) {
        return !path.isEmpty() && !path.contains(QChar::Null) &&
               !QDir::fromNativeSeparators(path).startsWith(QStringLiteral("//")) &&
               !path.startsWith(QStringLiteral("\\")) && QDir::isAbsolutePath(path) &&
               !path.startsWith(QLatin1Char(':'));
    }

    QString readableFile(const QString& path, const QString& extension) {
        if (!isLocalPath(path)) {
            return {};
        }
        const QFileInfo file(path);
        if (file.suffix().compare(extension, Qt::CaseInsensitive) != 0 ||
            !file.isFile() || !file.isReadable()) {
            return {};
        }
        const QString canonical = file.canonicalFilePath();
        if (!isLocalPath(canonical) || QFileInfo(canonical).suffix().compare(extension, Qt::CaseInsensitive) != 0) {
            return {};
        }
        return canonical;
    }
}

QString AppUI::DocumentPaths::readableProject(const QString& path) {
    return readableFile(path, QStringLiteral("ourp"));
}

QString AppUI::DocumentPaths::readableScript(const QString& path) {
    return readableFile(path, QStringLiteral("txt"));
}

bool AppUI::DocumentPaths::isWritableProject(const QString& path) {
    if (!isLocalPath(path)) {
        return false;
    }
    const QFileInfo target(path);
    const QFileInfo directory(target.absolutePath());
    return target.suffix().compare(QStringLiteral("ourp"), Qt::CaseInsensitive) == 0 &&
           directory.isDir() && directory.isWritable() && !target.isSymLink() &&
           (!target.exists() || (target.isFile() && target.isWritable()));
}

QString AppUI::DocumentPaths::projectDestination(const QString& path) {
    QString candidate = path.trimmed();
    if (candidate.isEmpty() || candidate.contains(QChar::Null)) {
        return {};
    }

    if (QFileInfo(candidate).suffix().isEmpty()) {
        candidate.append(QStringLiteral(".ourp"));
    }
    if (!isWritableProject(candidate)) {
        return {};
    }
    return QDir::cleanPath(QFileInfo(candidate).absoluteFilePath());
}
