#pragma once

#include "../../models/DomainModels.h"
#include "../../repositories/NorthStarRepository.h"
#include "../../repositories/RewardsConsequenceRepository.h"
#include "../points/GamificationEngine.h"

#include <QObject>
#include <QStringList>

namespace momentum {

struct EscalationAssessment {
    int level = 0; // 0..3 capped
    QString summary;
    QStringList suggestedCorrectiveActions;
    int suggestedMpDeduction = 0;
};

class ConsequenceEngine : public QObject {
    Q_OBJECT
public:
    ConsequenceEngine(RewardsConsequenceRepository& repo,
                      NorthStarRepository& settings,
                      GamificationEngine& gamification,
                      QObject* parent = nullptr);

    QList<ConsequenceRule> listRules() const;
    bool updateRule(const ConsequenceRule& rule);

    EscalationAssessment assessEscalation(bool hasValidReason, bool workloadWasUnrealistic) const;
    ConsequenceRecord applyConsequence(const QString& consequenceCode,
                                       const QString& reason,
                                       const QString& correctiveAction,
                                       bool hasValidReason,
                                       bool workloadWasUnrealistic,
                                       bool confirmedByUser,
                                       const QString& idempotencyKey = QString());
    QList<ConsequenceRecord> listHistory(int limit = 50) const;

    // Digital detox (tracking-only)
    QList<DetoxContract> listDetoxContracts() const;
    qint64 createDetoxContract(const QString& title, const QString& platforms, int durationDays);
    bool emergencyOverrideDetox(qint64 contractId, const QString& reason);
    bool completeDetoxContract(qint64 contractId);

    // Optional physical movement challenges
    QList<PhysicalChallenge> listPhysicalChallenges() const;
    qint64 addPhysicalChallenge(const QString& title, const QString& safeLimit, const QString& notes);
    bool completePhysicalChallenge(qint64 id, bool userReportsPainOrFatigue = false);
    bool togglePhysicalChallenge(qint64 id, bool enabled);

signals:
    void consequenceRecorded(const ConsequenceRecord& rec);
    void detoxUpdated();

private:
    RewardsConsequenceRepository& m_repo;
    NorthStarRepository& m_settings;
    GamificationEngine& m_gamification;
};

} // namespace momentum
