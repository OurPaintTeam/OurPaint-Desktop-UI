#ifndef OURPAINT_UI_APPLICATIONLOGGER_H
#define OURPAINT_UI_APPLICATIONLOGGER_H

#ifndef OURPAINT_WASM
#include <QFile>
#endif
#include <QLoggingCategory>
#include <QMutex>
#include <QString>
#include <exception>
#include <memory>
#include <streambuf>

class QObject;
#ifndef OURPAINT_WASM
class QLockFile;
#endif

namespace UI {
enum class LogLevel { Debug, Info, Warning, Error, Fatal };

enum class LogCategory { General, Startup, UI, Rendering, Settings, Documents, Input, Performance, Notifications, StandardOutput, StandardError, Exceptions };

class ApplicationLogger final {
public:
    ApplicationLogger();
    ~ApplicationLogger();

    ApplicationLogger(const ApplicationLogger&) = delete;
    ApplicationLogger& operator=(const ApplicationLogger&) = delete;

    bool install();
    QString logFilePath() const;

    static void write(LogLevel level, LogCategory category, const QObject* source, const QString& message);
    static void write(LogLevel level, const QString& category, const QObject* source, const QString& message);

private:
    friend class ApplicationLoggerTests;
    class TeeBuffer;

    bool installInDirectories(const QString& logDirectory, const QString& fallbackDirectory);

    static void qtMessageHandler(QtMsgType type, const QMessageLogContext& context, const QString& message);
    static void terminateHandler();
    void writeRecord(LogLevel level, const QString& category, const QString& widgetName, const QString& message);
#ifndef OURPAINT_WASM
    bool openLogSession(const QString& directoryPath);
    bool rotateLogFile(QString& errorMessage);
    void reportFileFailure(const QString& message);
    void reportRotationWarning(const QString& message);

    std::unique_ptr<QLockFile> logSessionLock_;
    QFile logFile_;
#endif
    QMutex mutex_;
    QString logFilePath_;
    QtMessageHandler previousQtMessageHandler_{nullptr};
    std::terminate_handler previousTerminateHandler_{nullptr};
    std::streambuf* previousCoutBuffer_{nullptr};
    std::streambuf* previousCerrBuffer_{nullptr};
    std::streambuf* previousClogBuffer_{nullptr};
    std::unique_ptr<TeeBuffer> coutBuffer_;
    std::unique_ptr<TeeBuffer> cerrBuffer_;
    std::unique_ptr<TeeBuffer> clogBuffer_;
    bool installed_{false};
    bool fileFailureReported_{false};
    bool rotationWarningReported_{false};
};

class LogContextScope final {
public:
    LogContextScope(LogCategory category, const QObject* source);
    LogContextScope(const QString& category, const QObject* source);
    ~LogContextScope();

    LogContextScope(const LogContextScope&) = delete;
    LogContextScope& operator=(const LogContextScope&) = delete;

private:
    QString previousCategory_;
    QString previousWidgetName_;
};
}  // namespace UI

#endif  // OURPAINT_UI_APPLICATIONLOGGER_H
