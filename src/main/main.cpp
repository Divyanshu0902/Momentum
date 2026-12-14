#include "../core/ApplicationController.h"
#include "../core/Theme.h"
#include "../ui/mainwindow/MainWindow.h"

#include <QApplication>
#include <QIcon>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMessageBox>
#include <memory>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Momentum"));
    app.setOrganizationName(QStringLiteral("Momentum"));
    app.setApplicationVersion(QStringLiteral("1.1.1"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/momentum.png")));
    app.setStyleSheet(momentum::theme::buildAppStylesheet());

    // Single-instance check: raise existing window (even from system tray) instead of launching a duplicate
    const QString pipeName = QStringLiteral("MomentumSingleInstancePipe_v1");
    {
        QLocalSocket probe;
        probe.connectToServer(pipeName);
        if (probe.waitForConnected(250)) {
            probe.write("RAISE");
            probe.waitForBytesWritten(250);
            probe.disconnectFromServer();
            return 0;
        }
    }

#ifdef Q_OS_WIN
    HANDLE instanceMutex = CreateMutexW(nullptr, FALSE, L"MomentumSingleInstanceMutex");
#endif

    momentum::ApplicationController controller;
    QString err;
    if (!controller.initialize(&err)) {
        QMessageBox::critical(nullptr, QStringLiteral("Momentum Startup Error"),
                              QStringLiteral("Failed to initialize local SQLite database:\n%1").arg(err));
#ifdef Q_OS_WIN
        if (instanceMutex) CloseHandle(instanceMutex);
#endif
        return 1;
    }

    momentum::MainWindow window(controller);

    auto server = std::make_unique<QLocalServer>();
    QLocalServer::removeServer(pipeName);
    if (server->listen(pipeName)) {
        QObject::connect(server.get(), &QLocalServer::newConnection, &window, [&window, srv = server.get()]() {
            while (QLocalSocket* client = srv->nextPendingConnection()) {
                QObject::connect(client, &QLocalSocket::readyRead, &window, [client, &window]() {
                    if (client->readAll().contains("RAISE")) {
                        window.showNormal();
                        window.raise();
                        window.activateWindow();
                    }
                    client->deleteLater();
                });
                QObject::connect(client, &QLocalSocket::disconnected, client, &QLocalSocket::deleteLater);
            }
        });
    }

    window.show();
    const int rc = app.exec();
    server.reset();
#ifdef Q_OS_WIN
    if (instanceMutex) CloseHandle(instanceMutex);
#endif
    return rc;
}
