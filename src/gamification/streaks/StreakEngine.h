#pragma once

#include "../../models/DomainModels.h"
#include "../../repositories/CommitmentRepository.h"
#include "../../repositories/GamificationRepository.h"
#include "../../repositories/NorthStarRepository.h"
#include "../../repositories/SessionRepository.h"
#include "../points/GamificationEngine.h"

#include <QObject>

namespace momentum {

class StreakEngine : public QObject {
    Q_OBJECT
public:
    StreakEngine(CommitmentRepository& commitments,
                 SessionRepository& sessions,
                 GamificationRepository& gamificationRepo,
                 NorthStarRepository& settings,
                 GamificationEngine& gamification,
                 QObject* parent = nullptr);

    StreakDayRecord evaluateDate(const QDate& localDate);
    StreakDayRecord evaluateToday();

    int currentStreak() const;
    int longestStreak() const;
    int nextMilestoneDays() const;
    QList<StreakDayRecord> history(int days = 90) const;

    bool scheduleRestDay(const QDate& localDate, const QString& kind, const QString& reason);
    bool cancelRestDay(const QDate& localDate);

signals:
    void streakUpdated(int currentStreak, int longestStreak);
    void streakMilestoneReached(int days, const QString& awardTitle);

private:
    int computeConsecutiveStreakEndingAt(const QDate& date) const;

    CommitmentRepository& m_commitments;
    SessionRepository& m_sessions;
    GamificationRepository& m_repo;
    NorthStarRepository& m_settings;
    GamificationEngine& m_gamification;
};

} // namespace momentum
