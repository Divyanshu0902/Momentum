#include "BossBattleService.h"
#include "../../utils/TimeUtils.h"

namespace momentum {

BossBattleService::BossBattleService(ProgressionRepository& repo,
                                     GamificationEngine& gamification,
                                     AchievementEngine& achievements,
                                     QObject* parent)
    : QObject(parent),
      m_repo(repo),
      m_gamification(gamification),
      m_achievements(achievements) {}

QList<BossBattle> BossBattleService::listBosses() const {
    return m_repo.listBossBattles();
}

std::optional<BossBattle> BossBattleService::findBoss(qint64 id) const {
    return m_repo.findBossBattle(id);
}

qint64 BossBattleService::createBoss(const BossBattle& boss, QString* errorOut) {
    BossBattle b = boss;
    if (b.mpReward <= 0) {
        if (b.difficulty == QLatin1String("Easy")) b.mpReward = 30;
        else if (b.difficulty == QLatin1String("Hard")) b.mpReward = 80;
        else if (b.difficulty == QLatin1String("Expert")) b.mpReward = 120;
        else b.mpReward = 50;
    }
    if (b.xpReward <= 0) {
        if (b.difficulty == QLatin1String("Easy")) b.xpReward = 90;
        else if (b.difficulty == QLatin1String("Hard")) b.xpReward = 250;
        else if (b.difficulty == QLatin1String("Expert")) b.xpReward = 400;
        else b.xpReward = 150;
    }
    const qint64 id = m_repo.createBossBattle(b, errorOut);
    if (id > 0) emit bossUpdated();
    return id;
}

qint64 BossBattleService::addObjective(qint64 bossId, const QString& title, qint64 linkedTaskId) {
    const qint64 id = m_repo.addBossObjective(bossId, title, linkedTaskId);
    if (id > 0) emit bossUpdated();
    return id;
}

bool BossBattleService::toggleObjective(qint64 bossId, qint64 objectiveId, bool completed) {
    Q_UNUSED(bossId);
    const bool ok = m_repo.setObjectiveCompleted(objectiveId, completed);
    if (ok) emit bossUpdated();
    return ok;
}

bool BossBattleService::pauseBoss(qint64 bossId) {
    const bool ok = m_repo.updateBossStatus(bossId, QStringLiteral("paused"));
    if (ok) emit bossUpdated();
    return ok;
}

bool BossBattleService::abandonBoss(qint64 bossId) {
    const bool ok = m_repo.updateBossStatus(bossId, QStringLiteral("abandoned"), true);
    if (ok) emit bossUpdated();
    return ok;
}

bool BossBattleService::resumeBoss(qint64 bossId) {
    const bool ok = m_repo.updateBossStatus(bossId, QStringLiteral("active"));
    if (ok) emit bossUpdated();
    return ok;
}

bool BossBattleService::completeBoss(qint64 bossId, QString* errorOut) {
    auto bossOpt = m_repo.findBossBattle(bossId);
    if (!bossOpt) {
        if (errorOut) *errorOut = QStringLiteral("Boss battle not found.");
        return false;
    }
    if (bossOpt->status == QLatin1String("completed")) {
        if (errorOut) *errorOut = QStringLiteral("Boss battle is already completed.");
        return false;
    }
    // Enforce measurable deliverables: all objectives must be complete if objectives exist
    for (const auto& obj : bossOpt->objectives) {
        if (!obj.isCompleted) {
            if (errorOut) *errorOut = QStringLiteral("Complete all measurable boss objectives before defeating this Boss Battle.");
            return false;
        }
    }

    const QString now = timeutil::nowUtcIso();
    if (!m_repo.updateBossStatus(bossId, QStringLiteral("completed"), false, now)) {
        return false;
    }

    m_gamification.awardEvent(QStringLiteral("boss_complete_%1").arg(bossId),
                              QStringLiteral("boss_battle_completed"),
                              bossOpt->mpReward,
                              bossOpt->xpReward,
                              QStringLiteral("Defeated Boss Battle: %1").arg(bossOpt->name),
                              QStringLiteral("boss_battle"),
                              bossId);

    TimelineEvent tev;
    tev.eventKey = QStringLiteral("timeline_boss_%1").arg(bossId);
    tev.category = QStringLiteral("Boss battles");
    tev.title = QStringLiteral("Defeated Boss: %1").arg(bossOpt->name);
    tev.description = QStringLiteral("Difficulty: %1 (+%2 MP, +%3 XP)").arg(bossOpt->difficulty).arg(bossOpt->mpReward).arg(bossOpt->xpReward);
    m_repo.insertTimelineEvent(tev);

    if (bossOpt->wasAbandoned) {
        m_achievements.triggerBossResumedAndCompleted();
    }
    m_achievements.evaluateAll();

    auto updated = m_repo.findBossBattle(bossId);
    if (updated) emit bossCompleted(*updated);
    emit bossUpdated();
    return true;
}

bool BossBattleService::deleteBoss(qint64 bossId) {
    const bool ok = m_repo.deleteBossBattle(bossId);
    if (ok) emit bossUpdated();
    return ok;
}

} // namespace momentum
