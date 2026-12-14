#pragma once

#include "../../models/DomainModels.h"
#include "../../repositories/ProgressionRepository.h"
#include "../achievements/AchievementEngine.h"
#include "../points/GamificationEngine.h"

#include <QObject>

namespace momentum {

class BossBattleService : public QObject {
    Q_OBJECT
public:
    BossBattleService(ProgressionRepository& repo,
                      GamificationEngine& gamification,
                      AchievementEngine& achievements,
                      QObject* parent = nullptr);

    QList<BossBattle> listBosses() const;
    std::optional<BossBattle> findBoss(qint64 id) const;
    qint64 createBoss(const BossBattle& boss, QString* errorOut = nullptr);
    qint64 addObjective(qint64 bossId, const QString& title, qint64 linkedTaskId = 0);
    bool toggleObjective(qint64 bossId, qint64 objectiveId, bool completed);

    bool pauseBoss(qint64 bossId);
    bool abandonBoss(qint64 bossId);
    bool resumeBoss(qint64 bossId);
    bool completeBoss(qint64 bossId, QString* errorOut = nullptr);
    bool deleteBoss(qint64 bossId);

signals:
    void bossUpdated();
    void bossCompleted(const BossBattle& boss);

private:
    ProgressionRepository& m_repo;
    GamificationEngine& m_gamification;
    AchievementEngine& m_achievements;
};

} // namespace momentum
