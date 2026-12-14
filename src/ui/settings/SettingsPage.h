#pragma once

#include "../../core/ApplicationController.h"

#include <QWidget>

class QCheckBox;
class QLabel;
class QSlider;
class QSpinBox;

namespace momentum {

class SettingsPage : public QWidget {
    Q_OBJECT
public:
    explicit SettingsPage(ApplicationController& app, QWidget* parent = nullptr);

    void loadFromConfig();

signals:
    void settingsApplied();
    void openNorthStarRequested();
    void floatingSettingsChanged();

private slots:
    void saveSettings();
    void exportCsv();
    void backupDatabase();
    void restoreDatabase();
    void resetDatabase();

private:
    ApplicationController& m_app;

    QSpinBox* m_focusMin = nullptr;
    QSpinBox* m_shortBreakMin = nullptr;
    QSpinBox* m_longBreakMin = nullptr;
    QSpinBox* m_longBreakInt = nullptr;
    QCheckBox* m_completionSound = nullptr;

    QCheckBox* m_widgetAlwaysOnTop = nullptr;
    QCheckBox* m_widgetCompact = nullptr;
    QCheckBox* m_minimizeToTray = nullptr;
    QSlider* m_widgetOpacitySlider = nullptr;
    QLabel* m_widgetOpacityLabel = nullptr;

    QSpinBox* m_dailyMpCap = nullptr;
    QSpinBox* m_streakMinStudy = nullptr;
    QSpinBox* m_streakMinCommitPct = nullptr;
    QSpinBox* m_mpTask = nullptr;
    QSpinBox* m_mpContract = nullptr;
    QSpinBox* m_mpDailyRev = nullptr;
    QSpinBox* m_mpStreakDay = nullptr;
    QSpinBox* m_conseqMaxLvl = nullptr;

    QCheckBox* m_remEnabled = nullptr;
    QCheckBox* m_remBuiltin = nullptr;
    QCheckBox* m_remMuteDeep = nullptr;
    QCheckBox* m_remMilestoneNotifs = nullptr;
    QSpinBox* m_quietStart = nullptr;
    QSpinBox* m_quietEnd = nullptr;

    QCheckBox* m_animations = nullptr;
    QLabel* m_dbPathLabel = nullptr;
};

} // namespace momentum
