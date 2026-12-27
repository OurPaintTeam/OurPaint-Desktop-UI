#include "FileSelection.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QPointer>
#include <QStandardPaths>
#include <QUuid>
#include <utility>

#include "../Diagnostics/ApplicationLogger.h"
#include "../Localization/TranslationManager.h"

namespace UI::Detail {
void FileSelection::setDirectories(const QString &projects, const QString &scripts) {
    projectsDirectory_ = projects;
    scriptsDirectory_ = scripts;
}

void FileSelection::choose(QWidget *owner, ActionId id, std::function<void(const QString &)> selected) {
    const bool project = id == ActionId::OpenDocumentFile;
    const auto filter = TranslationManager::translatedText(project ? TextId::ProjectFileFilter : TextId::ScriptFileFilter);
#ifdef OURPAINT_WASM
    QFileDialog::getOpenFileContent(
        filter,
        [self = QPointer<FileSelection>(this), selected = std::move(selected)](const QString &fileName, const QByteArray &contents) {
            if (!self || fileName.isEmpty()) {
                return;
            }
            const auto path = self->createTemporaryFileCopy(QFileInfo(fileName).fileName(), contents);
            if (!path.isEmpty()) {
                selected(path);
            }
        },
        owner);
#else
    QString directory = project ? projectsDirectory_ : scriptsDirectory_;
    if (directory.isEmpty() || !QDir(directory).exists()) {
        directory = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        if (directory.isEmpty() || !QDir(directory).exists()) {
            directory = QDir::homePath();
        }
    }
    const auto title = TranslationManager::translatedText(project ? TextId::OpenProjectTitle : TextId::OpenScriptTitle);
    const auto path = QFileDialog::getOpenFileName(owner, title, directory, filter);
    if (!path.isEmpty()) {
        selected(path);
    }
#endif
}

QString FileSelection::droppedProject(const QString &path) {
#ifdef OURPAINT_WASM
    QFile file(path);
    if (file.open(QIODevice::ReadOnly)) {
        const auto contents = file.readAll();
        if (file.error() == QFile::NoError) {
            return createTemporaryFileCopy(QFileInfo(path).fileName(), contents);
        }
    }
    ApplicationLogger::write(LogLevel::Warning, LogCategory::Documents, this, QStringLiteral("Could not read the dropped project file."));
    return {};
#else
    return path;
#endif
}

#ifdef OURPAINT_WASM
QString FileSelection::createTemporaryFileCopy(const QString &fileName, const QByteArray &contents) {
    if (!importedFilesDirectory_.isValid() || fileName.isEmpty() || fileName == QStringLiteral(".") || fileName == QStringLiteral("..") ||
        fileName.contains(QChar::Null) || fileName.contains(QLatin1Char('/')) || fileName.contains(QLatin1Char('\\'))) {
        ApplicationLogger::write(LogLevel::Warning, LogCategory::General, this, QStringLiteral("Could not prepare the selected file."));
        return {};
    }

    const QString fileDirectory = QDir(importedFilesDirectory_.path()).filePath(QUuid::createUuid().toString(QUuid::WithoutBraces));
    if (!QDir().mkpath(fileDirectory)) {
        ApplicationLogger::write(LogLevel::Warning, LogCategory::General, this, QStringLiteral("Could not prepare the selected file."));
        return {};
    }

    const QString filePath = QDir(fileDirectory).filePath(fileName);
    QFile fileCopy(filePath);
    if (!fileCopy.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        QDir().rmdir(fileDirectory);
        ApplicationLogger::write(LogLevel::Warning, LogCategory::General, this, QStringLiteral("Could not store the selected file."));
        return {};
    }
    if (fileCopy.write(contents) != contents.size() || !fileCopy.flush()) {
        fileCopy.close();
        QFile::remove(filePath);
        QDir().rmdir(fileDirectory);
        ApplicationLogger::write(LogLevel::Warning, LogCategory::General, this, QStringLiteral("Could not store the selected file."));
        return {};
    }

    fileCopy.close();
    return filePath;
}
#endif

}  // namespace UI::Detail
