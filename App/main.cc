#include <QApplication>
#include <QCommandLineParser>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QDebug>
#include <QFileInfo>
#include <QLocalServer>
#include <QLocalSocket>
#include <QSettings>
#include <QThread>
#include <QTimer>
#include <QFile>
#include <QCursor>
#include "../Lib/PopUp/ConfirmDialog.h"

#ifdef Q_OS_WIN
#include "RegWin.h"
#endif

#include "Controller.h"

namespace {
    constexpr const char *kServerName = "OurPaintSingleInstance";
    constexpr qsizetype kMaxIpcPayloadBytes = 1024 * 1024;
    constexpr int kMaxIpcPaths = 64;
    constexpr qsizetype kMaxIpcPathLength = 32768;
    constexpr int kMaxIpcClients = 8;
    constexpr int kIpcClientTimeoutMs = 5000;


    bool trySendToRunningInstance(const QStringList& paths, int timeoutMs = 500) {
        if (paths.size() > kMaxIpcPaths) {
            return false;
        }
        for (const QString& path: paths) {
            if (path.isEmpty() || path.size() > kMaxIpcPathLength) {
                return false;
            }
        }

        QLocalSocket socket;
        socket.connectToServer(kServerName);
        if (!socket.waitForConnected(timeoutMs)) {
            return false;
        }

        QJsonArray pathArray;
        for (const QString& path: paths) { pathArray.append(path); }
        const QByteArray payload = QJsonDocument(pathArray).toJson(QJsonDocument::Compact);
        if (payload.size() > kMaxIpcPayloadBytes) {
            return false;
        }
        if (socket.write(payload) != payload.size()) {
            return false;
        }
        socket.flush();
        return socket.waitForBytesWritten(timeoutMs);
    }
}


int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    Q_INIT_RESOURCE(resources);
    Q_INIT_RESOURCE(translations);

    QCoreApplication::setOrganizationName("OurPaint");
    QCoreApplication::setApplicationName("OurPaint");

#ifdef Q_OS_WIN
    bool needsFileAssociationRegistration = false;
    {
        QSettings registry("HKEY_CURRENT_USER\\Software\\Classes", QSettings::NativeFormat);
        const bool exists = registry.contains(".ourp/.") && registry.contains("OurPaint.Project/shell/open/command/.");
        needsFileAssociationRegistration = !exists;
        if (exists) {
            qDebug() << "[Registry] OurPaint association already exists";
        }
    }
#endif

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument(
        "files",
        QCoreApplication::translate("main", "Paths to .ourp project files."),
        "[files...]");
    parser.process(app);

    QStringList filePaths;
    for (const QString& f: parser.positionalArguments()) {
        if (QFileInfo(f).suffix().compare("ourp", Qt::CaseInsensitive) == 0) {
            if (filePaths.size() == kMaxIpcPaths) {
                qWarning() << "[main] Ignoring project paths beyond the IPC limit";
                break;
            }
            filePaths.append(f);
        } else {
            qWarning() << "[main] Not a .ourp file:" << f;
        }
    }

    if (trySendToRunningInstance(filePaths)) {
        return 0;
    }

    int activeIpcClients = 0;
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    bool isServer = server.listen(kServerName);

    if (!isServer) {
        for (int i = 0; i < 10 && !isServer; ++i) {
            if (trySendToRunningInstance(filePaths, 200)) {
                return 0;
            }
            QThread::msleep(50);
            isServer = server.listen(kServerName);
        }
    }

    if (!isServer) {
        QLocalServer::removeServer(kServerName);
        server.setSocketOptions(QLocalServer::UserAccessOption);
        isServer = server.listen(kServerName);
        if (!isServer) {
            qWarning() << "[main] Cannot listen:" << server.errorString();
        }
    }

    AppUI::Controller controller;

#ifdef Q_OS_WIN
    if (needsFileAssociationRegistration) {
        auto *prompt = new UI::ConfirmDialog(
            QCoreApplication::translate("main", "Create the OurPaint file association in the Windows registry?"),
            QCoreApplication::translate("main", "Yes"),
            QCoreApplication::translate("main", "No"));
        prompt->setAttribute(Qt::WA_DeleteOnClose);
        prompt->setWindowTitle(QCoreApplication::translate("main", "File association"));
        QObject::connect(prompt, &UI::ConfirmDialog::yesClicked, &app, []() {
            qDebug() << "[Registry] user chose Yes";
            AppUI::registerFileAssociation();
        });
        QObject::connect(prompt, &UI::ConfirmDialog::noClicked, &app, []() {
            qDebug() << "[Registry] user chose No";
        });
        QObject::connect(prompt, &UI::ConfirmDialog::cancelClicked, &app, []() {
            qDebug() << "[Registry] user cancelled";
        });
        prompt->move(QCursor::pos());
        prompt->show();
    }
#endif

    if (isServer) {
        QObject::connect(&server, &QLocalServer::newConnection,
                         [&server, &controller, &activeIpcClients]() {
                             while (QLocalSocket *client = server.nextPendingConnection()) {
                                 if (activeIpcClients >= kMaxIpcClients) {
                                     client->abort();
                                     client->deleteLater();
                                     continue;
                                 }
                                 ++activeIpcClients;
                                 client->setReadBufferSize(kMaxIpcPayloadBytes);
                                 QTimer::singleShot(kIpcClientTimeoutMs, client, [client]() {
                                     if (client->state() != QLocalSocket::UnconnectedState) {
                                         client->abort();
                                     }
                                 });
                                 QObject::connect(client, &QLocalSocket::readyRead, client, [client]() {
                                     QByteArray payload = client->property("ipcPayload").toByteArray();
                                     payload += client->readAll();
                                     if (payload.size() > kMaxIpcPayloadBytes) {
                                         client->setProperty("ipcRejected", true);
                                         client->abort();
                                         return;
                                     }
                                     client->setProperty("ipcPayload", payload);
                                 });
                                 QObject::connect(client, &QLocalSocket::disconnected, &controller,
                                                  [client, &controller, &activeIpcClients]() {
                                                      --activeIpcClients;
                                                      QByteArray payload = client->property("ipcPayload").toByteArray();
                                                      payload += client->readAll();
                                                      if (!client->property("ipcRejected").toBool() && payload.size() <=
                                                          kMaxIpcPayloadBytes && !payload.isEmpty()) {
                                                          QJsonParseError parseError;
                                                          const QJsonDocument document = QJsonDocument::fromJson(
                                                              payload, &parseError);
                                                          if (parseError.error == QJsonParseError::NoError && document.
                                                              isArray() && document.array().size() <= kMaxIpcPaths) {
                                                              QStringList received;
                                                              for (const QJsonValue& value: document.array()) {
                                                                  if (!value.isString()) {
                                                                      received.clear();
                                                                      break;
                                                                  }
                                                                  const QString path = value.toString();
                                                                  if (path.isEmpty() || path.size() >
                                                                      kMaxIpcPathLength) {
                                                                      received.clear();
                                                                      break;
                                                                  }
                                                                  received.append(path);
                                                              }
                                                              if (!received.isEmpty()) {
                                                                //  controller.openFilesFromCommandLine(received);
                                                              }
                                                          }
                                                      }
                                                      client->deleteLater();
                                                  });
                             }
                         });
    }

    if (!filePaths.isEmpty()) {
      //  controller.openFilesFromCommandLine(filePaths);
    }

    return QApplication::exec();
}
