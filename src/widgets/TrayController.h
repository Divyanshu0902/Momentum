#pragma once

#include "../core/ApplicationController.h"

#include <QObject>
#include <QSystemTrayIcon>

class QAction;
class QMenu;

namespace momentum {

class TrayController : public QObject {
    Q_OBJECT
public:
    explicit TrayController(ApplicationController& app, QObject* parent = nullptr);

    bool isAvailable() const;
    void showMessage(const QString& title, const QString& body);

signals:
    void showMainWindowRequested();
    void toggleFloatingWidgetRequested();
    void captureDistractionRequested();
    void exitRequested();

private slots:
    void updateActionStates();

private:
    ApplicationController& m_app;
    QSystemTrayIcon* m_tray = nullptr;
    QMenu* m_menu = nullptr;
    QAction* m_startPauseAct = nullptr;
};

} // namespace momentum
