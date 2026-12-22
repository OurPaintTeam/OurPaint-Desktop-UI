#include <QCoreApplication>
#include <QDeadlineTimer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTest>
#include <QUuid>
#include <cstdio>
#include <cstdlib>
#include <type_traits>

#include "../Lib/Diagnostics/ApplicationLogger.h"

namespace {
static_assert(std::is_same_v<decltype(&UI::ApplicationLogger::install), bool (UI::ApplicationLogger::*)()>);

constexpr int TIMEOUT_MS = 10000;
constexpr qint64 MAX_FILE_BYTES = 5 * 1024 * 1024;
constexpr int ROTATION_RECORD_COUNT = 112;
constexpr int RECORD_PAYLOAD_SIZE = 48 * 1024;
constexpr int RETENTION_COUNT = 10;
const QString TEST_VERSION = QStringLiteral("1.2.3-test");

bool writeControlLine(const QByteArray& line) {
    return std::fwrite(line.constData(), 1, static_cast<std::size_t>(line.size()), stdout) == static_cast<std::size_t>(line.size()) && std::fflush(stdout) == 0;
}

bool readControlLine(const QByteArray& expected) {
    char input[32] = {};
    return std::fgets(input, sizeof(input), stdin) && QByteArray(input).trimmed() == expected;
}

QByteArray readWriterLine(QProcess& writer) {
    QDeadlineTimer deadline(TIMEOUT_MS);
    while (!writer.canReadLine()) {
        if (deadline.hasExpired() || !writer.waitForReadyRead(static_cast<int>(deadline.remainingTime()))) {
            return {};
        }
    }
    return writer.readLine().trimmed();
}

QString startWriter(QProcess& writer, const QString& directory, const QString& fallback, const QString& marker, const int records) {
    writer.start(QCoreApplication::applicationFilePath(), {QStringLiteral("--log-writer"), directory, fallback, marker, QString::number(records)});
    return writer.waitForStarted(TIMEOUT_MS) ? QString::fromUtf8(readWriterLine(writer)) : QString{};
}

bool sendWriterCommand(QProcess& writer, const QByteArray& command) { return writer.write(command) == command.size(); }

bool finishWriter(QProcess& writer) {
    const bool sent = sendWriterCommand(writer, QByteArrayLiteral("quit\n"));
    writer.closeWriteChannel();
    return sent && writer.waitForFinished(TIMEOUT_MS) && writer.exitStatus() == QProcess::NormalExit && writer.exitCode() == 0;
}

QByteArray readFile(const QString& path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray{};
}

bool seedFile(const QString& path) {
    QFile file(path);
    return file.open(QIODevice::NewOnly) && file.write("retention seed\n") > 0;
}

void verifySessionName(const QString& path, const qint64 pid) {
    const QRegularExpression namePattern(QStringLiteral(R"(^OurPaint-[0-9]{8}T[0-9]{9}Z-%1-[0-9a-f]{8}-(?:[0-9a-f]{4}-){3}[0-9a-f]{12}\.log$)").arg(pid));
    QVERIFY(namePattern.match(QFileInfo(path).fileName()).hasMatch());
}

void verifyRotatedSession(const QString& path, const QByteArray& ownMarker, const QByteArray& foreignMarker, const qint64 pid) {
    const QByteArray current = readFile(path);
    const QByteArray backup = readFile(path + QStringLiteral(".1"));
    QVERIFY(!current.isEmpty());
    QVERIFY(!backup.isEmpty());
    QVERIFY(current.size() <= MAX_FILE_BYTES);
    QVERIFY(backup.size() <= MAX_FILE_BYTES);
    QVERIFY(!QFileInfo::exists(path + QStringLiteral(".2")));
    QVERIFY(!current.contains(foreignMarker) && !backup.contains(foreignMarker));
    QCOMPARE(current.count(ownMarker) + backup.count(ownMarker), ROTATION_RECORD_COUNT);
    const QByteArray startup = QStringLiteral("Logging initialized (PID %1, version %2)").arg(pid).arg(TEST_VERSION).toUtf8();
    QVERIFY(backup.contains(startup));
}
}  // namespace

namespace UI {
class ApplicationLoggerTests final : public QObject {
    Q_OBJECT

public:
    static int runWriter(const QStringList& arguments);

private slots:
    void twoProcessesRotateIndependently();
    void fallbackFilesAreDistinct();
    void retentionKeepsLiveSessions();
};

int ApplicationLoggerTests::runWriter(const QStringList& arguments) {
    if (arguments.size() != 6) {
        return EXIT_FAILURE;
    }
    bool validCount = false;
    const int count = arguments.at(5).toInt(&validCount);
    if (!validCount || count < 0 || count > ROTATION_RECORD_COUNT) {
        return EXIT_FAILURE;
    }
    QCoreApplication::setApplicationVersion(TEST_VERSION);
    ApplicationLogger logger;
    if (!logger.installInDirectories(arguments.at(2), arguments.at(3)) || !writeControlLine(logger.logFilePath().toUtf8() + '\n') ||
        !readControlLine(QByteArrayLiteral("write"))) {
        return EXIT_FAILURE;
    }
    const QString payload(RECORD_PAYLOAD_SIZE, QLatin1Char('x'));
    for (int index = 0; index < count; ++index) {
        const auto level = index + 1 == count ? LogLevel::Warning : LogLevel::Info;
        ApplicationLogger::write(level, LogCategory::General, nullptr, QStringLiteral("%1[%2] %3").arg(arguments.at(4)).arg(index).arg(payload));
    }
    return writeControlLine(QByteArrayLiteral("done\n")) && readControlLine(QByteArrayLiteral("quit")) ? EXIT_SUCCESS : EXIT_FAILURE;
}

void ApplicationLoggerTests::twoProcessesRotateIndependently() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QProcess first;
    QProcess second;
    const QString firstPath = startWriter(first, directory.path(), {}, QStringLiteral("first-process-record"), ROTATION_RECORD_COUNT);
    const QString secondPath = startWriter(second, directory.path(), {}, QStringLiteral("second-process-record"), ROTATION_RECORD_COUNT);
    QVERIFY2(!firstPath.isEmpty(), first.readAllStandardError());
    QVERIFY2(!secondPath.isEmpty(), second.readAllStandardError());
    QVERIFY(firstPath != secondPath);
    QCOMPARE(QFileInfo(firstPath).absolutePath(), directory.path());
    QCOMPARE(QFileInfo(secondPath).absolutePath(), directory.path());
    const qint64 firstPid = first.processId();
    const qint64 secondPid = second.processId();
    verifySessionName(firstPath, firstPid);
    verifySessionName(secondPath, secondPid);
    QVERIFY(QFileInfo::exists(firstPath + QStringLiteral(".lock")));
    QVERIFY(QFileInfo::exists(secondPath + QStringLiteral(".lock")));

    QVERIFY(sendWriterCommand(first, QByteArrayLiteral("write\n")));
    QVERIFY(sendWriterCommand(second, QByteArrayLiteral("write\n")));
    QCOMPARE(readWriterLine(first), QByteArrayLiteral("done"));
    QCOMPARE(readWriterLine(second), QByteArrayLiteral("done"));
    QCOMPARE(first.state(), QProcess::Running);
    QCOMPARE(second.state(), QProcess::Running);
    verifyRotatedSession(firstPath, QByteArrayLiteral("first-process-record["), QByteArrayLiteral("second-process-record["), firstPid);
    verifyRotatedSession(secondPath, QByteArrayLiteral("second-process-record["), QByteArrayLiteral("first-process-record["), secondPid);
    QVERIFY(finishWriter(first));
    QVERIFY(finishWriter(second));
    QVERIFY(!QFileInfo::exists(firstPath + QStringLiteral(".lock")));
    QVERIFY(!QFileInfo::exists(secondPath + QStringLiteral(".lock")));
}

void ApplicationLoggerTests::fallbackFilesAreDistinct() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto blockedPath = directory.filePath(QStringLiteral("not-a-directory"));
    QVERIFY(seedFile(blockedPath));
    const auto fallback = directory.filePath(QStringLiteral("fallback"));
    QProcess first;
    QProcess second;
    const QString firstPath = startWriter(first, blockedPath, fallback, QStringLiteral("first-fallback"), 0);
    const QString secondPath = startWriter(second, blockedPath, fallback, QStringLiteral("second-fallback"), 0);
    QVERIFY2(!firstPath.isEmpty(), first.readAllStandardError());
    QVERIFY2(!secondPath.isEmpty(), second.readAllStandardError());
    QVERIFY(firstPath != secondPath);
    QCOMPARE(QFileInfo(firstPath).absolutePath(), fallback);
    QCOMPARE(QFileInfo(secondPath).absolutePath(), fallback);
    verifySessionName(firstPath, first.processId());
    verifySessionName(secondPath, second.processId());
    QVERIFY(sendWriterCommand(first, QByteArrayLiteral("write\n")));
    QVERIFY(sendWriterCommand(second, QByteArrayLiteral("write\n")));
    QCOMPARE(readWriterLine(first), QByteArrayLiteral("done"));
    QCOMPARE(readWriterLine(second), QByteArrayLiteral("done"));
    QVERIFY(finishWriter(first));
    QVERIFY(finishWriter(second));
    QVERIFY(readFile(firstPath).contains(TEST_VERSION.toUtf8()));
    QVERIFY(readFile(secondPath).contains(TEST_VERSION.toUtf8()));
}

void ApplicationLoggerTests::retentionKeepsLiveSessions() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QProcess live;
    const QString livePath = startWriter(live, directory.path(), {}, QStringLiteral("live-session-record"), ROTATION_RECORD_COUNT);
    QVERIFY2(!livePath.isEmpty(), live.readAllStandardError());
    QVERIFY(sendWriterCommand(live, QByteArrayLiteral("write\n")));
    QCOMPARE(readWriterLine(live), QByteArrayLiteral("done"));

    // Future-dated fixtures rank ahead of this live session, so it must be protected by its lock, not its timestamp.
    QStringList completed;
    constexpr int EXTRA_SESSIONS = 2;
    for (int index = 0; index < RETENTION_COUNT + EXTRA_SESSIONS; ++index) {
        const auto path = directory.filePath(QStringLiteral("OurPaint-20990101T0000%1Z-42-%2.log")
                                                 .arg(index * 1000, 5, 10, QLatin1Char('0'))
                                                 .arg(QUuid::createUuid().toString(QUuid::WithoutBraces)));
        QVERIFY(seedFile(path));
        QVERIFY(seedFile(path + QStringLiteral(".1")));
        completed.append(path);
    }
    const auto orphanBackup = directory.filePath(QStringLiteral("OurPaint-20000101T000000000Z-43-00000000-0000-0000-0000-000000000000.log.1"));
    const auto legacy = directory.filePath(QStringLiteral("OurPaint.log"));
    QVERIFY(seedFile(orphanBackup));
    QVERIFY(seedFile(legacy));

    QProcess next;
    const QString nextPath = startWriter(next, directory.path(), {}, QStringLiteral("new-session-record"), 0);
    QVERIFY2(!nextPath.isEmpty(), next.readAllStandardError());
    QVERIFY(QFileInfo::exists(livePath));
    QVERIFY(QFileInfo::exists(livePath + QStringLiteral(".1")));
    QVERIFY(QFileInfo::exists(livePath + QStringLiteral(".lock")));
    for (qsizetype i = 0; i < completed.size(); ++i) {
        QCOMPARE(QFileInfo::exists(completed.at(i)), i >= EXTRA_SESSIONS);
        QCOMPARE(QFileInfo::exists(completed.at(i) + QStringLiteral(".1")), i >= EXTRA_SESSIONS);
    }
    QVERIFY(!QFileInfo::exists(orphanBackup));
    QVERIFY(QFileInfo::exists(legacy));

    QVERIFY(sendWriterCommand(next, QByteArrayLiteral("write\n")));
    QCOMPARE(readWriterLine(next), QByteArrayLiteral("done"));
    QVERIFY(finishWriter(next));
    QVERIFY(finishWriter(live));
}
}  // namespace UI

int main(int argc, char* argv[]) {
    QCoreApplication application(argc, argv);
    const auto arguments = QCoreApplication::arguments();
    if (arguments.value(1) == QStringLiteral("--log-writer")) {
        return UI::ApplicationLoggerTests::runWriter(arguments);
    }
    UI::ApplicationLoggerTests tests;
    return QTest::qExec(&tests, argc, argv);
}

#include "ApplicationLoggerTests.moc"
