#pragma once

#include "../../database/DatabaseManager.h"
#include "../../models/DomainModels.h"
#include "../../repositories/RewardsConsequenceRepository.h"
#include "../points/GamificationEngine.h"

#include <QObject>
#include <optional>

namespace momentum {

class RewardEngine : public QObject {
    Q_OBJECT
public:
    RewardEngine(DatabaseManager& db,
                 RewardsConsequenceRepository& repo,
                 GamificationEngine& gamification,
                 QObject* parent = nullptr);

    QList<RewardItem> listRewards(bool activeOnly = true) const;
    qint64 createReward(const RewardItem& item, QString* errorOut = nullptr);
    bool updateReward(const RewardItem& item, QString* errorOut = nullptr);
    bool deleteReward(qint64 id);

    std::optional<RewardRedemption> redeemReward(qint64 rewardId, const QString& idempotencyKey = QString(), QString* errorOut = nullptr);
    QList<RewardRedemption> listRedemptions() const;
    bool markVoucherUsed(qint64 redemptionId);

signals:
    void rewardRedeemed(const RewardRedemption& redemption);

private:
    DatabaseManager& m_db;
    RewardsConsequenceRepository& m_repo;
    GamificationEngine& m_gamification;
};

} // namespace momentum
