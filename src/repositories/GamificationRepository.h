#pragma once

#include "../database/DatabaseManager.h"
#include "../models/DomainModels.h"

#include <QList>
#include <optional>

namespace momentum {

class GamificationRepository {
public:
    explicit GamificationRepository(DatabaseManager& db);

    // Idempotency
    bool hasProcessedEvent(const QString& eventId) const;
    bool markEventProcessed(const QString& eventId, const QString& eventType);

    // MP
    int currentMpBalance() const;
    int mpEarnedOnDate(const QString& localDate) const;
    int totalMpEarned() const;
    bool insertPointsTransaction(const PointsTransaction& tx, QString* errorOut = nullptr);
    QList<PointsTransaction> listPointsTransactions(int limit = 100) const;

    // XP & Levels
    int currentTotalXp() const;
    bool insertXpTransaction(const XpTransaction& tx, QString* errorOut = nullptr);
    QList<XpTransaction> listXpTransactions(int limit = 100) const;
    QList<UserLevelDef> listLevelDefs() const;
    bool updateLevelDef(int level, const QString& title, int minXp);

    // Streaks & Rest days
    bool upsertStreakRecord(const StreakDayRecord& rec);
    std::optional<StreakDayRecord> getStreakRecord(const QString& localDate) const;
    QList<StreakDayRecord> listStreakRecords(int limitDays = 365) const;
    int longestHistoricalStreak() const;

    bool setRestDay(const RestDay& rd);
    bool removeRestDay(const QString& localDate);
    std::optional<RestDay> getRestDay(const QString& localDate) const;
    QList<RestDay> listRestDays() const;

    // Achievements
    QList<Achievement> listAllAchievements() const;
    bool isAchievementUnlocked(const QString& code) const;
    bool unlockAchievement(const QString& code);

private:
    DatabaseManager& m_db;
};

} // namespace momentum
