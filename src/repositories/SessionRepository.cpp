#include "SessionRepository.h"
#include "../utils/TimeUtils.h"

#include <QSqlError>
#include <QSqlQuery>

namespace momentum {

SessionRepository::SessionRepository(DatabaseManager& db) : m_db(db) {}

qint64 SessionRepository::insertFocusSession(const FocusSession& s, QString* errorOut) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "INSERT INTO focus_sessions (task_id, mode, planned_seconds, actual_seconds, status, notes, started_at, ended_at, local_date, is_emergency_override) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    q.addBindValue(s.taskId > 0 ? QVariant(s.taskId) : QVariant());
    q.addBindValue(dbText(s.mode));
    q.addBindValue(s.plannedSeconds);
    q.addBindValue(s.actualSeconds);
    q.addBindValue(dbText(s.status));
    q.addBindValue(dbText(s.notes));
    q.addBindValue(dbText(s.startedAtUtc));
    q.addBindValue(dbText(s.endedAtUtc));
    q.addBindValue(s.localDate.isEmpty() ? timeutil::localDateFromUtcIso(s.endedAtUtc) : s.localDate);
    q.addBindValue(s.isEmergencyOverride ? 1 : 0);
    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return 0;
    }
    return q.lastInsertId().toLongLong();
}

QList<FocusSession> SessionRepository::listRecentFocusSessions(int limit) const {
    QList<FocusSession> list;
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "SELECT f.id, COALESCE(f.task_id, 0), COALESCE(t.title, ''), f.mode, f.planned_seconds, f.actual_seconds, "
        "f.status, f.notes, f.started_at, f.ended_at, f.local_date, f.is_emergency_override "
        "FROM focus_sessions f LEFT JOIN tasks t ON f.task_id = t.id "
        "ORDER BY f.id DESC LIMIT ?"));
    q.addBindValue(limit);
    if (q.exec()) {
        while (q.next()) {
            FocusSession s;
            s.id = q.value(0).toLongLong();
            s.taskId = q.value(1).toLongLong();
            s.taskTitle = q.value(2).toString();
            s.mode = q.value(3).toString();
            s.plannedSeconds = q.value(4).toInt();
            s.actualSeconds = q.value(5).toInt();
            s.status = q.value(6).toString();
            s.notes = q.value(7).toString();
            s.startedAtUtc = q.value(8).toString();
            s.endedAtUtc = q.value(9).toString();
            s.localDate = q.value(10).toString();
            s.isEmergencyOverride = q.value(11).toInt() != 0;
            list.append(s);
        }
    }
    return list;
}

qint64 SessionRepository::totalFocusStudySecondsForDate(const QString& localDate) const {
    QSqlQuery q(m_db.database());
    // Exclude breaks! Only count mode = 'focus'
    q.prepare(QStringLiteral("SELECT COALESCE(SUM(actual_seconds), 0) FROM focus_sessions WHERE local_date = ? AND mode = 'focus'"));
    q.addBindValue(localDate);
    return (q.exec() && q.next()) ? q.value(0).toLongLong() : 0;
}

qint64 SessionRepository::insertStudySession(const StudySession& s, QString* errorOut) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "INSERT INTO study_sessions (task_id, actual_seconds, break_seconds, description, is_manual, started_at, ended_at, local_date) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?)"));
    q.addBindValue(s.taskId > 0 ? QVariant(s.taskId) : QVariant());
    q.addBindValue(s.actualSeconds);
    q.addBindValue(s.breakSeconds);
    q.addBindValue(dbText(s.description));
    q.addBindValue(s.isManual ? 1 : 0);
    q.addBindValue(dbText(s.startedAtUtc));
    q.addBindValue(dbText(s.endedAtUtc));
    q.addBindValue(s.localDate.isEmpty() ? timeutil::localDateFromUtcIso(s.endedAtUtc) : s.localDate);
    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return 0;
    }
    return q.lastInsertId().toLongLong();
}

QList<StudySession> SessionRepository::listRecentStudySessions(int limit) const {
    QList<StudySession> list;
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "SELECT s.id, COALESCE(s.task_id, 0), COALESCE(t.title, ''), s.actual_seconds, s.break_seconds, s.description, "
        "s.is_manual, s.started_at, s.ended_at, s.local_date "
        "FROM study_sessions s LEFT JOIN tasks t ON s.task_id = t.id "
        "ORDER BY s.id DESC LIMIT ?"));
    q.addBindValue(limit);
    if (q.exec()) {
        while (q.next()) {
            StudySession s;
            s.id = q.value(0).toLongLong();
            s.taskId = q.value(1).toLongLong();
            s.taskTitle = q.value(2).toString();
            s.actualSeconds = q.value(3).toInt();
            s.breakSeconds = q.value(4).toInt();
            s.description = q.value(5).toString();
            s.isManual = q.value(6).toInt() != 0;
            s.startedAtUtc = q.value(7).toString();
            s.endedAtUtc = q.value(8).toString();
            s.localDate = q.value(9).toString();
            list.append(s);
        }
    }
    return list;
}

qint64 SessionRepository::totalStopwatchSecondsForDate(const QString& localDate) const {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("SELECT COALESCE(SUM(actual_seconds), 0) FROM study_sessions WHERE local_date = ?"));
    q.addBindValue(localDate);
    return (q.exec() && q.next()) ? q.value(0).toLongLong() : 0;
}

qint64 SessionRepository::totalActiveStudySecondsForDate(const QString& localDate) const {
    return totalFocusStudySecondsForDate(localDate) + totalStopwatchSecondsForDate(localDate);
}

int SessionRepository::countCompletedFocusSessionsTotal() const {
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral("SELECT COUNT(*) FROM focus_sessions WHERE mode = 'focus' AND status = 'completed'"));
    return q.next() ? q.value(0).toInt() : 0;
}

int SessionRepository::countCompletedStudyAndFocusSessionsTotal() const {
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral(
        "SELECT (SELECT COUNT(*) FROM focus_sessions WHERE mode = 'focus' AND actual_seconds >= 60) + "
        "(SELECT COUNT(*) FROM study_sessions WHERE actual_seconds >= 60)"));
    return q.next() ? q.value(0).toInt() : 0;
}

bool SessionRepository::hasStudyMilestoneAward(const QString& blockKey, int milestoneMinutes) const {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("SELECT 1 FROM study_milestone_awards WHERE block_key = ? AND milestone_minutes = ?"));
    q.addBindValue(blockKey);
    q.addBindValue(milestoneMinutes);
    return q.exec() && q.next();
}

bool SessionRepository::recordStudyMilestoneAward(const QString& localDate, const QString& blockKey, int milestoneMinutes) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "INSERT OR IGNORE INTO study_milestone_awards (local_date, block_key, milestone_minutes, awarded_at) "
        "VALUES (?, ?, ?, ?)"));
    q.addBindValue(localDate);
    q.addBindValue(blockKey);
    q.addBindValue(milestoneMinutes);
    q.addBindValue(timeutil::nowUtcIso());
    return q.exec() && q.numRowsAffected() > 0;
}

TimerPersistedState SessionRepository::loadTimerState() const {
    TimerPersistedState st;
    QSqlQuery q(m_db.database());
    if (q.exec(QStringLiteral(
            "SELECT mode, pomodoro_phase, status, COALESCE(active_task_id, 0), planned_seconds, "
            "accumulated_active_ms, accumulated_break_ms, current_block_study_ms, block_key, session_notes, started_utc, last_tick_utc, completed_focus_cycles "
            "FROM timer_state WHERE id = 1")) && q.next()) {
        st.mode = (q.value(0).toString() == QLatin1String("stopwatch")) ? TimerMode::Stopwatch : TimerMode::Pomodoro;
        const QString p = q.value(1).toString();
        if (p == QLatin1String("short_break")) st.phase = PomodoroPhase::ShortBreak;
        else if (p == QLatin1String("long_break")) st.phase = PomodoroPhase::LongBreak;
        else st.phase = PomodoroPhase::Focus;

        const QString s = q.value(2).toString();
        if (s == QLatin1String("running")) st.status = TimerRunStatus::Running;
        else if (s == QLatin1String("paused")) st.status = TimerRunStatus::Paused;
        else st.status = TimerRunStatus::Idle;

        st.activeTaskId = q.value(3).toLongLong();
        st.plannedSeconds = q.value(4).toInt();
        st.accumulatedActiveMs = q.value(5).toLongLong();
        st.accumulatedBreakMs = q.value(6).toLongLong();
        st.currentBlockStudyMs = q.value(7).toLongLong();
        st.blockKey = q.value(8).toString();
        st.sessionNotes = q.value(9).toString();
        st.startedUtc = q.value(10).toString();
        st.lastTickUtc = q.value(11).toString();
        st.completedFocusCycles = q.value(12).toInt();
    }
    return st;
}

bool SessionRepository::saveTimerState(const TimerPersistedState& st) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "UPDATE timer_state SET mode = ?, pomodoro_phase = ?, status = ?, active_task_id = ?, "
        "planned_seconds = ?, accumulated_active_ms = ?, accumulated_break_ms = ?, current_block_study_ms = ?, block_key = ?, "
        "session_notes = ?, started_utc = ?, last_tick_utc = ?, completed_focus_cycles = ? WHERE id = 1"));
    q.addBindValue(st.mode == TimerMode::Stopwatch ? QStringLiteral("stopwatch") : QStringLiteral("pomodoro"));
    QString phaseStr = QStringLiteral("focus");
    if (st.phase == PomodoroPhase::ShortBreak) phaseStr = QStringLiteral("short_break");
    else if (st.phase == PomodoroPhase::LongBreak) phaseStr = QStringLiteral("long_break");
    q.addBindValue(phaseStr);

    QString statusStr = QStringLiteral("idle");
    if (st.status == TimerRunStatus::Running) statusStr = QStringLiteral("running");
    else if (st.status == TimerRunStatus::Paused) statusStr = QStringLiteral("paused");
    q.addBindValue(statusStr);

    q.addBindValue(st.activeTaskId);
    q.addBindValue(st.plannedSeconds);
    q.addBindValue(st.accumulatedActiveMs);
    q.addBindValue(st.accumulatedBreakMs);
    q.addBindValue(st.currentBlockStudyMs);
    q.addBindValue(dbText(st.blockKey));
    q.addBindValue(dbText(st.sessionNotes));
    q.addBindValue(dbText(st.startedUtc));
    q.addBindValue(dbText(st.lastTickUtc));
    q.addBindValue(st.completedFocusCycles);
    return q.exec();
}

qint64 SessionRepository::insertDistraction(const Distraction& d, QString* errorOut) {
    const QString now = d.createdAtUtc.isEmpty() ? timeutil::nowUtcIso() : d.createdAtUtc;
    const QString localDate = d.localDate.isEmpty() ? timeutil::localDateFromUtcIso(now) : d.localDate;
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "INSERT INTO distractions (session_type, session_id, category, description, is_reviewed, is_dismissed, created_at, local_date) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?)"));
    q.addBindValue(d.sessionType.isEmpty() ? QStringLiteral("general") : d.sessionType);
    q.addBindValue(d.sessionId);
    q.addBindValue(dbText(d.category));
    q.addBindValue(dbText(d.description));
    q.addBindValue(d.isReviewed ? 1 : 0);
    q.addBindValue(d.isDismissed ? 1 : 0);
    q.addBindValue(now);
    q.addBindValue(localDate);
    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return 0;
    }
    return q.lastInsertId().toLongLong();
}

QList<Distraction> SessionRepository::listDistractions(bool includeDismissed) const {
    QList<Distraction> list;
    QSqlQuery q(m_db.database());
    QString sql = QStringLiteral(
        "SELECT id, session_type, session_id, category, description, is_reviewed, is_dismissed, created_at, local_date "
        "FROM distractions ");
    if (!includeDismissed) {
        sql += QStringLiteral("WHERE is_dismissed = 0 ");
    }
    sql += QStringLiteral("ORDER BY id DESC");
    if (q.exec(sql)) {
        while (q.next()) {
            Distraction d;
            d.id = q.value(0).toLongLong();
            d.sessionType = q.value(1).toString();
            d.sessionId = q.value(2).toLongLong();
            d.category = q.value(3).toString();
            d.description = q.value(4).toString();
            d.isReviewed = q.value(5).toInt() != 0;
            d.isDismissed = q.value(6).toInt() != 0;
            d.createdAtUtc = q.value(7).toString();
            d.localDate = q.value(8).toString();
            list.append(d);
        }
    }
    return list;
}

bool SessionRepository::markDistractionReviewed(qint64 id) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("UPDATE distractions SET is_reviewed = 1 WHERE id = ?"));
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

bool SessionRepository::dismissDistraction(qint64 id) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("UPDATE distractions SET is_reviewed = 1, is_dismissed = 1 WHERE id = ?"));
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

int SessionRepository::countDistractionsForDate(const QString& localDate) const {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("SELECT COUNT(*) FROM distractions WHERE local_date = ?"));
    q.addBindValue(localDate);
    return (q.exec() && q.next()) ? q.value(0).toInt() : 0;
}

} // namespace momentum
