#ifndef OURPAINT_UI_APPLICATIONLOGGER_H
#define OURPAINT_UI_APPLICATIONLOGGER_H

#include <QFile>
#include <QLoggingCategory>
#include <QMutex>
#include <QString>

#include <exception>
#include <memory>
#include <streambuf>

class QObject;

namespace UI {
    enum class LogLevel {
        Debug,
        Info,
        Warning,
        Error,
        Fatal
    };

    enum class LogCategory {
        General,
        Startup,
        UI,
        Rendering,
        Settings,
        Documents,
        Input,
        Performance,
        Notifications,
        StandardOutput,
        StandardError,
        Exceptions
    };

    class ApplicationLogger final {
    public:
        ApplicationLogger();
        ~ApplicationLogger();

        ApplicationLogger(const ApplicationLogger&) = delete;
        ApplicationLogger& operator=(const ApplicationLogger&) = delete;

        bool install();
        QString logFilePath() const;

        static void write(LogLevel level, LogCategory category,
                          const QObject *source, const QString& message);
        static void write(LogLevel level, const QString& category,
                          const QObject *source, const QString& message);

    private:
        class TeeBuffer;

        static void qtMessageHandler(QtMsgType type, const QMessageLogContext& context,
                                     const QString& message);
        static void terminateHandler();
        void writeRecord(LogLevel level, const QString& category,
                         const QString& widgetName, const QString& message);
        bool rotateLogFile(QString& errorMessage);
        void reportFileFailure(const QString& message);
        void reportRotationWarning(const QString& message);

        QFile logFile_;
        QMutex mutex_;
        QString logFilePath_;
        QtMessageHandler previousQtMessageHandler_{nullptr};
        std::terminate_handler previousTerminateHandler_{nullptr};
        std::streambuf *previousCoutBuffer_{nullptr};
        std::streambuf *previousCerrBuffer_{nullptr};
        std::streambuf *previousClogBuffer_{nullptr};
        std::unique_ptr<TeeBuffer> coutBuffer_;
        std::unique_ptr<TeeBuffer> cerrBuffer_;
        std::unique_ptr<TeeBuffer> clogBuffer_;
        bool installed_{false};
        bool fileFailureReported_{false};
        bool rotationWarningReported_{false};
    };

    class LogContextScope final {
    public:
        LogContextScope(LogCategory category, const QObject *source);
        LogContextScope(const QString& category, const QObject *source);
        ~LogContextScope();

        LogContextScope(const LogContextScope&) = delete;
        LogContextScope& operator=(const LogContextScope&) = delete;

    private:
        QString previousCategory_;
        QString previousWidgetName_;
    };
}

#endif // OURPAINT_UI_APPLICATIONLOGGER_H
