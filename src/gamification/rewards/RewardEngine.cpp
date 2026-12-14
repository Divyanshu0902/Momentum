#include "RewardEngine.h"
#include "../../utils/TimeUtils.h"

namespace momentum {

RewardEngine::RewardEngine(DatabaseManager& db,
                           RewardsConsequenceRepository& repo,
                           GamificationEngine& gamification,
                           QObject* parent)
    : QObject(parent),
      m_db(db),
      m_repo(repo),
      m_gamification(gamification) {}

QList<RewardItem> RewardEngine::listRewards(bool activeOnly) const {
    return m_repo.listRewards(activeOnly);
}

qint64 RewardEngine::createReward(const RewardItem& item, QString* errorOut) {
    return m_repo.createReward(item, errorOut);
}

bool RewardEngine::updateReward(const RewardItem& item, QString* errorOut) {
    return m_repo.updateReward(item, errorOut);
}

bool RewardEngine::deleteReward(qint64 id) {
    return m_repo.deleteReward(id);
}

std::optional<RewardRedemption> RewardEngine::redeemReward(qint64 rewardId, const QString& idempotencyKey, QString* errorOut) {
    auto item = m_repo.findReward(rewardId);
    if (!item || !item->isActive) {
        if (errorOut) *errorOut = QStringLiteral("Reward is not available.");
        return std::nullopt;
    }

    const int balance = m_gamification.mpBalance();
    if (balance < item->costMp) {
        if (errorOut) *errorOut = QStringLiteral("Insufficient Momentum Points (%1 MP needed, you have %2 MP).").arg(item->costMp).arg(balance);
        return std::nullopt;
    }

    const QString eventId = idempotencyKey.isEmpty()
        ? QStringLiteral("redeem_%1_%2").arg(rewardId).arg(timeutil::generateUuid())
        : idempotencyKey;

    if (!m_gamification.spendMp(eventId, item->costMp, QStringLiteral("Redeemed reward: %1").arg(item->title), QStringLiteral("reward"), rewardId)) {
        if (errorOut) *errorOut = QStringLiteral("Redemption could not be processed (duplicate request or insufficient MP).");
        return std::nullopt;
    }

    RewardRedemption red;
    red.rewardId = item->id;
    red.rewardTitle = item->title;
    red.costMp = item->costMp;
    red.voucherCode = QStringLiteral("MOM-%1").arg(timeutil::generateUuid().left(8).toUpper());
    red.status = QStringLiteral("active");
    red.redeemedAtUtc = timeutil::nowUtcIso();
    red.id = m_repo.insertRedemption(red, errorOut);
    if (red.id <= 0) {
        return std::nullopt;
    }

    emit rewardRedeemed(red);
    return red;
}

QList<RewardRedemption> RewardEngine::listRedemptions() const {
    return m_repo.listRedemptions();
}

bool RewardEngine::markVoucherUsed(qint64 redemptionId) {
    return m_repo.markRedemptionUsed(redemptionId);
}

} // namespace momentum
