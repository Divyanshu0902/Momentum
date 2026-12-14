#pragma once

#include "../database/DatabaseManager.h"
#include "../models/DomainModels.h"

#include <QList>
#include <optional>

namespace momentum {

class RewardsConsequenceRepository {
public:
    explicit RewardsConsequenceRepository(DatabaseManager& db);

    // Rewards
    QList<RewardItem> listRewards(bool activeOnly = true) const;
    std::optional<RewardItem> findReward(qint64 id) const;
    qint64 createReward(const RewardItem& item, QString* errorOut = nullptr);
    bool updateReward(const RewardItem& item, QString* errorOut = nullptr);
    bool deleteReward(qint64 id);

    // Redemptions
    qint64 insertRedemption(const RewardRedemption& r, QString* errorOut = nullptr);
    QList<RewardRedemption> listRedemptions() const;
    bool markRedemptionUsed(qint64 id);

    // Consequences
    QList<ConsequenceRule> listConsequenceRules() const;
    bool updateConsequenceRule(const ConsequenceRule& rule);
    qint64 insertConsequenceHistory(const ConsequenceRecord& rec);
    QList<ConsequenceRecord> listConsequenceHistory(int limit = 50) const;
    int countUnexplainedAbandonmentsRecent(int daysBack = 7) const;

    // Detox contracts
    QList<DetoxContract> listDetoxContracts() const;
    qint64 createDetoxContract(const DetoxContract& c);
    bool recordDetoxOverride(qint64 id, const QString& reason);
    bool completeDetoxContract(qint64 id);

    // Physical challenges
    QList<PhysicalChallenge> listPhysicalChallenges() const;
    qint64 createPhysicalChallenge(const PhysicalChallenge& c);
    bool completePhysicalChallenge(qint64 id);
    bool togglePhysicalChallenge(qint64 id, bool enabled);

private:
    DatabaseManager& m_db;
};

} // namespace momentum
