#pragma once

#include "../../core/ApplicationController.h"

#include <QMainWindow>
#include <QMap>

class QLabel;
class QPushButton;
class QStackedWidget;

namespace momentum {

class AnalyticsPage;
class BoardsPage;
class DashboardPage;
class FloatingTimerWidget;
class LogsPage;
class PomodoroPage;
class RewardsPage;
class SettingsPage;
class TrayController;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(ApplicationController& app, QWidget* parent = nullptr);
    ~MainWindow() override;

    FloatingTimerWidget* floatingWidget() const { return m_floatingWidget; }

public slots:
    void navigateTo(const QString& destination);
    void toggleFloatingWidget();
    void openDistractionCaptureDialog();
    void openNorthStarDialog(bool isOnboarding = false);
    void forceExit();

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void updateHud();
    void showReminderToast(const QString& title, const QString& message);

private:
    ApplicationController& m_app;
    bool m_forceExit = false;

    QMap<QString, QPushButton*> m_navButtons;
    QStackedWidget* m_stack = nullptr;

    DashboardPage* m_dashboardPage = nullptr;
    BoardsPage* m_boardsPage = nullptr;
    PomodoroPage* m_pomodoroPage = nullptr;
    AnalyticsPage* m_analyticsPage = nullptr;
    LogsPage* m_logsPage = nullptr;
    RewardsPage* m_rewardsPage = nullptr;
    SettingsPage* m_settingsPage = nullptr;

    FloatingTimerWidget* m_floatingWidget = nullptr;
    TrayController* m_tray = nullptr;

    QLabel* m_hudSummaryLabel = nullptr;
    QLabel* m_toastLabel = nullptr;
};

} // namespace momentum
