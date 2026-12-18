#include "ApplicationLogger.h"

#include <QObject>
#include <utility>

#ifdef OURPAINT_WASM
#include <QDebug>
#else
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QScopedValueRollback>
#include <QLoggingCategory>
#include <QMutexLocker>
#include <QStandardPaths>

#include <cstdlib>
#include <cstdio>
#include <iostream>
#include <mutex>
#include <string>
#endif

namespace {
    struct ThreadLogContext {
        QString category;
        QString widgetName;
    };

    thread_local ThreadLogContext THREAD_LOG_CONTEXT;

#ifndef OURPAINT_WASM
    constexpr std::size_t MAX_PENDING_BYTES = 16 * 1024;
    constexpr qint64 MAX_LOG_FILE_SIZE_BYTES = 5 * 1024 * 1024;
    constexpr qsizetype MAX_LOG_RECORD_SIZE_BYTES = 64 * 1024;
    const QByteArray LOG_RECORD_TRUNCATION_MARKER = QByteArrayLiteral("...[record truncated]\n");
    std::recursive_mutex LOGGER_LIFETIME;
    UI::ApplicationLogger *ACTIVE_LOGGER = nullptr;
    thread_local bool WRITING_RECORD = false;
    thread_local bool FORWARDING_QT_MESSAGE = false;
#endif

    QString sourceName(const QObject *source) {
        if (!source) {
            return {};
        }
        const QString name = source->objectName();
        return name.isEmpty() ? QString::fromLatin1(source->metaObject()->className()) : name;
    }

    QString levelName(const UI::LogLevel level) {
        switch (level) {
        case UI::LogLevel::Debug:
            return QStringLiteral("DEBUG");
        case UI::LogLevel::Info:
            return QStringLiteral("INFO");
        case UI::LogLevel::Warning:
            return QStringLiteral("WARNING");
        case UI::LogLevel::Error:
            return QStringLiteral("ERROR");
        case UI::LogLevel::Fatal:
            return QStringLiteral("FATAL");
        }
        return QStringLiteral("INFO");
    }

    QString categoryName(const UI::LogCategory category) {
        switch (category) {
        case UI::LogCategory::General:
            return QStringLiteral("general");
        case UI::LogCategory::Startup:
            return QStringLiteral("startup");
        case UI::LogCategory::UI:
            return QStringLiteral("ui");
        case UI::LogCategory::Rendering:
            return QStringLiteral("rendering");
        case UI::LogCategory::Settings:
            return QStringLiteral("settings");
        case UI::LogCategory::Documents:
            return QStringLiteral("documents");
        case UI::LogCategory::Input:
            return QStringLiteral("input");
        case UI::LogCategory::Performance:
            return QStringLiteral("performance");
        case UI::LogCategory::Notifications:
            return QStringLiteral("notifications");
        case UI::LogCategory::StandardOutput:
            return QStringLiteral("stdout");
        case UI::LogCategory::StandardError:
            return QStringLiteral("stderr");
        case UI::LogCategory::Exceptions:
            return QStringLiteral("exceptions");
        }
        return QStringLiteral("general");
    }

#ifndef OURPAINT_WASM
    UI::LogLevel levelForQtMessage(const QtMsgType type) {
        switch (type) {
        case QtDebugMsg:
            return UI::LogLevel::Debug;
        case QtInfoMsg:
            return UI::LogLevel::Info;
        case QtWarningMsg:
            return UI::LogLevel::Warning;
        case QtCriticalMsg:
            return UI::LogLevel::Error;
        case QtFatalMsg:
            return UI::LogLevel::Fatal;
        }
        return UI::LogLevel::Info;
    }

    QByteArray encodeBoundedRecord(const QString& line) {
        QByteArray bytes = line.toUtf8();
        if (bytes.size() <= MAX_LOG_RECORD_SIZE_BYTES) {
            return bytes;
        }

        const qsizetype maximumPrefixBytes = MAX_LOG_RECORD_SIZE_BYTES - LOG_RECORD_TRUNCATION_MARKER.size();
        qsizetype lowerBound = 0;
        qsizetype upperBound = line.size();
        while (lowerBound < upperBound) {
            const qsizetype middle = lowerBound + (upperBound - lowerBound + 1) / 2;
            if (line.left(middle).toUtf8().size() <= maximumPrefixBytes) {
                lowerBound = middle;
            } else {
                upperBound = middle - 1;
            }
        }
        if (lowerBound > 0 && lowerBound < line.size() &&
            line.at(lowerBound - 1).isHighSurrogate() && line.at(lowerBound).isLowSurrogate()) {
            --lowerBound;
        }

        bytes = line.left(lowerBound).toUtf8();
        bytes.append(LOG_RECORD_TRUNCATION_MARKER);
        return bytes;
    }
#endif
}

#ifndef OURPAINT_WASM
class UI::ApplicationLogger::TeeBuffer final : public std::streambuf {
public:
    TeeBuffer(ApplicationLogger& logger, std::streambuf *originalBuffer,
              const LogCategory category)
        : logger_(logger), originalBuffer_(originalBuffer), category_(category) {
    }

    void flushPending() {
        std::lock_guard lock(mutex_);
        if (pending_.empty()) {
            return;
        }
        logger_.writeRecord(LogLevel::Info, categoryName(category_),
                            THREAD_LOG_CONTEXT.widgetName,
                            QString::fromUtf8(pending_.data(), static_cast<qsizetype>(pending_.size())));
        pending_.clear();
    }

protected:
    int_type overflow(const int_type character) override {
        if (traits_type::eq_int_type(character, traits_type::eof())) {
            return traits_type::not_eof(character);
        }
        const char byte = traits_type::to_char_type(character);
        const int_type result = originalBuffer_ ? originalBuffer_->sputc(byte) : character;
        append(&byte, 1);
        return result;
    }

    std::streamsize xsputn(const char *data, const std::streamsize size) override {
        if (!data || size <= 0) {
            return 0;
        }
        const std::streamsize written = originalBuffer_ ? originalBuffer_->sputn(data, size) : size;
        append(data, size);
        return written;
    }

    int sync() override {
        return originalBuffer_ ? originalBuffer_->pubsync() : 0;
    }

private:
    void append(const char *data, const std::streamsize size) {
        if (FORWARDING_QT_MESSAGE || WRITING_RECORD) {
            return;
        }
        std::lock_guard lock(mutex_);
        for (std::streamsize index = 0; index < size; ++index) {
            const char character = data[index];
            if (character != '\n') {
                pending_.push_back(character);
                if (pending_.size() < MAX_PENDING_BYTES) {
                    continue;
                }
            }
            if (!pending_.empty() && pending_.back() == '\r') {
                pending_.pop_back();
            }
            logger_.writeRecord(category_ == LogCategory::StandardError ? LogLevel::Warning : LogLevel::Info,
                                categoryName(category_), THREAD_LOG_CONTEXT.widgetName,
                                QString::fromUtf8(pending_.data(), static_cast<qsizetype>(pending_.size())));
            pending_.clear();
        }
    }

    ApplicationLogger& logger_;
    std::streambuf *originalBuffer_{nullptr};
    LogCategory category_;
    std::mutex mutex_;
    std::string pending_;
};

UI::ApplicationLogger::ApplicationLogger() = default;

UI::ApplicationLogger::~ApplicationLogger() {
    std::lock_guard lock(LOGGER_LIFETIME);
    if (!installed_) {
        return;
    }

    std::cout.flush();
    std::cerr.flush();
    std::clog.flush();
    coutBuffer_->flushPending();
    cerrBuffer_->flushPending();
    clogBuffer_->flushPending();

    std::cout.rdbuf(previousCoutBuffer_);
    std::cerr.rdbuf(previousCerrBuffer_);
    std::clog.rdbuf(previousClogBuffer_);
    qInstallMessageHandler(previousQtMessageHandler_);
    std::set_terminate(previousTerminateHandler_);
    ACTIVE_LOGGER = nullptr;
    logFile_.flush();
}

bool UI::ApplicationLogger::install() {
    std::lock_guard lock(LOGGER_LIFETIME);
    if (installed_) {
        return logFile_.isOpen();
    }
    if (ACTIVE_LOGGER || !QCoreApplication::instance()) {
        return false;
    }

    QString applicationDataPath = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (applicationDataPath.isEmpty()) {
        applicationDataPath = QDir::home().filePath(QStringLiteral(".ourpaint"));
    }
    const QString logDirectory = QDir(applicationDataPath).filePath(QStringLiteral("Logs"));
    QDir().mkpath(logDirectory);
    logFilePath_ = QDir(logDirectory).filePath(QStringLiteral("OurPaint.log"));
    logFile_.setFileName(logFilePath_);
    if (!logFile_.open(QIODevice::WriteOnly | QIODevice::Append)) {
        const QString fallbackPath = QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation))
                                         .filePath(QStringLiteral("OurPaint.log"));
        logFile_.setFileName(fallbackPath);
        if (!logFile_.open(QIODevice::WriteOnly | QIODevice::Append)) {
            return false;
        }
        logFilePath_ = fallbackPath;
    }

    previousCoutBuffer_ = std::cout.rdbuf();
    previousCerrBuffer_ = std::cerr.rdbuf();
    previousClogBuffer_ = std::clog.rdbuf();
    coutBuffer_ = std::make_unique<TeeBuffer>(*this, previousCoutBuffer_, LogCategory::StandardOutput);
    cerrBuffer_ = std::make_unique<TeeBuffer>(*this, previousCerrBuffer_, LogCategory::StandardError);
    clogBuffer_ = std::make_unique<TeeBuffer>(*this, previousClogBuffer_, LogCategory::StandardError);
    std::cout.rdbuf(coutBuffer_.get());
    std::cerr.rdbuf(cerrBuffer_.get());
    std::clog.rdbuf(clogBuffer_.get());

    ACTIVE_LOGGER = this;
    previousQtMessageHandler_ = qInstallMessageHandler(&ApplicationLogger::qtMessageHandler);
    previousTerminateHandler_ = std::set_terminate(&ApplicationLogger::terminateHandler);
    installed_ = true;
    writeRecord(LogLevel::Info, QStringLiteral("startup"), {},
                QStringLiteral("Logging initialized"));
    return true;
}

QString UI::ApplicationLogger::logFilePath() const {
    return logFilePath_;
}
#endif

void UI::ApplicationLogger::write(const LogLevel level, const LogCategory category,
                                  const QObject *source, const QString& message) {
    QString resolvedCategory = categoryName(category);
    if (category == LogCategory::General && !THREAD_LOG_CONTEXT.category.isEmpty()) {
        resolvedCategory = THREAD_LOG_CONTEXT.category;
    }
    write(level, resolvedCategory, source, message);
}

void UI::ApplicationLogger::write(const LogLevel level, const QString& category,
                                  const QObject *source, const QString& message) {
#ifndef OURPAINT_WASM
    std::lock_guard lock(LOGGER_LIFETIME);
    ApplicationLogger *logger = ACTIVE_LOGGER;
    if (!logger) {
        return;
    }
#endif
    const QString widgetName = source ? sourceName(source) : THREAD_LOG_CONTEXT.widgetName;
    const QString resolvedCategory = category.isEmpty() ? THREAD_LOG_CONTEXT.category : category;
    const QString outputCategory = resolvedCategory.isEmpty() ? QStringLiteral("general") : resolvedCategory;
#ifdef OURPAINT_WASM
    const QString line = QStringLiteral("[%1] [%2] [%3] %4")
                             .arg(levelName(level), outputCategory,
                                  widgetName.isEmpty() ? QStringLiteral("-") : widgetName, message);
    switch (level) {
    case LogLevel::Debug:
        qDebug().noquote() << line;
        break;
    case LogLevel::Info:
        qInfo().noquote() << line;
        break;
    case LogLevel::Warning:
        qWarning().noquote() << line;
        break;
    case LogLevel::Error:
    case LogLevel::Fatal:
        // Like the file sink, logging a fatal record here doesn't terminate the app.
        qCritical().noquote() << line;
        break;
    }
#else
    logger->writeRecord(level, outputCategory, widgetName, message);
#endif
}

#ifndef OURPAINT_WASM
void UI::ApplicationLogger::qtMessageHandler(const QtMsgType type,
                                             const QMessageLogContext& context,
                                             const QString& message) {
    if (WRITING_RECORD || FORWARDING_QT_MESSAGE) {
        return;
    }
    const QString qtCategory = QStringLiteral("qt.%1")
                                   .arg(context.category ? QString::fromUtf8(context.category)
                                                         : QStringLiteral("default"));
    QString detailedMessage = message;
    if (context.file) {
        detailedMessage += QStringLiteral(" (%1:%2)")
                               .arg(QFileInfo(QString::fromUtf8(context.file)).fileName())
                               .arg(context.line);
    }
    if (context.function) {
        detailedMessage += QStringLiteral(" [%1]").arg(QString::fromUtf8(context.function));
    }
    QtMessageHandler previous = nullptr;
    {
        std::lock_guard lock(LOGGER_LIFETIME);
        if (!ACTIVE_LOGGER) {
            return;
        }
        ACTIVE_LOGGER->writeRecord(levelForQtMessage(type), qtCategory,
                                   THREAD_LOG_CONTEXT.widgetName, detailedMessage);
        previous = ACTIVE_LOGGER->previousQtMessageHandler_;
    }
    if (previous && previous != &ApplicationLogger::qtMessageHandler) {
        const QScopedValueRollback forwarding(FORWARDING_QT_MESSAGE, true);
        previous(type, context, message);
    }
}

void UI::ApplicationLogger::terminateHandler() {
    std::terminate_handler previous = nullptr;
    std::unique_lock lock(LOGGER_LIFETIME, std::try_to_lock);
    if (lock.owns_lock() && ACTIVE_LOGGER && !WRITING_RECORD) {
        QString message = QStringLiteral("The process is terminating because of an uncaught exception.");
        if (const std::exception_ptr exception = std::current_exception()) {
            try {
                std::rethrow_exception(exception);
            } catch (const std::exception& error) {
                message = QStringLiteral("Uncaught exception: %1").arg(QString::fromUtf8(error.what()));
            } catch (...) {
                message = QStringLiteral("Uncaught non-standard exception.");
            }
        }
        ACTIVE_LOGGER->writeRecord(LogLevel::Fatal, QStringLiteral("exceptions"),
                                   THREAD_LOG_CONTEXT.widgetName, message);
        previous = ACTIVE_LOGGER->previousTerminateHandler_;
        lock.unlock();
    }
    if (previous && previous != &ApplicationLogger::terminateHandler) {
        previous();
    }
    std::abort();
}

void UI::ApplicationLogger::writeRecord(const LogLevel level, const QString& category,
                                        const QString& widgetName, const QString& message) {
    if (WRITING_RECORD) {
        return;
    }
    const QScopedValueRollback writing(WRITING_RECORD, true);
    QString line = QStringLiteral("%1 [%2] [%3] [%4] %5")
                             .arg(QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs),
                                  levelName(level), category,
                                  widgetName.isEmpty() ? QStringLiteral("-") : widgetName,
                                  message);
    line.replace(QLatin1Char('\r'), QStringLiteral("\\r"));
    line.replace(QLatin1Char('\n'), QStringLiteral("\\n"));
    line.append(QLatin1Char('\n'));
    const QByteArray bytes = encodeBoundedRecord(line);
    QMutexLocker lock(&mutex_);
    if (!logFile_.isOpen()) {
        reportFileFailure(QStringLiteral("log file is not open; file logging is disabled"));
        return;
    }

    const qint64 currentSize = logFile_.size();
    if (currentSize < 0) {
        const QString error = logFile_.errorString();
        logFile_.close();
        reportFileFailure(QStringLiteral("log file size could not be read (%1); file logging is disabled")
                              .arg(error));
        return;
    }

    QString rotationError;
    if ((currentSize > MAX_LOG_FILE_SIZE_BYTES ||
         bytes.size() > MAX_LOG_FILE_SIZE_BYTES - currentSize) && !rotateLogFile(rotationError)) {
        reportFileFailure(QStringLiteral("%1; file logging is disabled").arg(rotationError));
        return;
    }
    if (!rotationError.isEmpty()) {
        reportRotationWarning(rotationError);
    }

    if (logFile_.write(bytes) != bytes.size() || (level >= LogLevel::Warning && !logFile_.flush())) {
        const QString error = logFile_.errorString();
        logFile_.close();
        reportFileFailure(QStringLiteral("file write failed (%1); file logging is disabled").arg(error));
    }
}

bool UI::ApplicationLogger::rotateLogFile(QString& errorMessage) {
    const QString backupPath = logFilePath_ + QStringLiteral(".1");
    const bool currentLogExceedsLimit = logFile_.size() > MAX_LOG_FILE_SIZE_BYTES;
    logFile_.close();

    const auto clearAndReopen = [this]() {
        logFile_.setFileName(logFilePath_);
        if (!logFile_.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            return false;
        }
        logFile_.close();
        return logFile_.open(QIODevice::WriteOnly | QIODevice::Append);
    };

    if (currentLogExceedsLimit) {
        if (clearAndReopen()) {
            errorMessage = QStringLiteral("the existing log exceeded the size limit and was cleared");
            return true;
        }
        errorMessage = QStringLiteral("the existing log exceeded the size limit and could not be cleared");
        return false;
    }

    QString rotationFailure;
    if (QFileInfo::exists(backupPath) && !QFile::remove(backupPath)) {
        rotationFailure = QStringLiteral("the previous backup could not be removed");
    } else if (!QFile::rename(logFilePath_, backupPath)) {
        rotationFailure = QStringLiteral("the current log could not be renamed");
    } else {
        logFile_.setFileName(logFilePath_);
        if (logFile_.open(QIODevice::WriteOnly | QIODevice::Append)) {
            return true;
        }
        rotationFailure = QStringLiteral("the new log file could not be opened");
    }

    if (clearAndReopen()) {
        errorMessage = QStringLiteral("log rotation failed (%1); the current log was cleared")
                           .arg(rotationFailure);
        return true;
    }
    errorMessage = QStringLiteral("log rotation failed (%1); the current log could not be cleared")
                       .arg(rotationFailure);
    logFile_.close();
    return false;
}

void UI::ApplicationLogger::reportFileFailure(const QString& message) {
    if (fileFailureReported_) {
        return;
    }
    fileFailureReported_ = true;
    const QByteArray output = QStringLiteral("OurPaint logger: %1\n")
                                 .arg(message).toLocal8Bit();
    std::fwrite(output.constData(), 1, static_cast<std::size_t>(output.size()), stderr);
    std::fflush(stderr);
}

void UI::ApplicationLogger::reportRotationWarning(const QString& message) {
    if (rotationWarningReported_) {
        return;
    }
    rotationWarningReported_ = true;
    const QByteArray output = QStringLiteral("OurPaint logger: %1\n")
                                 .arg(message).toLocal8Bit();
    std::fwrite(output.constData(), 1, static_cast<std::size_t>(output.size()), stderr);
    std::fflush(stderr);
}

#endif

UI::LogContextScope::LogContextScope(const LogCategory category, const QObject *source)
    : LogContextScope(categoryName(category), source) {
}

UI::LogContextScope::LogContextScope(const QString& category, const QObject *source)
    : previousCategory_(THREAD_LOG_CONTEXT.category),
      previousWidgetName_(THREAD_LOG_CONTEXT.widgetName) {
    THREAD_LOG_CONTEXT.category = category;
    THREAD_LOG_CONTEXT.widgetName = sourceName(source);
}

UI::LogContextScope::~LogContextScope() {
    THREAD_LOG_CONTEXT.category = std::move(previousCategory_);
    THREAD_LOG_CONTEXT.widgetName = std::move(previousWidgetName_);
}
