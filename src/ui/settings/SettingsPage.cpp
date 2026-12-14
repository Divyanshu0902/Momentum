#include "SettingsPage.h"
#include "../../core/Theme.h"
#include "../../utils/SoundPlayer.h"

#include <QCheckBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>

namespace momentum {

SettingsPage::SettingsPage(ApplicationController& app, QWidget* parent)
    : QWidget(parent), m_app(app) {
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    auto* content = new QWidget();
    auto* root = new QVBoxLayout(content);
    root->setContentsMargins(8, 8, 8, 16);
    root->setSpacing(14);

    auto* header = new QHBoxLayout();
    auto* title = new QLabel(QStringLiteral("Settings & Data Management"));
    title->setObjectName(QStringLiteral("SectionTitle"));
    auto* saveBtn = new QPushButton(QStringLiteral("Save Settings"));
    saveBtn->setObjectName(QStringLiteral("PrimaryButton"));
    connect(saveBtn, &QPushButton::clicked, this, &SettingsPage::saveSettings);
    header->addWidget(title);
    header->addStretch();
    header->addWidget(saveBtn);
    root->addLayout(header);

    auto makeSection = [&](const QString& heading, QFormLayout*& formOut) {
        auto* card = new QFrame();
        card->setObjectName(QStringLiteral("Card"));
        auto* vl = new QVBoxLayout(card);
        vl->setContentsMargins(18, 14, 18, 14);
        auto* h = new QLabel(heading);
        h->setObjectName(QStringLiteral("CardTitle"));
        vl->addWidget(h);
        formOut = new QFormLayout();
        formOut->setSpacing(8);
        vl->addLayout(formOut);
        root->addWidget(card);
    };

    // 1. Timer Settings
    QFormLayout* timerForm = nullptr;
    makeSection(QStringLiteral("Timer Configuration"), timerForm);
    m_focusMin = new QSpinBox(); m_focusMin->setRange(1, 180); m_focusMin->setSuffix(QStringLiteral(" min"));
    m_shortBreakMin = new QSpinBox(); m_shortBreakMin->setRange(1, 60); m_shortBreakMin->setSuffix(QStringLiteral(" min"));
    m_longBreakMin = new QSpinBox(); m_longBreakMin->setRange(1, 90); m_longBreakMin->setSuffix(QStringLiteral(" min"));
    m_longBreakInt = new QSpinBox(); m_longBreakInt->setRange(1, 10); m_longBreakInt->setSuffix(QStringLiteral(" cycles"));
    m_completionSound = new QCheckBox(QStringLiteral("Play chime sound when Pomodoro study session completes"));
    auto* testSoundBtn = new QPushButton(QStringLiteral("Test Chime"));
    connect(testSoundBtn, &QPushButton::clicked, this, []() { sound::playPomodoroComplete(); });
    auto* soundRow = new QHBoxLayout();
    soundRow->addWidget(m_completionSound, 1);
    soundRow->addWidget(testSoundBtn);

    timerForm->addRow(QStringLiteral("Pomodoro Focus Duration:"), m_focusMin);
    timerForm->addRow(QStringLiteral("Short Break Duration:"), m_shortBreakMin);
    timerForm->addRow(QStringLiteral("Long Break Duration:"), m_longBreakMin);
    timerForm->addRow(QStringLiteral("Long Break Interval:"), m_longBreakInt);
    timerForm->addRow(soundRow);

    // 2. Floating Widget & System Tray
    QFormLayout* widgetForm = nullptr;
    makeSection(QStringLiteral("Floating Widget & System Tray"), widgetForm);
    m_widgetAlwaysOnTop = new QCheckBox(QStringLiteral("Keep Floating Widget always on top"));
    m_widgetCompact = new QCheckBox(QStringLiteral("Start Floating Widget in Compact mode"));
    m_minimizeToTray = new QCheckBox(QStringLiteral("Minimise to System Tray when closing main window"));

    auto* opRow = new QHBoxLayout();
    m_widgetOpacitySlider = new QSlider(Qt::Horizontal);
    m_widgetOpacitySlider->setRange(30, 100);
    m_widgetOpacitySlider->setSingleStep(5);
    m_widgetOpacitySlider->setPageStep(10);
    m_widgetOpacityLabel = new QLabel(QStringLiteral("100%"));
    m_widgetOpacityLabel->setFixedWidth(44);
    connect(m_widgetOpacitySlider, &QSlider::valueChanged, this, [this](int val) {
        m_widgetOpacityLabel->setText(QStringLiteral("%1%").arg(val));
    });
    opRow->addWidget(m_widgetOpacitySlider, 1);
    opRow->addWidget(m_widgetOpacityLabel);

    widgetForm->addRow(m_widgetAlwaysOnTop);
    widgetForm->addRow(m_widgetCompact);
    widgetForm->addRow(m_minimizeToTray);
    widgetForm->addRow(QStringLiteral("Floating Widget Opacity:"), opRow);

    // 3. Gamification & Streaks
    QFormLayout* gamForm = nullptr;
    makeSection(QStringLiteral("Gamification & Combined Streak Rules"), gamForm);
    m_dailyMpCap = new QSpinBox(); m_dailyMpCap->setRange(50, 2000); m_dailyMpCap->setSuffix(QStringLiteral(" MP/day"));
    m_streakMinStudy = new QSpinBox(); m_streakMinStudy->setRange(10, 480); m_streakMinStudy->setSuffix(QStringLiteral(" min/day"));
    m_streakMinCommitPct = new QSpinBox(); m_streakMinCommitPct->setRange(50, 100); m_streakMinCommitPct->setSuffix(QStringLiteral(" %"));
    m_mpTask = new QSpinBox(); m_mpTask->setRange(0, 200); m_mpTask->setSuffix(QStringLiteral(" MP"));
    m_mpContract = new QSpinBox(); m_mpContract->setRange(0, 200); m_mpContract->setSuffix(QStringLiteral(" MP"));
    m_mpDailyRev = new QSpinBox(); m_mpDailyRev->setRange(0, 200); m_mpDailyRev->setSuffix(QStringLiteral(" MP"));
    m_mpStreakDay = new QSpinBox(); m_mpStreakDay->setRange(0, 200); m_mpStreakDay->setSuffix(QStringLiteral(" MP"));
    m_conseqMaxLvl = new QSpinBox(); m_conseqMaxLvl->setRange(0, 3);
    gamForm->addRow(QStringLiteral("Daily MP Earning Cap:"), m_dailyMpCap);
    gamForm->addRow(QStringLiteral("Minimum Daily Active Study for Streak:"), m_streakMinStudy);
    gamForm->addRow(QStringLiteral("Minimum Commitment Completion for Streak:"), m_streakMinCommitPct);
    gamForm->addRow(QStringLiteral("Task Completion Reward:"), m_mpTask);
    gamForm->addRow(QStringLiteral("Daily Contract Completion Reward:"), m_mpContract);
    gamForm->addRow(QStringLiteral("Daily Review Reward:"), m_mpDailyRev);
    gamForm->addRow(QStringLiteral("Qualifying Streak Day Reward:"), m_mpStreakDay);
    gamForm->addRow(QStringLiteral("Max Adaptive Consequence Escalation Level (0–3):"), m_conseqMaxLvl);

    // 4. North Star & Reminders
    QFormLayout* remForm = nullptr;
    makeSection(QStringLiteral("YOUR NORTH STAR & Motivational Reminders"), remForm);
    m_remEnabled = new QCheckBox(QStringLiteral("Enable constructive reminders"));
    m_remBuiltin = new QCheckBox(QStringLiteral("Include built-in constructive messages (personal messages always take priority)"));
    m_remMuteDeep = new QCheckBox(QStringLiteral("Disable reminder popups during active focus (Deep Work)"));
    m_remMilestoneNotifs = new QCheckBox(QStringLiteral("Show Study Milestone notifications (30, 60, 90, 120, 180, 240 min)"));
    m_quietStart = new QSpinBox(); m_quietStart->setRange(0, 23); m_quietStart->setSuffix(QStringLiteral(":00"));
    m_quietEnd = new QSpinBox(); m_quietEnd->setRange(0, 23); m_quietEnd->setSuffix(QStringLiteral(":00"));
    auto* nsBtn = new QPushButton(QStringLiteral("Open YOUR NORTH STAR && Reminder Library"));
    connect(nsBtn, &QPushButton::clicked, this, &SettingsPage::openNorthStarRequested);
    auto* previewBtn = new QPushButton(QStringLiteral("Preview Milestone Notification"));
    connect(previewBtn, &QPushButton::clicked, this, [this]() {
        const QString msg = m_app.reminders().selectMessage(ReminderTrigger::StudyMilestone, 60, false);
        emit m_app.reminderTriggered(QStringLiteral("Notification Preview (60-Min Milestone)"),
                                     msg.isEmpty() ? QStringLiteral("Quiet period or reminders disabled.") : msg);
    });

    remForm->addRow(m_remEnabled);
    remForm->addRow(m_remBuiltin);
    remForm->addRow(m_remMuteDeep);
    remForm->addRow(m_remMilestoneNotifs);
    remForm->addRow(QStringLiteral("Quiet Period Start Hour (local):"), m_quietStart);
    remForm->addRow(QStringLiteral("Quiet Period End Hour (local):"), m_quietEnd);
    auto* nsRow = new QHBoxLayout();
    nsRow->addWidget(nsBtn);
    nsRow->addWidget(previewBtn);
    remForm->addRow(nsRow);

    // 5. Appearance
    QFormLayout* appForm = nullptr;
    makeSection(QStringLiteral("Appearance (Momentum Dark & Warm Orange)"), appForm);
    m_animations = new QCheckBox(QStringLiteral("Enable subtle timer ring glow & transitions"));
    appForm->addRow(m_animations);

    // 6. Data Management
    auto* dataCard = new QFrame();
    dataCard->setObjectName(QStringLiteral("Card"));
    auto* dl = new QVBoxLayout(dataCard);
    dl->setContentsMargins(18, 14, 18, 14);
    auto* dHead = new QLabel(QStringLiteral("Local SQLite Data, Backup & Export"));
    dHead->setObjectName(QStringLiteral("CardTitle"));
    m_dbPathLabel = new QLabel(QStringLiteral("Database: %1").arg(m_app.db().databasePath()));
    m_dbPathLabel->setObjectName(QStringLiteral("SecondaryText"));
    m_dbPathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

    auto* dBtns = new QHBoxLayout();
    auto* csvBtn = new QPushButton(QStringLiteral("Export CSVs..."));
    auto* bkpBtn = new QPushButton(QStringLiteral("Backup Database..."));
    auto* rstBtn = new QPushButton(QStringLiteral("Restore Backup..."));
    auto* resetBtn = new QPushButton(QStringLiteral("Reset All Data"));
    resetBtn->setObjectName(QStringLiteral("DangerButton"));
    connect(csvBtn, &QPushButton::clicked, this, &SettingsPage::exportCsv);
    connect(bkpBtn, &QPushButton::clicked, this, &SettingsPage::backupDatabase);
    connect(rstBtn, &QPushButton::clicked, this, &SettingsPage::restoreDatabase);
    connect(resetBtn, &QPushButton::clicked, this, &SettingsPage::resetDatabase);

    dBtns->addWidget(csvBtn);
    dBtns->addWidget(bkpBtn);
    dBtns->addWidget(rstBtn);
    dBtns->addStretch();
    dBtns->addWidget(resetBtn);
    dl->addWidget(dHead);
    dl->addWidget(m_dbPathLabel);
    dl->addLayout(dBtns);
    root->addWidget(dataCard);

    root->addStretch();
    scroll->setWidget(content);
    outer->addWidget(scroll);

    loadFromConfig();
}

void SettingsPage::loadFromConfig() {
    auto& s = m_app.northStarRepo();
    m_focusMin->setValue(s.getIntSetting(QStringLiteral("timer.focus_minutes"), 40));
    m_shortBreakMin->setValue(s.getIntSetting(QStringLiteral("timer.short_break_minutes"), 10));
    m_longBreakMin->setValue(s.getIntSetting(QStringLiteral("timer.long_break_minutes"), 20));
    m_longBreakInt->setValue(s.getIntSetting(QStringLiteral("timer.long_break_interval"), 4));
    m_completionSound->setChecked(s.getBoolSetting(QStringLiteral("timer.completion_sound"), true));

    m_widgetAlwaysOnTop->setChecked(s.getBoolSetting(QStringLiteral("widget.always_on_top"), true));
    m_widgetCompact->setChecked(s.getBoolSetting(QStringLiteral("widget.compact"), false));
    m_minimizeToTray->setChecked(s.getBoolSetting(QStringLiteral("widget.minimize_to_tray"), true));
    const int opPct = qBound(30, s.getIntSetting(QStringLiteral("widget.opacity"), 100), 100);
    m_widgetOpacitySlider->setValue(opPct);
    m_widgetOpacityLabel->setText(QStringLiteral("%1%").arg(opPct));

    m_dailyMpCap->setValue(s.getIntSetting(QStringLiteral("gamification.daily_mp_cap"), 300));
    m_streakMinStudy->setValue(s.getIntSetting(QStringLiteral("gamification.streak_min_study_minutes"), 60));
    m_streakMinCommitPct->setValue(s.getIntSetting(QStringLiteral("gamification.streak_min_commitment_pct"), 80));
    m_mpTask->setValue(s.getIntSetting(QStringLiteral("gamification.mp_task_complete"), 15));
    m_mpContract->setValue(s.getIntSetting(QStringLiteral("gamification.mp_daily_contract"), 25));
    m_mpDailyRev->setValue(s.getIntSetting(QStringLiteral("gamification.mp_daily_review"), 10));
    m_mpStreakDay->setValue(s.getIntSetting(QStringLiteral("gamification.mp_streak_day"), 10));
    m_conseqMaxLvl->setValue(s.getIntSetting(QStringLiteral("gamification.consequence_max_level"), 3));

    m_remEnabled->setChecked(s.getBoolSetting(QStringLiteral("reminders.enabled"), true));
    m_remBuiltin->setChecked(s.getBoolSetting(QStringLiteral("reminders.builtin_enabled"), true));
    m_remMuteDeep->setChecked(s.getBoolSetting(QStringLiteral("reminders.mute_deep_work"), false));
    m_remMilestoneNotifs->setChecked(s.getBoolSetting(QStringLiteral("reminders.milestone_notifications"), true));
    m_quietStart->setValue(s.getIntSetting(QStringLiteral("reminders.quiet_start_hour"), 23));
    m_quietEnd->setValue(s.getIntSetting(QStringLiteral("reminders.quiet_end_hour"), 6));

    m_animations->setChecked(s.getBoolSetting(QStringLiteral("appearance.animations"), true));
}

void SettingsPage::saveSettings() {
    auto& s = m_app.northStarRepo();
    s.setSetting(QStringLiteral("timer.focus_minutes"), QString::number(m_focusMin->value()));
    s.setSetting(QStringLiteral("timer.short_break_minutes"), QString::number(m_shortBreakMin->value()));
    s.setSetting(QStringLiteral("timer.long_break_minutes"), QString::number(m_longBreakMin->value()));
    s.setSetting(QStringLiteral("timer.long_break_interval"), QString::number(m_longBreakInt->value()));
    s.setSetting(QStringLiteral("timer.completion_sound"), m_completionSound->isChecked() ? QStringLiteral("1") : QStringLiteral("0"));

    s.setSetting(QStringLiteral("widget.always_on_top"), m_widgetAlwaysOnTop->isChecked() ? QStringLiteral("1") : QStringLiteral("0"));
    s.setSetting(QStringLiteral("widget.compact"), m_widgetCompact->isChecked() ? QStringLiteral("1") : QStringLiteral("0"));
    if (m_widgetCompact->isChecked()) {
        s.setSetting(QStringLiteral("widget.state"), QStringLiteral("compact"));
    } else if (s.getSetting(QStringLiteral("widget.state")) == QLatin1String("compact")) {
        s.setSetting(QStringLiteral("widget.state"), QStringLiteral("full"));
    }
    s.setSetting(QStringLiteral("widget.opacity"), QString::number(m_widgetOpacitySlider->value()));
    s.setSetting(QStringLiteral("widget.minimize_to_tray"), m_minimizeToTray->isChecked() ? QStringLiteral("1") : QStringLiteral("0"));

    s.setSetting(QStringLiteral("gamification.daily_mp_cap"), QString::number(m_dailyMpCap->value()));
    s.setSetting(QStringLiteral("gamification.streak_min_study_minutes"), QString::number(m_streakMinStudy->value()));
    s.setSetting(QStringLiteral("gamification.streak_min_commitment_pct"), QString::number(m_streakMinCommitPct->value()));
    s.setSetting(QStringLiteral("gamification.mp_task_complete"), QString::number(m_mpTask->value()));
    s.setSetting(QStringLiteral("gamification.mp_daily_contract"), QString::number(m_mpContract->value()));
    s.setSetting(QStringLiteral("gamification.mp_daily_review"), QString::number(m_mpDailyRev->value()));
    s.setSetting(QStringLiteral("gamification.mp_streak_day"), QString::number(m_mpStreakDay->value()));
    s.setSetting(QStringLiteral("gamification.consequence_max_level"), QString::number(m_conseqMaxLvl->value()));

    s.setSetting(QStringLiteral("reminders.enabled"), m_remEnabled->isChecked() ? QStringLiteral("1") : QStringLiteral("0"));
    s.setSetting(QStringLiteral("reminders.builtin_enabled"), m_remBuiltin->isChecked() ? QStringLiteral("1") : QStringLiteral("0"));
    s.setSetting(QStringLiteral("reminders.mute_deep_work"), m_remMuteDeep->isChecked() ? QStringLiteral("1") : QStringLiteral("0"));
    s.setSetting(QStringLiteral("reminders.milestone_notifications"), m_remMilestoneNotifs->isChecked() ? QStringLiteral("1") : QStringLiteral("0"));
    s.setSetting(QStringLiteral("reminders.quiet_start_hour"), QString::number(m_quietStart->value()));
    s.setSetting(QStringLiteral("reminders.quiet_end_hour"), QString::number(m_quietEnd->value()));
    s.setSetting(QStringLiteral("appearance.animations"), m_animations->isChecked() ? QStringLiteral("1") : QStringLiteral("0"));

    m_app.timer().reloadConfig();
    m_app.refreshEvaluations();
    emit floatingSettingsChanged();
    emit settingsApplied();
    QMessageBox::information(this, QStringLiteral("Settings Saved"), QStringLiteral("All preferences have been saved to the local database."));
}

void SettingsPage::exportCsv() {
    const QString dir = QFileDialog::getExistingDirectory(this, QStringLiteral("Choose Folder for CSV Export"));
    if (dir.isEmpty()) return;
    QString err;
    if (m_app.db().exportAllToCsvDirectory(dir, &err)) {
        QMessageBox::information(this, QStringLiteral("CSV Export Complete"), QStringLiteral("Exported all Momentum tables to:\n%1").arg(dir));
    } else {
        QMessageBox::warning(this, QStringLiteral("CSV Export Failed"), err);
    }
}

void SettingsPage::backupDatabase() {
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Save Database Backup"),
                                                      QStringLiteral("momentum-backup.db"),
                                                      QStringLiteral("SQLite Database (*.db)"));
    if (path.isEmpty()) return;
    QString err;
    if (m_app.db().backupTo(path, &err)) {
        QMessageBox::information(this, QStringLiteral("Backup Created"), QStringLiteral("Database backup saved to:\n%1").arg(path));
    } else {
        QMessageBox::warning(this, QStringLiteral("Backup Failed"), err);
    }
}

void SettingsPage::restoreDatabase() {
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Select Backup Database to Restore"),
                                                      QString(), QStringLiteral("SQLite Database (*.db)"));
    if (path.isEmpty()) return;
    if (QMessageBox::question(this, QStringLiteral("Confirm Restore"),
        QStringLiteral("Replace current Momentum data with this backup? Current data will be overwritten.")) != QMessageBox::Yes) {
        return;
    }
    QString err;
    if (m_app.db().restoreFrom(path, &err)) {
        m_app.timer().initialize();
        loadFromConfig();
        m_app.refreshEvaluations();
        QMessageBox::information(this, QStringLiteral("Restore Complete"), QStringLiteral("Backup restored successfully."));
    } else {
        QMessageBox::warning(this, QStringLiteral("Restore Failed"), err);
    }
}

void SettingsPage::resetDatabase() {
    if (QMessageBox::warning(this, QStringLiteral("Confirm Full Reset"),
        QStringLiteral("This permanently deletes ALL tasks, sessions, streaks, MP, XP, achievements, and North Star entries.\n\nAre you sure?"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    QString err;
    if (m_app.db().resetAllData(&err)) {
        m_app.timer().initialize();
        loadFromConfig();
        m_app.refreshEvaluations();
        QMessageBox::information(this, QStringLiteral("Reset Complete"), QStringLiteral("Momentum has been reset to a fresh local database."));
    } else {
        QMessageBox::warning(this, QStringLiteral("Reset Failed"), err);
    }
}

} // namespace momentum
