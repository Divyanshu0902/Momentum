#include "TimerEngine.h"
#include "../utils/TimeUtils.h"

#include <QDate>

namespace momentum {

static constexpr int kStudyMilestones[] = {30, 60, 90, 120, 180, 240};

TimerEngine::TimerEngine(SessionRepository& sessions,
                         TaskRepository& tasks,
                         NorthStarRepository& settings,
                         QObject* parent)
    : QObject(parent),
      m_sessions(sessions),
      m_tasks(tasks),
      m_settings(settings) {
    m_heartbeat.setInterval(250);
    connect(&m_heartbeat, &QTimer::timeout, this, &TimerEngine::onHeartbeat);
}

void TimerEngine::initialize() {
    reloadConfig();
    const QString todayKey = QStringLiteral("day_") + timeutil::todayLocalDateStr();
    const TimerPersistedState st = m_sessions.loadTimerState();

    m_mode = st.mode;
    m_phase = st.phase;
    m_activeTaskId = st.activeTaskId;
    m_sessionNotes = st.sessionNotes;
    m_completedFocusCycles = st.completedFocusCycles;
    m_blockKey = st.blockKey.isEmpty() ? todayKey : st.blockKey;

    if (m_blockKey != todayKey) {
        m_blockKey = todayKey;
        m_blockBaseStudyMs = m_sessions.totalActiveStudySecondsForDate(timeutil::todayLocalDateStr()) * 1000;
    } else {
        // Sync baseline with persisted DB study time for today if idle
        qint64 dbStudyMs = m_sessions.totalActiveStudySecondsForDate(timeutil::todayLocalDateStr()) * 1000;
        m_blockBaseStudyMs = qMax(st.currentBlockStudyMs, dbStudyMs);
    }

    if (st.mode == TimerMode::Pomodoro) {
        m_plannedSeconds = st.plannedSeconds > 0 ? st.plannedSeconds : durationSecondsForPhase(m_phase);
    } else {
        m_plannedSeconds = 0;
    }

    // Recover active/paused state safely into Paused so closed app downtime isn't counted as study time
    if (st.status == TimerRunStatus::Running || st.status == TimerRunStatus::Paused) {
        m_accumulatedActiveMs = st.accumulatedActiveMs;
        m_accumulatedBreakMs = st.accumulatedBreakMs;
        m_startedUtc = st.startedUtc;
        m_status = TimerRunStatus::Paused;
        m_breakSegmentClock.invalidate();
        persistState();
    } else {
        m_accumulatedActiveMs = 0;
        m_accumulatedBreakMs = 0;
        m_breakSegmentClock.invalidate();
        m_status = TimerRunStatus::Idle;
    }

    emit stateChanged();
    emit ticked();
}

void TimerEngine::reloadConfig() {
    m_focusMinutes = qMax(1, m_settings.getIntSetting(QStringLiteral("timer.focus_minutes"), 40));
    m_shortBreakMinutes = qMax(1, m_settings.getIntSetting(QStringLiteral("timer.short_break_minutes"), 10));
    m_longBreakMinutes = qMax(1, m_settings.getIntSetting(QStringLiteral("timer.long_break_minutes"), 20));
    m_longBreakInterval = qMax(1, m_settings.getIntSetting(QStringLiteral("timer.long_break_interval"), 4));

    if (m_status == TimerRunStatus::Idle && m_mode == TimerMode::Pomodoro) {
        m_plannedSeconds = durationSecondsForPhase(m_phase);
        emit stateChanged();
        emit ticked();
    }
}

int TimerEngine::durationSecondsForPhase(PomodoroPhase phase) const {
    switch (phase) {
    case PomodoroPhase::Focus: return m_focusMinutes * 60;
    case PomodoroPhase::ShortBreak: return m_shortBreakMinutes * 60;
    case PomodoroPhase::LongBreak: return m_longBreakMinutes * 60;
    }
    return m_focusMinutes * 60;
}

QString TimerEngine::activeTaskTitle() const {
    if (m_activeTaskId <= 0) return QString();
    auto t = m_tasks.findById(m_activeTaskId);
    return t ? t->title : QString();
}

qint64 TimerEngine::currentElapsedMs() const {
    if (m_status == TimerRunStatus::Running && m_segmentClock.isValid()) {
        return m_accumulatedActiveMs + m_segmentClock.elapsed();
    }
    return m_accumulatedActiveMs;
}

qint64 TimerEngine::currentBreakElapsedMs() const {
    if (m_mode == TimerMode::Stopwatch && m_status == TimerRunStatus::Paused && m_breakSegmentClock.isValid()) {
        return m_accumulatedBreakMs + m_breakSegmentClock.elapsed();
    }
    return m_accumulatedBreakMs;
}

int TimerEngine::elapsedSeconds() const {
    return static_cast<int>(currentElapsedMs() / 1000);
}

int TimerEngine::stopwatchBreakSeconds() const {
    return static_cast<int>(currentBreakElapsedMs() / 1000);
}

int TimerEngine::remainingSeconds() const {
    if (m_mode != TimerMode::Pomodoro) return 0;
    int rem = m_plannedSeconds - elapsedSeconds();
    return qMax(0, rem);
}

qint64 TimerEngine::todayStudySeconds() const {
    qint64 dbSec = m_sessions.totalActiveStudySecondsForDate(timeutil::todayLocalDateStr());
    bool isStudyActive = (m_mode == TimerMode::Stopwatch || (m_mode == TimerMode::Pomodoro && m_phase == PomodoroPhase::Focus));
    if (isStudyActive && (m_status == TimerRunStatus::Running || m_status == TimerRunStatus::Paused)) {
        return dbSec + (currentElapsedMs() / 1000);
    }
    return dbSec;
}

qint64 TimerEngine::currentBlockStudySeconds() const {
    bool isStudyActive = (m_mode == TimerMode::Stopwatch || (m_mode == TimerMode::Pomodoro && m_phase == PomodoroPhase::Focus));
    qint64 ms = m_blockBaseStudyMs + (isStudyActive ? currentElapsedMs() : 0);
    return ms / 1000;
}

int TimerEngine::nextStudyMilestoneMinutes() const {
    const qint64 mins = currentBlockStudySeconds() / 60;
    for (int m : kStudyMilestones) {
        if (mins < m || !m_sessions.hasStudyMilestoneAward(m_blockKey, m)) {
            if (mins < m) return m;
        }
    }
    return 0;
}

void TimerEngine::setMode(TimerMode mode) {
    if (m_mode == mode) return;
    if (m_status != TimerRunStatus::Idle) {
        // Do not discard an active running/paused session silently; user must stop/reset first
        return;
    }
    m_mode = mode;
    m_accumulatedActiveMs = 0;
    m_accumulatedBreakMs = 0;
    m_breakSegmentClock.invalidate();
    if (m_mode == TimerMode::Pomodoro) {
        m_plannedSeconds = durationSecondsForPhase(m_phase);
    } else {
        m_plannedSeconds = 0;
    }
    persistState();
    emit stateChanged();
    emit ticked();
}

void TimerEngine::setPomodoroPhase(PomodoroPhase phase) {
    if (m_status != TimerRunStatus::Idle) return;
    m_mode = TimerMode::Pomodoro;
    m_phase = phase;
    m_plannedSeconds = durationSecondsForPhase(phase);
    m_accumulatedActiveMs = 0;
    persistState();
    emit stateChanged();
    emit ticked();
}

void TimerEngine::setActiveTask(qint64 taskId) {
    if (m_activeTaskId == taskId) {
        if (taskId > 0) {
            auto t = m_tasks.findById(taskId);
            if (t && t->status == TaskStatus::Todo) {
                m_tasks.setStatus(taskId, TaskStatus::InProgress);
                emit activeTaskChanged(taskId);
                emit stateChanged();
            }
        }
        return;
    }

    // Save current elapsed progress on the previous task and reset the timer when switching mid-session
    if (m_status != TimerRunStatus::Idle) {
        if (m_mode == TimerMode::Stopwatch) {
            stopStopwatchAndSave();
        } else {
            if (m_phase == PomodoroPhase::Focus) {
                finalizePomodoroSession(QStringLiteral("task_switched"), false);
            } else {
                skipBreak();
            }
        }
    }

    m_activeTaskId = taskId;
    if (taskId > 0) {
        // Put newly selected task in Active Tasks board (InProgress);
        // any unfinished previous task remains in InProgress for multitasking.
        auto t = m_tasks.findById(taskId);
        if (t && t->status == TaskStatus::Todo) {
            m_tasks.setStatus(taskId, TaskStatus::InProgress);
        }
    }

    persistState();
    emit activeTaskChanged(taskId);
    emit stateChanged();
    emit ticked();
}

void TimerEngine::setSessionNotes(const QString& notes) {
    m_sessionNotes = notes;
    persistState();
    emit stateChanged();
}

void TimerEngine::resetBlockIfNewDay() {
    const QString todayKey = QStringLiteral("day_") + timeutil::todayLocalDateStr();
    if (m_blockKey != todayKey) {
        m_blockKey = todayKey;
        m_blockBaseStudyMs = m_sessions.totalActiveStudySecondsForDate(timeutil::todayLocalDateStr()) * 1000;
    }
}

void TimerEngine::start() {
    if (m_status == TimerRunStatus::Running) return;
    if (m_status == TimerRunStatus::Paused) {
        resume();
        return;
    }
    resetBlockIfNewDay();
    m_accumulatedActiveMs = 0;
    m_accumulatedBreakMs = 0;
    m_breakSegmentClock.invalidate();
    m_startedUtc = timeutil::nowUtcIso();
    if (m_mode == TimerMode::Pomodoro) {
        m_plannedSeconds = durationSecondsForPhase(m_phase);
    }
    m_status = TimerRunStatus::Running;
    m_segmentClock.restart();
    m_heartbeat.start();
    persistState();
    emit stateChanged();
    emit ticked();
}

void TimerEngine::pause() {
    if (m_status != TimerRunStatus::Running) return;
    if (m_segmentClock.isValid()) {
        m_accumulatedActiveMs += m_segmentClock.elapsed();
    }
    m_status = TimerRunStatus::Paused;
    if (m_mode == TimerMode::Stopwatch) {
        // In Normal Stopwatch mode, pausing stops the study timer and runs the break timer
        m_breakSegmentClock.restart();
        if (!m_heartbeat.isActive()) m_heartbeat.start();
    } else {
        m_heartbeat.stop();
    }
    persistState();
    emit stateChanged();
    emit ticked();
}

void TimerEngine::resume() {
    if (m_status != TimerRunStatus::Paused) return;
    resetBlockIfNewDay();
    if (m_mode == TimerMode::Stopwatch && m_breakSegmentClock.isValid()) {
        m_accumulatedBreakMs += m_breakSegmentClock.elapsed();
    }
    m_breakSegmentClock.invalidate();
    m_status = TimerRunStatus::Running;
    m_segmentClock.restart();
    m_heartbeat.start();
    persistState();
    emit stateChanged();
    emit ticked();
}

void TimerEngine::reset() {
    m_heartbeat.stop();
    m_status = TimerRunStatus::Idle;
    m_accumulatedActiveMs = 0;
    m_accumulatedBreakMs = 0;
    m_breakSegmentClock.invalidate();
    m_startedUtc.clear();
    if (m_mode == TimerMode::Pomodoro) {
        m_plannedSeconds = durationSecondsForPhase(m_phase);
    }
    persistState();
    emit stateChanged();
    emit ticked();
}

void TimerEngine::stopStopwatchAndSave() {
    if (m_mode != TimerMode::Stopwatch || m_status == TimerRunStatus::Idle) return;
    const qint64 elapsedMs = currentElapsedMs();
    const qint64 breakMs = currentBreakElapsedMs();
    m_heartbeat.stop();

    const int actualSec = static_cast<int>(elapsedMs / 1000);
    const int breakSec = static_cast<int>(breakMs / 1000);
    m_status = TimerRunStatus::Idle;
    m_accumulatedActiveMs = 0;
    m_accumulatedBreakMs = 0;
    m_breakSegmentClock.invalidate();

    if (actualSec > 0) {
        StudySession s;
        s.taskId = m_activeTaskId;
        s.actualSeconds = actualSec;
        s.breakSeconds = breakSec;
        s.description = m_sessionNotes;
        s.isManual = false;
        s.startedAtUtc = m_startedUtc.isEmpty() ? timeutil::nowUtcIso() : m_startedUtc;
        s.endedAtUtc = timeutil::nowUtcIso();
        s.localDate = timeutil::todayLocalDateStr();
        s.id = m_sessions.insertStudySession(s);
        if (s.taskId > 0) {
            m_tasks.addActualSeconds(s.taskId, actualSec);
            s.taskTitle = activeTaskTitle();
        }
        m_blockBaseStudyMs += elapsedMs;
        evaluateMilestones(m_blockBaseStudyMs);
        emit studySessionSaved(s);
    }

    m_startedUtc.clear();
    persistState();
    emit stateChanged();
    emit ticked();
}

void TimerEngine::terminatePomodoroEarly(bool emergencyOverride) {
    if (m_mode != TimerMode::Pomodoro || m_status == TimerRunStatus::Idle) return;
    finalizePomodoroSession(emergencyOverride ? QStringLiteral("emergency_override") : QStringLiteral("terminated_early"),
                            emergencyOverride);
}

void TimerEngine::skipBreak() {
    if (m_mode != TimerMode::Pomodoro || m_phase == PomodoroPhase::Focus) return;
    m_heartbeat.stop();
    m_status = TimerRunStatus::Idle;
    m_accumulatedActiveMs = 0;
    m_startedUtc.clear();
    m_phase = PomodoroPhase::Focus;
    m_plannedSeconds = durationSecondsForPhase(PomodoroPhase::Focus);
    persistState();
    emit stateChanged();
    emit ticked();
}

void TimerEngine::finalizePomodoroSession(const QString& status, bool emergencyOverride) {
    const qint64 elapsedMs = currentElapsedMs();
    m_heartbeat.stop();

    const int actualSec = (status == QLatin1String("completed"))
        ? qMax(m_plannedSeconds, static_cast<int>(elapsedMs / 1000))
        : static_cast<int>(elapsedMs / 1000);

    const PomodoroPhase finishedPhase = m_phase;
    QString modeStr = QStringLiteral("focus");
    if (finishedPhase == PomodoroPhase::ShortBreak) modeStr = QStringLiteral("short_break");
    else if (finishedPhase == PomodoroPhase::LongBreak) modeStr = QStringLiteral("long_break");

    FocusSession fs;
    fs.taskId = (finishedPhase == PomodoroPhase::Focus) ? m_activeTaskId : 0;
    fs.mode = modeStr;
    fs.plannedSeconds = m_plannedSeconds;
    fs.actualSeconds = actualSec;
    fs.status = status;
    fs.notes = m_sessionNotes;
    fs.startedAtUtc = m_startedUtc.isEmpty() ? timeutil::nowUtcIso() : m_startedUtc;
    fs.endedAtUtc = timeutil::nowUtcIso();
    fs.localDate = timeutil::todayLocalDateStr();
    fs.isEmergencyOverride = emergencyOverride;

    if (actualSec > 0) {
        fs.id = m_sessions.insertFocusSession(fs);
        if (finishedPhase == PomodoroPhase::Focus) {
            if (fs.taskId > 0) {
                m_tasks.addActualSeconds(fs.taskId, actualSec);
                fs.taskTitle = activeTaskTitle();
            }
            m_blockBaseStudyMs += static_cast<qint64>(actualSec) * 1000;
            evaluateMilestones(m_blockBaseStudyMs);
        }
    }

    m_status = TimerRunStatus::Idle;
    m_accumulatedActiveMs = 0;
    m_startedUtc.clear();

    if (status == QLatin1String("completed")) {
        if (finishedPhase == PomodoroPhase::Focus) {
            ++m_completedFocusCycles;
            m_phase = (m_completedFocusCycles % m_longBreakInterval == 0)
                ? PomodoroPhase::LongBreak
                : PomodoroPhase::ShortBreak;
        } else {
            m_phase = PomodoroPhase::Focus;
        }
    } else {
        m_phase = PomodoroPhase::Focus;
    }

    m_plannedSeconds = durationSecondsForPhase(m_phase);
    persistState();

    if (fs.id > 0) {
        emit focusSessionSaved(fs);
    }
    if (status == QLatin1String("completed")) {
        emit phaseCompleted(finishedPhase);
    }
    emit stateChanged();
    emit ticked();
}

qint64 TimerEngine::recordManualStudySession(qint64 taskId, int minutes, const QString& description, const QString& localDate) {
    if (minutes <= 0) return 0;
    const QString targetDate = localDate.isEmpty() ? timeutil::todayLocalDateStr() : localDate;
    const QDateTime endDt = QDateTime::currentDateTimeUtc();
    const QDateTime startDt = endDt.addSecs(-minutes * 60);

    StudySession s;
    s.taskId = taskId;
    s.actualSeconds = minutes * 60;
    s.description = description;
    s.isManual = true;
    s.startedAtUtc = startDt.toString(Qt::ISODateWithMs);
    s.endedAtUtc = endDt.toString(Qt::ISODateWithMs);
    s.localDate = targetDate;
    s.id = m_sessions.insertStudySession(s);

    if (s.id > 0) {
        if (taskId > 0) {
            m_tasks.addActualSeconds(taskId, s.actualSeconds);
            auto t = m_tasks.findById(taskId);
            if (t) s.taskTitle = t->title;
        }
        if (targetDate == timeutil::todayLocalDateStr()) {
            m_blockBaseStudyMs += static_cast<qint64>(s.actualSeconds) * 1000;
            evaluateMilestones(m_blockBaseStudyMs);
        }
        emit studySessionSaved(s);
        emit stateChanged();
    }
    return s.id;
}

qint64 TimerEngine::captureDistraction(const QString& category, const QString& description) {
    if (description.trimmed().isEmpty()) return 0;
    Distraction d;
    if (m_status != TimerRunStatus::Idle) {
        d.sessionType = (m_mode == TimerMode::Pomodoro) ? QStringLiteral("pomodoro") : QStringLiteral("stopwatch");
    } else {
        d.sessionType = QStringLiteral("general");
    }
    d.category = category;
    d.description = description.trimmed();
    d.createdAtUtc = timeutil::nowUtcIso();
    d.localDate = timeutil::todayLocalDateStr();
    d.id = m_sessions.insertDistraction(d);
    if (d.id > 0) {
        emit distractionCaptured(d);
    }
    return d.id;
}

void TimerEngine::advanceActiveTimeForTesting(qint64 ms) {
    if (m_status != TimerRunStatus::Running || ms <= 0) return;
    m_accumulatedActiveMs += ms;
    onHeartbeat();
}

void TimerEngine::advanceBreakTimeForTesting(qint64 ms) {
    if (m_mode != TimerMode::Stopwatch || m_status != TimerRunStatus::Paused || ms <= 0) return;
    m_accumulatedBreakMs += ms;
    onHeartbeat();
}

void TimerEngine::forcePersistState() {
    persistState();
}

void TimerEngine::onHeartbeat() {
    const bool isStopwatchBreak = (m_mode == TimerMode::Stopwatch && m_status == TimerRunStatus::Paused);
    if (m_status != TimerRunStatus::Running && !isStopwatchBreak) return;

    if (m_status == TimerRunStatus::Running) {
        const qint64 elapsedMs = currentElapsedMs();
        const bool isStudyActive = (m_mode == TimerMode::Stopwatch || (m_mode == TimerMode::Pomodoro && m_phase == PomodoroPhase::Focus));

        if (isStudyActive) {
            evaluateMilestones(m_blockBaseStudyMs + elapsedMs);
        }

        if (m_mode == TimerMode::Pomodoro && (elapsedMs / 1000) >= m_plannedSeconds) {
            finalizePomodoroSession(QStringLiteral("completed"), false);
            return;
        }
    }

    ++m_persistTickCounter;
    if (m_persistTickCounter >= 20) { // every ~5 seconds
        m_persistTickCounter = 0;
        persistState();
    }
    emit ticked();
}

void TimerEngine::evaluateMilestones(qint64 totalBlockMs) {
    const qint64 mins = totalBlockMs / 60000;
    const QString today = timeutil::todayLocalDateStr();
    if (m_blockKey.isEmpty()) {
        m_blockKey = QStringLiteral("day_") + today;
    }
    for (int m : kStudyMilestones) {
        if (mins >= m && !m_sessions.hasStudyMilestoneAward(m_blockKey, m)) {
            if (m_sessions.recordStudyMilestoneAward(today, m_blockKey, m)) {
                emit studyMilestoneReached(m, m_blockKey);
            }
        }
    }
}

void TimerEngine::persistState() {
    TimerPersistedState st;
    st.mode = m_mode;
    st.phase = m_phase;
    st.status = m_status;
    st.activeTaskId = m_activeTaskId;
    st.plannedSeconds = m_plannedSeconds;
    st.accumulatedActiveMs = currentElapsedMs();
    st.accumulatedBreakMs = currentBreakElapsedMs();
    st.currentBlockStudyMs = m_blockBaseStudyMs;
    st.blockKey = m_blockKey;
    st.sessionNotes = m_sessionNotes;
    st.startedUtc = m_startedUtc;
    st.lastTickUtc = timeutil::nowUtcIso();
    st.completedFocusCycles = m_completedFocusCycles;
    m_sessions.saveTimerState(st);
}

} // namespace momentum
