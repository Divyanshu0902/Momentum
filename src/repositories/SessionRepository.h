#pragma once

#include "../database/DatabaseManager.h"
#include "../models/DomainModels.h"

#include <QList>

namespace momentum {

class SessionRepository {
public:
    explicit SessionRepository(DatabaseManager& db);

    // Focus sessions (Pomodoro)
    qint64 insertFocusSession(const FocusSession& session, QString* errorOut = nullptr);
    QList<FocusSession> listRecentFocusSessions(int limit = 30) const;
    qint64 totalFocusStudySecondsForDate(const QString& localDate) const;

    // Study sessions (Normal Stopwatch & Manual)
    qint64 insertStudySession(const StudySession& session, QString* errorOut = nullptr);
    QList<StudySession> listRecentStudySessions(int limit = 30) const;
    qint64 totalStopwatchSecondsForDate(const QString& localDate) const;

    // Combined active study seconds (non-break)
    qint64 totalActiveStudySecondsForDate(const QString& localDate) const;
    int countCompletedFocusSessionsTotal() const;
    int countCompletedStudyAndFocusSessionsTotal() const;

    // Milestone idempotency per study block
    bool hasStudyMilestoneAward(const QString& blockKey, int milestoneMinutes) const;
    bool recordStudyMilestoneAward(const QString& localDate, const QString& blockKey, int milestoneMinutes);

    // Timer state persistence for crash/restart recovery
    TimerPersistedState loadTimerState() const;
    bool saveTimerState(const TimerPersistedState& state);

    // Distractions
    qint64 insertDistraction(const Distraction& d, QString* errorOut = nullptr);
    QList<Distraction> listDistractions(bool includeDismissed = false) const;
    bool markDistractionReviewed(qint64 id);
    bool dismissDistraction(qint64 id);
    int countDistractionsForDate(const QString& localDate) const;

private:
    DatabaseManager& m_db;
};

} // namespace momentum
