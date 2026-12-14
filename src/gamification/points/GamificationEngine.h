#pragma once

#include "../../database/DatabaseManager.h"
#include "../../models/DomainModels.h"
#include "../../repositories/GamificationRepository.h"
#include "../../repositories/NorthStarRepository.h"
#include "../../repositories/ProgressionRepository.h"

#include <QObject>

namespace momentum {

class GamificationEngine : public QObject {
    Q_OBJECT
public:
    GamificationEngine(DatabaseManager& db,
                       GamificationRepository& repo,
                       NorthStarRepository& settings,
                       ProgressionRepository& progression,
                       QObject* parent = nullptr);

    UserProgression currentProgression() const;
    int mpBalance() const;
    int totalXp() const;
    int dailyMpCap() const;

    // Idempotent reward & event processing
    bool awardEvent(const QString& eventId,
                    const QString& eventType,
                    int mpAmount,
                    int xpAmount,
                    const QString& description,
                    const QString& relatedType = QString(),
                    qint64 relatedId = 0,
                    const QString& localDate = QString(),
                    bool bypassDailyCap = false);

    // Specific verified domain handlers
    bool onStudyMilestoneReached(int milestoneMinutes, const QString& blockKey, const QString& localDate = QString());
    bool onSessionCompleted(const QString& sessionType, qint64 sessionId, int actualStudySeconds, const QString& localDate = QString());
    bool onTaskCompleted(qint64 taskId, const QString& taskTitle, const QString& localDate = QString());
    bool onDailyContractCompleted(const QString& localDate);
    bool onDailyReviewCompleted(const QString& localDate);
    bool onStreakDayQualified(const QString& localDate, int streakCount);
    bool onWeeklyReviewCompleted(const QString& weekStartDate);

    // Spend or deduct MP safely (never negative, XP untouched)
    bool spendMp(const QString& eventId, int amount, const QString& description, const QString& relatedType = QString(), qint64 relatedId = 0);
    int deductMp(const QString& eventId, int requestedDeduction, const QString& description, const QString& relatedType = QString(), qint64 relatedId = 0, const QString& localDate = QString());

signals:
    void progressionUpdated(const UserProgression& progression);
    void leveledUp(int newLevel, const QString& newTitle);
    void rewardGranted(int mpAdded, int xpAdded, const QString& description);

private:
    int levelForXp(int xp, QString* titleOut = nullptr, int* currentMinOut = nullptr, int* nextMinOut = nullptr) const;
    int configuredMpForMilestone(int minutes) const;

    DatabaseManager& m_db;
    GamificationRepository& m_repo;
    NorthStarRepository& m_settings;
    ProgressionRepository& m_progression;
};

} // namespace momentum
