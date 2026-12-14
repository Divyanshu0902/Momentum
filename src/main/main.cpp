#include "../core/ApplicationController.h"
#include "../core/Theme.h"
#include "../ui/mainwindow/MainWindow.h"

#include <QApplication>
#include <QIcon>
#include <QMessageBox>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Momentum"));
    app.setOrganizationName(QStringLiteral("Momentum"));
    app.setApplicationVersion(QStringLiteral("1.0.0"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/momentum.png")));
    app.setStyleSheet(momentum::theme::buildAppStylesheet());

    momentum::ApplicationController controller;
    QString err;
    if (!controller.initialize(&err)) {
        QMessageBox::critical(nullptr, QStringLiteral("Momentum Startup Error"),
                              QStringLiteral("Failed to initialize local SQLite database:\n%1").arg(err));
        return 1;
    }

    momentum::MainWindow window(controller);
    window.show();
    return app.exec();
}
