#include "TrayController.h"

#include <QAction>
#include <QIcon>
#include <QMenu>

namespace momentum {

TrayController::TrayController(ApplicationController& app, QObject* parent)
    : QObject(parent), m_app(app) {
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        return;
    }

    m_tray = new QSystemTrayIcon(QIcon(QStringLiteral(":/icons/momentum.png")), this);
    m_tray->setToolTip(QStringLiteral("Momentum — Build trust through action"));

    m_menu = new QMenu();
    auto* openAct = m_menu->addAction(QStringLiteral("Open Momentum"));
    auto* floatAct = m_menu->addAction(QStringLiteral("Toggle Floating Timer Widget"));
    m_startPauseAct = m_menu->addAction(QStringLiteral("Start Timer"));
    auto* distAct = m_menu->addAction(QStringLiteral("Capture Distraction"));
    m_menu->addSeparator();
    auto* exitAct = m_menu->addAction(QStringLiteral("Exit Momentum"));

    connect(openAct, &QAction::triggered, this, &TrayController::showMainWindowRequested);
    connect(floatAct, &QAction::triggered, this, &TrayController::toggleFloatingWidgetRequested);
    connect(m_startPauseAct, &QAction::triggered, this, [this]() {
        if (m_app.timer().runStatus() == TimerRunStatus::Running) m_app.timer().pause();
        else if (m_app.timer().runStatus() == TimerRunStatus::Paused) m_app.timer().resume();
        else m_app.timer().start();
    });
    connect(distAct, &QAction::triggered, this, &TrayController::captureDistractionRequested);
    connect(exitAct, &QAction::triggered, this, &TrayController::exitRequested);

    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::DoubleClick || reason == QSystemTrayIcon::Trigger) {
            emit showMainWindowRequested();
        }
    });

    m_tray->setContextMenu(m_menu);
    m_tray->show();

    connect(&m_app.timer(), &TimerEngine::stateChanged, this, &TrayController::updateActionStates);
    updateActionStates();
}

bool TrayController::isAvailable() const {
    return m_tray != nullptr;
}

void TrayController::showMessage(const QString& title, const QString& body) {
    if (m_tray) {
        m_tray->showMessage(title, body, QSystemTrayIcon::Information, 5000);
    }
}

void TrayController::updateActionStates() {
    if (!m_startPauseAct) return;
    const auto st = m_app.timer().runStatus();
    if (st == TimerRunStatus::Running) m_startPauseAct->setText(QStringLiteral("Pause Timer"));
    else if (st == TimerRunStatus::Paused) m_startPauseAct->setText(QStringLiteral("Resume Timer"));
    else m_startPauseAct->setText(QStringLiteral("Start Timer"));
}

} // namespace momentum
