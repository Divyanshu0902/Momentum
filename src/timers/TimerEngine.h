#pragma once

#include "../models/DomainModels.h"
#include "../repositories/NorthStarRepository.h"
#include "../repositories/SessionRepository.h"
#include "../repositories/TaskRepository.h"

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>

namespace momentum {

class TimerEngine : public QObject {
    Q_OBJECT
public:
    TimerEngine(SessionRepository& sessions,
                TaskRepository& tasks,
                NorthStarRepository& settings,
                QObject* parent = nullptr);

    void initialize();

    // Accessors
    TimerMode mode() const { return m_mode; }
    PomodoroPhase pomodoroPhase() const { return m_phase; }
    TimerRunStatus runStatus() const { return m_status; }
    qint64 activeTaskId() const { return m_activeTaskId; }
    QString activeTaskTitle() const;
    QString sessionNotes() const { return m_sessionNotes; }
    int plannedSeconds() const { return m_plannedSeconds; }
    int completedFocusCycles() const { return m_completedFocusCycles; }

    qint64 currentElapsedMs() const;
    qint64 currentBreakElapsedMs() const;
    int remainingSeconds() const; // Pomodoro only
    int elapsedSeconds() const;   // Both modes
    int stopwatchBreakSeconds() const; // Stopwatch paused/break duration
    qint64 todayStudySeconds() const;
    qint64 currentBlockStudySeconds() const;
    int nextStudyMilestoneMinutes() const;

    // Configuration reload
    void reloadConfig();

    // Shared controls (used by both MainWindow & FloatingTimerWidget)
    void setMode(TimerMode mode);
    void setPomodoroPhase(PomodoroPhase phase);
    void setActiveTask(qint64 taskId);
    void setSessionNotes(const QString& notes);

    void start();
    void pause();
    void resume();
    void reset();
    void stopStopwatchAndSave();
    void terminatePomodoroEarly(bool emergencyOverride = false);
    void skipBreak();

    // Manual study entry (Stopwatch / Study log)
    qint64 recordManualStudySession(qint64 taskId, int minutes, const QString& description, const QString& localDate = QString());

    // Distraction capture
    qint64 captureDistraction(const QString& category, const QString& description);

    // Deterministic testing support
    void advanceActiveTimeForTesting(qint64 ms);
    void advanceBreakTimeForTesting(qint64 ms);
    void forcePersistState();

signals:
    void ticked();
    void stateChanged();
    void activeTaskChanged(qint64 newTaskId);
    void focusSessionSaved(const FocusSession& session);
    void studySessionSaved(const StudySession& session);
    void studyMilestoneReached(int milestoneMinutes, const QString& blockKey);
    void distractionCaptured(const Distraction& distraction);
    void phaseCompleted(PomodoroPhase completedPhase);

private slots:
    void onHeartbeat();

private:
    int durationSecondsForPhase(PomodoroPhase phase) const;
    void finalizePomodoroSession(const QString& status, bool emergencyOverride);
    void evaluateMilestones(qint64 totalBlockMs);
    void persistState();
    void resetBlockIfNewDay();

    SessionRepository& m_sessions;
    TaskRepository& m_tasks;
    NorthStarRepository& m_settings;

    QTimer m_heartbeat;
    QElapsedTimer m_segmentClock;
    QElapsedTimer m_breakSegmentClock;

    TimerMode m_mode = TimerMode::Pomodoro;
    PomodoroPhase m_phase = PomodoroPhase::Focus;
    TimerRunStatus m_status = TimerRunStatus::Idle;
    qint64 m_activeTaskId = 0;
    int m_plannedSeconds = 40 * 60;
    qint64 m_accumulatedActiveMs = 0;
    qint64 m_accumulatedBreakMs = 0;
    qint64 m_blockBaseStudyMs = 0; // active study ms accumulated prior to current running session
    QString m_blockKey;
    QString m_sessionNotes;
    QString m_startedUtc;
    int m_completedFocusCycles = 0;
    int m_persistTickCounter = 0;

    int m_focusMinutes = 40;
    int m_shortBreakMinutes = 10;
    int m_longBreakMinutes = 20;
    int m_longBreakInterval = 4;
};

} // namespace momentum
