#include "ConsequenceEngine.h"
#include "../../utils/TimeUtils.h"

namespace momentum {

ConsequenceEngine::ConsequenceEngine(RewardsConsequenceRepository& repo,
                                     NorthStarRepository& settings,
                                     GamificationEngine& gamification,
                                     QObject* parent)
    : QObject(parent),
      m_repo(repo),
      m_settings(settings),
      m_gamification(gamification) {}

QList<ConsequenceRule> ConsequenceEngine::listRules() const {
    return m_repo.listConsequenceRules();
}

bool ConsequenceEngine::updateRule(const ConsequenceRule& rule) {
    return m_repo.updateConsequenceRule(rule);
}

EscalationAssessment ConsequenceEngine::assessEscalation(bool hasValidReason, bool workloadWasUnrealistic) const {
    const int maxLevel = qBound(0, m_settings.getIntSetting(QStringLiteral("gamification.consequence_max_level"), 3), 3);
    const int recentAbandonments = m_repo.countUnexplainedAbandonmentsRecent(7);

    EscalationAssessment res;
    res.suggestedCorrectiveActions = {
        QStringLiteral("Break unfinished task into smaller 15-minute steps"),
        QStringLiteral("Complete a 15-minute restart focus session"),
        QStringLiteral("Write down the distraction trigger"),
        QStringLiteral("Reconsider unrealistic workload targets"),
        QStringLiteral("Complete a short daily reflection"),
        QStringLiteral("Schedule a concrete restart time")
    };

    // Never escalate when the user had a legitimate reason or unrealistic target; address workload instead!
    if (hasValidReason || workloadWasUnrealistic) {
        res.level = 0;
        res.suggestedMpDeduction = 0;
        res.summary = workloadWasUnrealistic
            ? QStringLiteral("Level 0 (Recalibrate): Targets appeared unrealistic. Adjust scope without point penalty.")
            : QStringLiteral("Level 0 (Gentle Reminder): Valid reason noted. Reset gently and pick a small next step.");
        return res;
    }

    int computed = 0;
    if (recentAbandonments == 0) computed = 0;
    else if (recentAbandonments == 1) computed = 1;
    else if (recentAbandonments == 2) computed = 2;
    else computed = 3;

    res.level = qMin(computed, maxLevel);
    switch (res.level) {
    case 0:
        res.suggestedMpDeduction = 0;
        res.summary = QStringLiteral("Level 0: Gentle reminder and restart check-in.");
        break;
    case 1:
        res.suggestedMpDeduction = 5;
        res.summary = QStringLiteral("Level 1: Small MP deduction and short accountability reflection.");
        break;
    case 2:
        res.suggestedMpDeduction = 10;
        res.summary = QStringLiteral("Level 2: Capped MP deduction and required corrective action plan.");
        break;
    case 3:
    default:
        res.suggestedMpDeduction = 15;
        res.summary = QStringLiteral("Level 3 (Maximum Cap): Voluntary accountability challenge + corrective plan.");
        break;
    }
    return res;
}

ConsequenceRecord ConsequenceEngine::applyConsequence(const QString& consequenceCode,
                                                      const QString& reason,
                                                      const QString& correctiveAction,
                                                      bool hasValidReason,
                                                      bool workloadWasUnrealistic,
                                                      bool confirmedByUser,
                                                      const QString& idempotencyKey) {
    ConsequenceRecord rec;
    if (!confirmedByUser) return rec;

    const auto assessment = assessEscalation(hasValidReason, workloadWasUnrealistic);
    int configuredDeduction = assessment.suggestedMpDeduction;
    bool ruleEnabled = true;

    for (const auto& rule : m_repo.listConsequenceRules()) {
        if (rule.code == consequenceCode) {
            ruleEnabled = rule.isEnabled;
            if (assessment.level > 0) {
                configuredDeduction = qMin(rule.mpDeduction, 15); // Always capped
            } else {
                configuredDeduction = 0;
            }
            break;
        }
    }

    if (!ruleEnabled) {
        configuredDeduction = 0;
    }

    const QString eventId = idempotencyKey.isEmpty()
        ? QStringLiteral("conseq_%1_%2").arg(consequenceCode, timeutil::generateUuid())
        : idempotencyKey;

    int deducted = 0;
    if (configuredDeduction > 0) {
        deducted = m_gamification.deductMp(eventId,
                                           configuredDeduction,
                                           QStringLiteral("Accountability (%1): %2").arg(consequenceCode, reason),
                                           QStringLiteral("consequence"),
                                           0);
    }

    rec.consequenceCode = consequenceCode;
    rec.escalationLevel = assessment.level;
    rec.mpDeducted = deducted;
    rec.reason = reason;
    rec.correctiveAction = correctiveAction;
    rec.confirmedByUser = confirmedByUser;
    rec.createdAtUtc = timeutil::nowUtcIso();
    rec.localDate = timeutil::todayLocalDateStr();
    rec.id = m_repo.insertConsequenceHistory(rec);

    emit consequenceRecorded(rec);
    return rec;
}

QList<ConsequenceRecord> ConsequenceEngine::listHistory(int limit) const {
    return m_repo.listConsequenceHistory(limit);
}

QList<DetoxContract> ConsequenceEngine::listDetoxContracts() const {
    return m_repo.listDetoxContracts();
}

qint64 ConsequenceEngine::createDetoxContract(const QString& title, const QString& platforms, int durationDays) {
    DetoxContract c;
    c.title = title.trimmed().isEmpty() ? QStringLiteral("Digital Detox Commitment") : title.trimmed();
    c.platforms = platforms.trimmed();
    c.durationDays = qMax(1, durationDays);
    const qint64 id = m_repo.createDetoxContract(c);
    if (id > 0) emit detoxUpdated();
    return id;
}

bool ConsequenceEngine::emergencyOverrideDetox(qint64 contractId, const QString& reason) {
    const bool ok = m_repo.recordDetoxOverride(contractId, reason.trimmed().isEmpty() ? QStringLiteral("Emergency override") : reason.trimmed());
    if (ok) emit detoxUpdated();
    return ok;
}

bool ConsequenceEngine::completeDetoxContract(qint64 contractId) {
    const bool ok = m_repo.completeDetoxContract(contractId);
    if (ok) emit detoxUpdated();
    return ok;
}

QList<PhysicalChallenge> ConsequenceEngine::listPhysicalChallenges() const {
    return m_repo.listPhysicalChallenges();
}

qint64 ConsequenceEngine::addPhysicalChallenge(const QString& title, const QString& safeLimit, const QString& notes) {
    PhysicalChallenge c;
    c.title = title.trimmed();
    c.safeLimit = safeLimit.trimmed();
    c.notes = notes.trimmed();
    c.isEnabled = true;
    return m_repo.createPhysicalChallenge(c);
}

bool ConsequenceEngine::completePhysicalChallenge(qint64 id, bool userReportsPainOrFatigue) {
    // Safety rule: never log/encourage physical challenge if user reports pain, injury, illness, or fatigue.
    if (userReportsPainOrFatigue) return false;
    return m_repo.completePhysicalChallenge(id);
}

bool ConsequenceEngine::togglePhysicalChallenge(qint64 id, bool enabled) {
    return m_repo.togglePhysicalChallenge(id, enabled);
}

} // namespace momentum
