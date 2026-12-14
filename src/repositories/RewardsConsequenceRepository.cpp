#include "RewardsConsequenceRepository.h"
#include "../utils/TimeUtils.h"

#include <QSqlError>
#include <QSqlQuery>

namespace momentum {

RewardsConsequenceRepository::RewardsConsequenceRepository(DatabaseManager& db) : m_db(db) {}

QList<RewardItem> RewardsConsequenceRepository::listRewards(bool activeOnly) const {
    QList<RewardItem> list;
    QSqlQuery q(m_db.database());
    QString sql = QStringLiteral("SELECT id, title, description, category, cost_mp, is_active, created_at FROM rewards ");
    if (activeOnly) sql += QStringLiteral("WHERE is_active = 1 ");
    sql += QStringLiteral("ORDER BY cost_mp ASC, id ASC");
    if (q.exec(sql)) {
        while (q.next()) {
            RewardItem r;
            r.id = q.value(0).toLongLong();
            r.title = q.value(1).toString();
            r.description = q.value(2).toString();
            r.category = q.value(3).toString();
            r.costMp = q.value(4).toInt();
            r.isActive = q.value(5).toInt() != 0;
            r.createdAtUtc = q.value(6).toString();
            list.append(r);
        }
    }
    return list;
}

std::optional<RewardItem> RewardsConsequenceRepository::findReward(qint64 id) const {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("SELECT id, title, description, category, cost_mp, is_active, created_at FROM rewards WHERE id = ?"));
    q.addBindValue(id);
    if (q.exec() && q.next()) {
        RewardItem r;
        r.id = q.value(0).toLongLong();
        r.title = q.value(1).toString();
        r.description = q.value(2).toString();
        r.category = q.value(3).toString();
        r.costMp = q.value(4).toInt();
        r.isActive = q.value(5).toInt() != 0;
        r.createdAtUtc = q.value(6).toString();
        return r;
    }
    return std::nullopt;
}

qint64 RewardsConsequenceRepository::createReward(const RewardItem& item, QString* errorOut) {
    if (item.title.trimmed().isEmpty()) {
        if (errorOut) *errorOut = QStringLiteral("Reward title cannot be empty.");
        return 0;
    }
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("INSERT INTO rewards (title, description, category, cost_mp, is_active, created_at) VALUES (?, ?, ?, ?, ?, ?)"));
    q.addBindValue(dbText(item.title.trimmed()));
    q.addBindValue(dbText(item.description));
    q.addBindValue(dbText(item.category));
    q.addBindValue(qMax(1, item.costMp));
    q.addBindValue(item.isActive ? 1 : 0);
    q.addBindValue(timeutil::nowUtcIso());
    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return 0;
    }
    return q.lastInsertId().toLongLong();
}

bool RewardsConsequenceRepository::updateReward(const RewardItem& item, QString* errorOut) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("UPDATE rewards SET title = ?, description = ?, category = ?, cost_mp = ?, is_active = ? WHERE id = ?"));
    q.addBindValue(dbText(item.title.trimmed()));
    q.addBindValue(dbText(item.description));
    q.addBindValue(dbText(item.category));
    q.addBindValue(qMax(1, item.costMp));
    q.addBindValue(item.isActive ? 1 : 0);
    q.addBindValue(item.id);
    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool RewardsConsequenceRepository::deleteReward(qint64 id) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("DELETE FROM rewards WHERE id = ?"));
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

qint64 RewardsConsequenceRepository::insertRedemption(const RewardRedemption& r, QString* errorOut) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "INSERT INTO reward_redemptions (reward_id, reward_title, cost_mp, voucher_code, status, redeemed_at) "
        "VALUES (?, ?, ?, ?, ?, ?)"));
    q.addBindValue(r.rewardId > 0 ? QVariant(r.rewardId) : QVariant());
    q.addBindValue(r.rewardTitle);
    q.addBindValue(r.costMp);
    q.addBindValue(r.voucherCode);
    q.addBindValue(r.status.isEmpty() ? QStringLiteral("active") : r.status);
    q.addBindValue(r.redeemedAtUtc.isEmpty() ? timeutil::nowUtcIso() : r.redeemedAtUtc);
    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return 0;
    }
    return q.lastInsertId().toLongLong();
}

QList<RewardRedemption> RewardsConsequenceRepository::listRedemptions() const {
    QList<RewardRedemption> list;
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral("SELECT id, COALESCE(reward_id, 0), reward_title, cost_mp, voucher_code, status, redeemed_at FROM reward_redemptions ORDER BY id DESC"));
    while (q.next()) {
        RewardRedemption r;
        r.id = q.value(0).toLongLong();
        r.rewardId = q.value(1).toLongLong();
        r.rewardTitle = q.value(2).toString();
        r.costMp = q.value(3).toInt();
        r.voucherCode = q.value(4).toString();
        r.status = q.value(5).toString();
        r.redeemedAtUtc = q.value(6).toString();
        list.append(r);
    }
    return list;
}

bool RewardsConsequenceRepository::markRedemptionUsed(qint64 id) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("UPDATE reward_redemptions SET status = 'used' WHERE id = ?"));
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

QList<ConsequenceRule> RewardsConsequenceRepository::listConsequenceRules() const {
    QList<ConsequenceRule> list;
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral("SELECT code, title, description, mp_deduction, is_enabled FROM consequences ORDER BY mp_deduction ASC"));
    while (q.next()) {
        ConsequenceRule c;
        c.code = q.value(0).toString();
        c.title = q.value(1).toString();
        c.description = q.value(2).toString();
        c.mpDeduction = q.value(3).toInt();
        c.isEnabled = q.value(4).toInt() != 0;
        list.append(c);
    }
    return list;
}

bool RewardsConsequenceRepository::updateConsequenceRule(const ConsequenceRule& rule) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("UPDATE consequences SET mp_deduction = ?, is_enabled = ? WHERE code = ?"));
    q.addBindValue(qMax(0, rule.mpDeduction));
    q.addBindValue(rule.isEnabled ? 1 : 0);
    q.addBindValue(rule.code);
    return q.exec() && q.numRowsAffected() > 0;
}

qint64 RewardsConsequenceRepository::insertConsequenceHistory(const ConsequenceRecord& rec) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "INSERT INTO consequence_history (consequence_code, escalation_level, mp_deducted, reason, corrective_action, confirmed_by_user, created_at, local_date) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?)"));
    q.addBindValue(dbText(rec.consequenceCode));
    q.addBindValue(rec.escalationLevel);
    q.addBindValue(rec.mpDeducted);
    q.addBindValue(dbText(rec.reason));
    q.addBindValue(dbText(rec.correctiveAction));
    q.addBindValue(rec.confirmedByUser ? 1 : 0);
    q.addBindValue(rec.createdAtUtc.isEmpty() ? timeutil::nowUtcIso() : rec.createdAtUtc);
    q.addBindValue(rec.localDate.isEmpty() ? timeutil::todayLocalDateStr() : rec.localDate);
    if (!q.exec()) return 0;
    return q.lastInsertId().toLongLong();
}

QList<ConsequenceRecord> RewardsConsequenceRepository::listConsequenceHistory(int limit) const {
    QList<ConsequenceRecord> list;
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "SELECT id, consequence_code, escalation_level, mp_deducted, reason, corrective_action, confirmed_by_user, created_at, local_date "
        "FROM consequence_history ORDER BY id DESC LIMIT ?"));
    q.addBindValue(limit);
    if (q.exec()) {
        while (q.next()) {
            ConsequenceRecord r;
            r.id = q.value(0).toLongLong();
            r.consequenceCode = q.value(1).toString();
            r.escalationLevel = q.value(2).toInt();
            r.mpDeducted = q.value(3).toInt();
            r.reason = q.value(4).toString();
            r.correctiveAction = q.value(5).toString();
            r.confirmedByUser = q.value(6).toInt() != 0;
            r.createdAtUtc = q.value(7).toString();
            r.localDate = q.value(8).toString();
            list.append(r);
        }
    }
    return list;
}

int RewardsConsequenceRepository::countUnexplainedAbandonmentsRecent(int daysBack) const {
    const QString cutoff = QDate::currentDate().addDays(-daysBack).toString(Qt::ISODate);
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM consequence_history WHERE local_date >= ? "
        "AND consequence_code IN ('abandon_commitment', 'repeated_abandonment')"));
    q.addBindValue(cutoff);
    return (q.exec() && q.next()) ? q.value(0).toInt() : 0;
}

QList<DetoxContract> RewardsConsequenceRepository::listDetoxContracts() const {
    QList<DetoxContract> list;
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral(
        "SELECT id, title, platforms, duration_days, start_at, end_at, status, override_count, last_override_reason, created_at "
        "FROM detox_contracts ORDER BY id DESC"));
    while (q.next()) {
        DetoxContract c;
        c.id = q.value(0).toLongLong();
        c.title = q.value(1).toString();
        c.platforms = q.value(2).toString();
        c.durationDays = q.value(3).toInt();
        c.startAtUtc = q.value(4).toString();
        c.endAtUtc = q.value(5).toString();
        c.status = q.value(6).toString();
        c.overrideCount = q.value(7).toInt();
        c.lastOverrideReason = q.value(8).toString();
        c.createdAtUtc = q.value(9).toString();
        list.append(c);
    }
    return list;
}

qint64 RewardsConsequenceRepository::createDetoxContract(const DetoxContract& c) {
    const QDateTime nowDt = QDateTime::currentDateTimeUtc();
    const QString startIso = c.startAtUtc.isEmpty() ? nowDt.toString(Qt::ISODateWithMs) : c.startAtUtc;
    const QString endIso = c.endAtUtc.isEmpty() ? nowDt.addDays(qMax(1, c.durationDays)).toString(Qt::ISODateWithMs) : c.endAtUtc;
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "INSERT INTO detox_contracts (title, platforms, duration_days, start_at, end_at, status, override_count, last_override_reason, created_at) "
        "VALUES (?, ?, ?, ?, ?, 'active', 0, '', ?)"));
    q.addBindValue(dbText(c.title));
    q.addBindValue(dbText(c.platforms));
    q.addBindValue(qMax(1, c.durationDays));
    q.addBindValue(startIso);
    q.addBindValue(endIso);
    q.addBindValue(nowDt.toString(Qt::ISODateWithMs));
    if (!q.exec()) return 0;
    return q.lastInsertId().toLongLong();
}

bool RewardsConsequenceRepository::recordDetoxOverride(qint64 id, const QString& reason) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "UPDATE detox_contracts SET override_count = override_count + 1, last_override_reason = ?, status = 'overridden' WHERE id = ?"));
    q.addBindValue(reason);
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

bool RewardsConsequenceRepository::completeDetoxContract(qint64 id) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("UPDATE detox_contracts SET status = 'completed' WHERE id = ?"));
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

QList<PhysicalChallenge> RewardsConsequenceRepository::listPhysicalChallenges() const {
    QList<PhysicalChallenge> list;
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral("SELECT id, title, safe_limit, notes, is_enabled, completed_count, COALESCE(last_completed_at, '') FROM physical_challenges ORDER BY id ASC"));
    while (q.next()) {
        PhysicalChallenge p;
        p.id = q.value(0).toLongLong();
        p.title = q.value(1).toString();
        p.safeLimit = q.value(2).toString();
        p.notes = q.value(3).toString();
        p.isEnabled = q.value(4).toInt() != 0;
        p.completedCount = q.value(5).toInt();
        p.lastCompletedAtUtc = q.value(6).toString();
        list.append(p);
    }
    return list;
}

qint64 RewardsConsequenceRepository::createPhysicalChallenge(const PhysicalChallenge& c) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("INSERT INTO physical_challenges (title, safe_limit, notes, is_enabled) VALUES (?, ?, ?, ?)"));
    q.addBindValue(dbText(c.title));
    q.addBindValue(dbText(c.safeLimit));
    q.addBindValue(dbText(c.notes));
    q.addBindValue(c.isEnabled ? 1 : 0);
    if (!q.exec()) return 0;
    return q.lastInsertId().toLongLong();
}

bool RewardsConsequenceRepository::completePhysicalChallenge(qint64 id) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("UPDATE physical_challenges SET completed_count = completed_count + 1, last_completed_at = ? WHERE id = ?"));
    q.addBindValue(timeutil::nowUtcIso());
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

bool RewardsConsequenceRepository::togglePhysicalChallenge(qint64 id, bool enabled) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("UPDATE physical_challenges SET is_enabled = ? WHERE id = ?"));
    q.addBindValue(enabled ? 1 : 0);
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

} // namespace momentum
