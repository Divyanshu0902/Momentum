#pragma once

#include "../database/DatabaseManager.h"
#include "../models/DomainModels.h"

#include <QList>
#include <optional>

namespace momentum {

class ProgressionRepository {
public:
    explicit ProgressionRepository(DatabaseManager& db);

    // Boss Battles
    qint64 createBossBattle(const BossBattle& boss, QString* errorOut = nullptr);
    QList<BossBattle> listBossBattles() const;
    std::optional<BossBattle> findBossBattle(qint64 id) const;
    bool updateBossStatus(qint64 id, const QString& status, bool markAbandoned = false, const QString& completedAtUtc = QString());
    bool setObjectiveCompleted(qint64 objectiveId, bool completed);
    qint64 addBossObjective(qint64 bossId, const QString& title, qint64 linkedTaskId = 0);
    bool deleteBossBattle(qint64 id);
    int countCompletedBosses() const;

    // Quests
    QList<Quest> listQuests() const;
    bool upsertQuest(const Quest& quest);
    bool updateQuestProgress(const QString& code, const QString& periodKey, int currentValue, bool completed);
    bool markQuestRewardClaimed(const QString& code, const QString& periodKey);

    // Personal Records
    QList<PersonalRecord> listPersonalRecords() const;
    std::optional<PersonalRecord> getPersonalRecord(const QString& key) const;
    bool updatePersonalRecord(const QString& key, double newValue, const QString& recordDate);

    // Momentum Timeline
    bool insertTimelineEvent(const TimelineEvent& ev);
    QList<TimelineEvent> listTimelineEvents(const QString& categoryFilter = QString()) const;

private:
    QList<BossObjective> listObjectivesForBoss(qint64 bossId) const;
    DatabaseManager& m_db;
};

} // namespace momentum
