#include "PomodoroPage.h"
#include "../components/CircularTimerWidget.h"
#include "../../core/Theme.h"
#include "../../utils/TimeUtils.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

namespace momentum {

PomodoroPage::PomodoroPage(ApplicationController& app, QWidget* parent)
    : QWidget(parent), m_app(app) {
    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(16);

    // Left panel: Timer studio
    auto* leftCard = new QFrame();
    leftCard->setObjectName(QStringLiteral("Card"));
    auto* leftLay = new QVBoxLayout(leftCard);
    leftLay->setContentsMargins(24, 20, 24, 20);
    leftLay->setSpacing(14);

    // Mode switcher bar
    auto* modeRow = new QHBoxLayout();
    m_pomoModeBtn = new QPushButton(QStringLiteral("Pomodoro"));
    m_swModeBtn = new QPushButton(QStringLiteral("Normal Stopwatch"));
    auto* manualBtn = new QPushButton(QStringLiteral("+ Log Manual Study"));
    connect(m_pomoModeBtn, &QPushButton::clicked, this, [this]() { m_app.timer().setMode(TimerMode::Pomodoro); });
    connect(m_swModeBtn, &QPushButton::clicked, this, [this]() { m_app.timer().setMode(TimerMode::Stopwatch); });
    connect(manualBtn, &QPushButton::clicked, this, &PomodoroPage::openManualEntryDialog);
    modeRow->addWidget(m_pomoModeBtn);
    modeRow->addWidget(m_swModeBtn);
    modeRow->addStretch();
    modeRow->addWidget(manualBtn);
    leftLay->addLayout(modeRow);

    // Task & phase selectors
    auto* selRow = new QHBoxLayout();
    m_phaseCombo = new QComboBox();
    m_phaseCombo->addItem(QStringLiteral("Focus"), static_cast<int>(PomodoroPhase::Focus));
    m_phaseCombo->addItem(QStringLiteral("Short Break"), static_cast<int>(PomodoroPhase::ShortBreak));
    m_phaseCombo->addItem(QStringLiteral("Long Break"), static_cast<int>(PomodoroPhase::LongBreak));
    connect(m_phaseCombo, QOverload<int>::of(&QComboBox::activated), this, [this](int idx) {
        auto ph = static_cast<PomodoroPhase>(m_phaseCombo->itemData(idx).toInt());
        m_app.timer().setPomodoroPhase(ph);
    });

    m_taskCombo = new QComboBox();
    connect(m_taskCombo, QOverload<int>::of(&QComboBox::activated), this, [this](int idx) {
        m_app.timer().setActiveTask(m_taskCombo->itemData(idx).toLongLong());
    });

    selRow->addWidget(m_phaseCombo, 1);
    selRow->addWidget(m_taskCombo, 2);
    leftLay->addLayout(selRow);

    m_notesEdit = new QLineEdit();
    m_notesEdit->setPlaceholderText(QStringLiteral("Optional session intention or notes..."));
    connect(m_notesEdit, &QLineEdit::editingFinished, this, [this]() {
        m_app.timer().setSessionNotes(m_notesEdit->text());
    });
    leftLay->addWidget(m_notesEdit);

    // Circular timer widget
    m_dial = new CircularTimerWidget();
    leftLay->addWidget(m_dial, 1);

    // Controls
    auto* ctrlRow = new QHBoxLayout();
    ctrlRow->setSpacing(10);
    m_startBtn = new QPushButton(QStringLiteral("Start"));
    m_startBtn->setObjectName(QStringLiteral("PrimaryButton"));
    m_pauseBtn = new QPushButton(QStringLiteral("Pause"));
    m_stopBtn = new QPushButton(QStringLiteral("Stop && Save"));
    m_stopBtn->setObjectName(QStringLiteral("SuccessButton"));
    m_resetBtn = new QPushButton(QStringLiteral("Reset"));
    m_emergencyBtn = new QPushButton(QStringLiteral("End Early"));
    m_emergencyBtn->setObjectName(QStringLiteral("DangerButton"));
    m_skipBreakBtn = new QPushButton(QStringLiteral("Skip Break"));

    connect(m_startBtn, &QPushButton::clicked, this, [this]() {
        m_app.timer().setSessionNotes(m_notesEdit->text());
        if (m_app.timer().runStatus() == TimerRunStatus::Paused) m_app.timer().resume();
        else m_app.timer().start();
    });
    connect(m_pauseBtn, &QPushButton::clicked, this, [this]() { m_app.timer().pause(); });
    connect(m_stopBtn, &QPushButton::clicked, this, [this]() {
        m_app.timer().setSessionNotes(m_notesEdit->text());
        m_app.timer().stopStopwatchAndSave();
    });
    connect(m_resetBtn, &QPushButton::clicked, this, [this]() { m_app.timer().reset(); });
    connect(m_emergencyBtn, &QPushButton::clicked, this, [this]() {
        auto ans = QMessageBox::question(this, QStringLiteral("End Pomodoro Early"),
            QStringLiteral("Save elapsed active time and end this session early?\nClick Yes for normal early stop, or Cancel to continue."));
        if (ans == QMessageBox::Yes) {
            m_app.timer().terminatePomodoroEarly(true);
        }
    });
    connect(m_skipBreakBtn, &QPushButton::clicked, this, [this]() { m_app.timer().skipBreak(); });

    auto makeDualChip = [](const QString& capText, QLabel*& valLabel) -> QFrame* {
        auto* chip = new QFrame();
        chip->setStyleSheet(QStringLiteral("QFrame { background:#181818; border:1px solid #303030; border-radius:8px; }"));
        auto* lay = new QVBoxLayout(chip);
        lay->setContentsMargins(10, 4, 10, 4);
        lay->setSpacing(0);
        auto* cap = new QLabel(capText);
        cap->setAlignment(Qt::AlignCenter);
        cap->setStyleSheet(QStringLiteral("color:#8E8E8E; font-size:9px; font-weight:700; letter-spacing:0.6px; border:none; background:transparent;"));
        valLabel = new QLabel(QStringLiteral("00:00"));
        valLabel->setAlignment(Qt::AlignCenter);
        valLabel->setStyleSheet(QStringLiteral("color:#F4F4F4; font-size:14px; font-weight:700; border:none; background:transparent;"));
        lay->addWidget(cap);
        lay->addWidget(valLabel);
        return chip;
    };

    m_swStudyChip = makeDualChip(QStringLiteral("STUDY"), m_swStudyClock);
    m_swStudyChip->setToolTip(QStringLiteral("Active study time (runs when active, stops on Pause)"));
    m_swStudyChip->setVisible(false);

    m_swBreakChip = makeDualChip(QStringLiteral("BREAK"), m_swBreakClock);
    m_swBreakChip->setToolTip(QStringLiteral("Pause/break timer (runs when paused, stops on Resume; excluded from study stats)"));
    m_swBreakChip->setVisible(false);

    ctrlRow->addWidget(m_swStudyChip);
    ctrlRow->addWidget(m_startBtn);
    ctrlRow->addWidget(m_pauseBtn);
    ctrlRow->addWidget(m_swBreakChip);
    ctrlRow->addWidget(m_stopBtn);
    ctrlRow->addWidget(m_skipBreakBtn);
    ctrlRow->addWidget(m_resetBtn);
    ctrlRow->addWidget(m_emergencyBtn);
    leftLay->addLayout(ctrlRow);

    auto* distBtn = new QPushButton(QStringLiteral("Capture Distraction Thought (Ctrl+Shift+D)"));
    connect(distBtn, &QPushButton::clicked, this, &PomodoroPage::openDistractionDialogRequested);
    leftLay->addWidget(distBtn);

    root->addWidget(leftCard, 3);

    // Right panel: Milestones, Reminder & Session History
    auto* rightCol = new QVBoxLayout();
    rightCol->setSpacing(12);

    auto* msCard = new QFrame();
    msCard->setObjectName(QStringLiteral("Card"));
    auto* msl = new QVBoxLayout(msCard);
    msl->setContentsMargins(16, 14, 16, 14);
    auto* msTitle = new QLabel(QStringLiteral("Cumulative Study Milestones (Today)"));
    msTitle->setObjectName(QStringLiteral("CardTitle"));
    m_blockStudyLabel = new QLabel();
    m_blockStudyLabel->setObjectName(QStringLiteral("AccentText"));
    m_milestonesLabel = new QLabel();
    m_milestonesLabel->setWordWrap(true);
    m_milestonesLabel->setObjectName(QStringLiteral("SecondaryText"));
    msl->addWidget(msTitle);
    msl->addWidget(m_blockStudyLabel);
    msl->addWidget(m_milestonesLabel);
    rightCol->addWidget(msCard);

    auto* remCard = new QFrame();
    remCard->setObjectName(QStringLiteral("Card"));
    auto* rml = new QVBoxLayout(remCard);
    rml->setContentsMargins(16, 14, 16, 14);
    auto* rmTitle = new QLabel(QStringLiteral("Constructive Reminder"));
    rmTitle->setObjectName(QStringLiteral("CardTitle"));
    m_reminderLabel = new QLabel();
    m_reminderLabel->setWordWrap(true);
    m_reminderLabel->setObjectName(QStringLiteral("SecondaryText"));
    rml->addWidget(rmTitle);
    rml->addWidget(m_reminderLabel);
    rightCol->addWidget(remCard);

    auto* histCard = new QFrame();
    histCard->setObjectName(QStringLiteral("Card"));
    auto* hl = new QVBoxLayout(histCard);
    hl->setContentsMargins(16, 14, 16, 14);
    auto* hTitle = new QLabel(QStringLiteral("Recent Focus & Study Sessions"));
    hTitle->setObjectName(QStringLiteral("CardTitle"));
    m_historyTable = new QTableWidget(0, 5);
    m_historyTable->setHorizontalHeaderLabels({QStringLiteral("Type"), QStringLiteral("Task / Notes"), QStringLiteral("Study"), QStringLiteral("Break"), QStringLiteral("When")});
    m_historyTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_historyTable->verticalHeader()->setVisible(false);
    m_historyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    hl->addWidget(hTitle);
    hl->addWidget(m_historyTable, 1);
    rightCol->addWidget(histCard, 1);

    root->addLayout(rightCol, 2);

    connect(&m_app.timer(), &TimerEngine::ticked, this, &PomodoroPage::updateTimerVisuals);
    connect(&m_app.timer(), &TimerEngine::stateChanged, this, &PomodoroPage::refresh);
    connect(&m_app, &ApplicationController::dataChanged, this, &PomodoroPage::refresh);
    refresh();
}

void PomodoroPage::refresh() {
    // Repopulate active task selector preserving selection
    const qint64 curTask = m_app.timer().activeTaskId();
    m_taskCombo->blockSignals(true);
    m_taskCombo->clear();
    m_taskCombo->addItem(QStringLiteral("No Task Linked (Free Study)"), 0);
    int foundIdx = 0;
    const auto tasks = m_app.tasks().listActiveTasks();
    for (int i = 0; i < tasks.size(); ++i) {
        m_taskCombo->addItem(tasks[i].title, tasks[i].id);
        if (tasks[i].id == curTask) foundIdx = i + 1;
    }
    m_taskCombo->setCurrentIndex(foundIdx);
    m_taskCombo->blockSignals(false);

    if (!m_notesEdit->hasFocus()) {
        m_notesEdit->setText(m_app.timer().sessionNotes());
    }

    const bool isPomo = (m_app.timer().mode() == TimerMode::Pomodoro);
    const bool isIdle = (m_app.timer().runStatus() == TimerRunStatus::Idle);
    const bool isRunning = (m_app.timer().runStatus() == TimerRunStatus::Running);
    const bool isPaused = (m_app.timer().runStatus() == TimerRunStatus::Paused);
    const bool isBreak = isPomo && (m_app.timer().pomodoroPhase() != PomodoroPhase::Focus);

    m_pomoModeBtn->setObjectName(isPomo ? QStringLiteral("PrimaryButton") : QString());
    m_swModeBtn->setObjectName(!isPomo ? QStringLiteral("PrimaryButton") : QString());
    m_pomoModeBtn->setEnabled(isIdle || isPomo);
    m_swModeBtn->setEnabled(isIdle || !isPomo);
    m_pomoModeBtn->style()->unpolish(m_pomoModeBtn);
    m_pomoModeBtn->style()->polish(m_pomoModeBtn);
    m_swModeBtn->style()->unpolish(m_swModeBtn);
    m_swModeBtn->style()->polish(m_swModeBtn);

    m_phaseCombo->setVisible(isPomo);
    m_phaseCombo->setEnabled(isIdle);
    m_phaseCombo->blockSignals(true);
    for (int i = 0; i < m_phaseCombo->count(); ++i) {
        if (m_phaseCombo->itemData(i).toInt() == static_cast<int>(m_app.timer().pomodoroPhase())) {
            m_phaseCombo->setCurrentIndex(i);
            break;
        }
    }
    m_phaseCombo->blockSignals(false);

    m_startBtn->setVisible(!isRunning);
    m_startBtn->setText(isPaused ? QStringLiteral("Resume") : QStringLiteral("Start"));
    m_pauseBtn->setVisible(isRunning);
    m_stopBtn->setVisible(!isPomo && !isIdle);
    m_emergencyBtn->setVisible(isPomo && !isIdle && !isBreak);
    m_skipBreakBtn->setVisible(isPomo && isBreak);
    m_resetBtn->setEnabled(!isIdle);

    // Milestones text
    const qint64 blockSec = m_app.timer().currentBlockStudySeconds();
    const int nextM = m_app.timer().nextStudyMilestoneMinutes();
    m_blockStudyLabel->setText(QStringLiteral("Active Study Today: %1 | Next Milestone: %2")
        .arg(timeutil::formatDurationHuman(blockSec))
        .arg(nextM > 0 ? QStringLiteral("%1m").arg(nextM) : QStringLiteral("All reached!")));

    const int msList[] = {30, 60, 90, 120, 180, 240};
    const QString blockKey = QStringLiteral("day_") + timeutil::todayLocalDateStr();
    QStringList chips;
    for (int m : msList) {
        bool hit = m_app.sessions().hasStudyMilestoneAward(blockKey, m) || (blockSec / 60 >= m);
        chips << QStringLiteral("%1 %2m").arg(hit ? QStringLiteral("✓") : QStringLiteral("○")).arg(m);
    }
    m_milestonesLabel->setText(chips.join(QStringLiteral("   ")));

    const QString rem = m_app.reminders().selectMessage(ReminderTrigger::SessionStart);
    m_reminderLabel->setText(rem.isEmpty() ? QStringLiteral("Stay present with the next small step.") : rem);

    // Recent sessions table
    m_historyTable->setRowCount(0);
    const auto focusList = m_app.sessions().listRecentFocusSessions(10);
    const auto studyList = m_app.sessions().listRecentStudySessions(10);

    struct Row { QString type; QString desc; int studySec; int breakSec; QString whenUtc; };
    QList<Row> combined;
    for (const auto& f : focusList) {
        const bool isBrk = (f.mode != QLatin1String("focus"));
        QString label = !isBrk ? QStringLiteral("Pomodoro") : QStringLiteral("Break");
        if (f.status == QLatin1String("terminated_early") || f.status == QLatin1String("emergency_override")) {
            label += QStringLiteral(" (Early)");
        }
        QString desc = f.taskTitle.isEmpty() ? f.notes : f.taskTitle;
        if (desc.isEmpty()) desc = QStringLiteral("Free session");
        combined.append({label, desc, isBrk ? 0 : f.actualSeconds, isBrk ? f.actualSeconds : 0, f.endedAtUtc});
    }
    for (const auto& s : studyList) {
        QString label = s.isManual ? QStringLiteral("Manual Log") : QStringLiteral("Stopwatch");
        QString desc = s.taskTitle.isEmpty() ? s.description : s.taskTitle;
        if (desc.isEmpty()) desc = QStringLiteral("Study session");
        combined.append({label, desc, s.actualSeconds, s.breakSeconds, s.endedAtUtc});
    }
    std::sort(combined.begin(), combined.end(), [](const Row& a, const Row& b) {
        return a.whenUtc > b.whenUtc;
    });

    const int maxRows = qMin(12, combined.size());
    m_historyTable->setRowCount(maxRows);
    for (int i = 0; i < maxRows; ++i) {
        m_historyTable->setItem(i, 0, new QTableWidgetItem(combined[i].type));
        m_historyTable->setItem(i, 1, new QTableWidgetItem(combined[i].desc));
        m_historyTable->setItem(i, 2, new QTableWidgetItem(combined[i].studySec > 0 ? timeutil::formatDurationHuman(combined[i].studySec) : QStringLiteral("0m")));
        m_historyTable->setItem(i, 3, new QTableWidgetItem(combined[i].breakSec > 0 ? timeutil::formatDurationHuman(combined[i].breakSec) : QStringLiteral("0m")));
        m_historyTable->setItem(i, 4, new QTableWidgetItem(timeutil::utcIsoToLocalDisplay(combined[i].whenUtc, QStringLiteral("MM-dd hh:mm AP"))));
    }

    updateTimerVisuals();
}

void PomodoroPage::updateTimerVisuals() {
    const bool isPomo = (m_app.timer().mode() == TimerMode::Pomodoro);
    const bool isRunning = (m_app.timer().runStatus() == TimerRunStatus::Running);
    const bool isBreak = isPomo && (m_app.timer().pomodoroPhase() != PomodoroPhase::Focus);

    QString clockText;
    QString phaseText;
    double progress = 0.0;

    if (isPomo) {
        clockText = timeutil::formatSecondsClock(m_app.timer().remainingSeconds());
        const int planned = qMax(1, m_app.timer().plannedSeconds());
        progress = qBound(0.0, static_cast<double>(m_app.timer().elapsedSeconds()) / planned, 1.0);
        if (m_app.timer().pomodoroPhase() == PomodoroPhase::Focus) phaseText = QStringLiteral("FOCUS");
        else if (m_app.timer().pomodoroPhase() == PomodoroPhase::ShortBreak) phaseText = QStringLiteral("SHORT BREAK");
        else phaseText = QStringLiteral("LONG BREAK");
    } else {
        const int elapsed = m_app.timer().elapsedSeconds();
        clockText = timeutil::formatSecondsClock(elapsed);
        phaseText = QStringLiteral("STOPWATCH");
        progress = static_cast<double>(elapsed % 3600) / 3600.0;
    }

    m_dial->setDisplay(clockText, phaseText, m_app.timer().activeTaskTitle(), progress, isRunning, isBreak);

    m_swStudyChip->setVisible(!isPomo);
    m_swBreakChip->setVisible(!isPomo);
    if (!isPomo) {
        const bool isPaused = (m_app.timer().runStatus() == TimerRunStatus::Paused);
        m_swStudyClock->setText(timeutil::formatSecondsClock(m_app.timer().elapsedSeconds()));
        m_swBreakClock->setText(timeutil::formatSecondsClock(m_app.timer().stopwatchBreakSeconds()));

        m_swStudyChip->setStyleSheet(isRunning
            ? QStringLiteral("QFrame { background:#261C12; border:1px solid #F49A45; border-radius:8px; }")
            : QStringLiteral("QFrame { background:#181818; border:1px solid #303030; border-radius:8px; }"));
        m_swStudyClock->setStyleSheet(isRunning
            ? QStringLiteral("color:#F49A45; font-size:14px; font-weight:700; border:none; background:transparent;")
            : QStringLiteral("color:#B5B5B5; font-size:14px; font-weight:700; border:none; background:transparent;"));

        m_swBreakChip->setStyleSheet(isPaused
            ? QStringLiteral("QFrame { background:#252525; border:1px solid #7A7A7A; border-radius:8px; }")
            : QStringLiteral("QFrame { background:#181818; border:1px solid #303030; border-radius:8px; }"));
        m_swBreakClock->setStyleSheet(isPaused
            ? QStringLiteral("color:#F4F4F4; font-size:14px; font-weight:700; border:none; background:transparent;")
            : QStringLiteral("color:#888888; font-size:14px; font-weight:700; border:none; background:transparent;"));
    }

    m_blockStudyLabel->setText(QStringLiteral("Active Study Today: %1 | Next Milestone: %2")
        .arg(timeutil::formatDurationHuman(m_app.timer().currentBlockStudySeconds()))
        .arg(m_app.timer().nextStudyMilestoneMinutes() > 0
             ? QStringLiteral("%1m").arg(m_app.timer().nextStudyMilestoneMinutes())
             : QStringLiteral("All reached!")));
}

void PomodoroPage::openManualEntryDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Log Manual Study Session"));
    theme::applyDarkTitleBar(&dlg);
    auto* lay = new QFormLayout(&dlg);

    auto* taskBox = new QComboBox();
    taskBox->addItem(QStringLiteral("No Task Linked"), 0);
    for (const auto& t : m_app.tasks().listActiveTasks()) {
        taskBox->addItem(t.title, t.id);
    }

    auto* minSpin = new QSpinBox();
    minSpin->setRange(1, 600);
    minSpin->setValue(30);
    minSpin->setSuffix(QStringLiteral(" min"));

    auto* descEdit = new QLineEdit();
    descEdit->setPlaceholderText(QStringLiteral("What did you study? (Marked as manual entry)"));

    lay->addRow(QStringLiteral("Task:"), taskBox);
    lay->addRow(QStringLiteral("Duration:"), minSpin);
    lay->addRow(QStringLiteral("Description:"), descEdit);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addRow(btns);

    if (dlg.exec() == QDialog::Accepted) {
        m_app.timer().recordManualStudySession(taskBox->currentData().toLongLong(),
                                               minSpin->value(),
                                               descEdit->text());
        refresh();
    }
}

} // namespace momentum
