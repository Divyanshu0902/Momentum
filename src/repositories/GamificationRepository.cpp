#include "GamificationRepository.h"
#include "../utils/TimeUtils.h"

#include <QSqlError>
#include <QSqlQuery>

namespace momentum {

GamificationRepository::GamificationRepository(DatabaseManager& db) : m_db(db) {}

bool GamificationRepository::hasProcessedEvent(const QString& eventId) const {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("SELECT 1 FROM processed_events WHERE event_id = ?"));
    q.addBindValue(eventId);
    return q.exec() && q.next();
}

bool GamificationRepository::markEventProcessed(const QString& eventId, const QString& eventType) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("INSERT OR IGNORE INTO processed_events (event_id, event_type, processed_at) VALUES (?, ?, ?)"));
    q.addBindValue(eventId);
    q.addBindValue(eventType);
    q.addBindValue(timeutil::nowUtcIso());
    return q.exec() && q.numRowsAffected() > 0;
}

int GamificationRepository::currentMpBalance() const {
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral("SELECT balance_after FROM points_transactions ORDER BY id DESC LIMIT 1"));
    return q.next() ? q.value(0).toInt() : 0;
}

int GamificationRepository::mpEarnedOnDate(const QString& localDate) const {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("SELECT COALESCE(SUM(amount), 0) FROM points_transactions WHERE local_date = ? AND tx_type = 'earn'"));
    q.addBindValue(localDate);
    return (q.exec() && q.next()) ? q.value(0).toInt() : 0;
}

int GamificationRepository::totalMpEarned() const {
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral("SELECT COALESCE(SUM(amount), 0) FROM points_transactions WHERE tx_type = 'earn'"));
    return q.next() ? q.value(0).toInt() : 0;
}

bool GamificationRepository::insertPointsTransaction(const PointsTransaction& tx, QString* errorOut) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "INSERT INTO points_transactions (event_id, tx_type, amount, balance_after, description, related_type, related_id, created_at, local_date) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    q.addBindValue(dbText(tx.eventId));
    q.addBindValue(dbText(tx.txType));
    q.addBindValue(tx.amount);
    q.addBindValue(tx.balanceAfter);
    q.addBindValue(dbText(tx.description));
    q.addBindValue(dbText(tx.relatedType));
    q.addBindValue(tx.relatedId);
    q.addBindValue(tx.createdAtUtc.isEmpty() ? timeutil::nowUtcIso() : tx.createdAtUtc);
    q.addBindValue(tx.localDate.isEmpty() ? timeutil::todayLocalDateStr() : tx.localDate);
    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return false;
    }
    return true;
}

QList<PointsTransaction> GamificationRepository::listPointsTransactions(int limit) const {
    QList<PointsTransaction> list;
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "SELECT id, event_id, tx_type, amount, balance_after, description, related_type, related_id, created_at, local_date "
        "FROM points_transactions ORDER BY id DESC LIMIT ?"));
    q.addBindValue(limit);
    if (q.exec()) {
        while (q.next()) {
            PointsTransaction t;
            t.id = q.value(0).toLongLong();
            t.eventId = q.value(1).toString();
            t.txType = q.value(2).toString();
            t.amount = q.value(3).toInt();
            t.balanceAfter = q.value(4).toInt();
            t.description = q.value(5).toString();
            t.relatedType = q.value(6).toString();
            t.relatedId = q.value(7).toLongLong();
            t.createdAtUtc = q.value(8).toString();
            t.localDate = q.value(9).toString();
            list.append(t);
        }
    }
    return list;
}

int GamificationRepository::currentTotalXp() const {
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral("SELECT total_xp_after FROM xp_transactions ORDER BY id DESC LIMIT 1"));
    return q.next() ? q.value(0).toInt() : 0;
}

bool GamificationRepository::insertXpTransaction(const XpTransaction& tx, QString* errorOut) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "INSERT INTO xp_transactions (event_id, amount, total_xp_after, description, related_type, related_id, created_at) "
        "VALUES (?, ?, ?, ?, ?, ?, ?)"));
    q.addBindValue(dbText(tx.eventId));
    q.addBindValue(tx.amount);
    q.addBindValue(tx.totalXpAfter);
    q.addBindValue(dbText(tx.description));
    q.addBindValue(dbText(tx.relatedType));
    q.addBindValue(tx.relatedId);
    q.addBindValue(tx.createdAtUtc.isEmpty() ? timeutil::nowUtcIso() : tx.createdAtUtc);
    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return false;
    }
    return true;
}

QList<XpTransaction> GamificationRepository::listXpTransactions(int limit) const {
    QList<XpTransaction> list;
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "SELECT id, event_id, amount, total_xp_after, description, related_type, related_id, created_at "
        "FROM xp_transactions ORDER BY id DESC LIMIT ?"));
    q.addBindValue(limit);
    if (q.exec()) {
        while (q.next()) {
            XpTransaction t;
            t.id = q.value(0).toLongLong();
            t.eventId = q.value(1).toString();
            t.amount = q.value(2).toInt();
            t.totalXpAfter = q.value(3).toInt();
            t.description = q.value(4).toString();
            t.relatedType = q.value(5).toString();
            t.relatedId = q.value(6).toLongLong();
            t.createdAtUtc = q.value(7).toString();
            list.append(t);
        }
    }
    return list;
}

QList<UserLevelDef> GamificationRepository::listLevelDefs() const {
    QList<UserLevelDef> list;
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral("SELECT level, title, min_xp FROM user_levels ORDER BY level ASC"));
    while (q.next()) {
        UserLevelDef d;
        d.level = q.value(0).toInt();
        d.title = q.value(1).toString();
        d.minXp = q.value(2).toInt();
        list.append(d);
    }
    return list;
}

bool GamificationRepository::updateLevelDef(int level, const QString& title, int minXp) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("INSERT OR REPLACE INTO user_levels (level, title, min_xp) VALUES (?, ?, ?)"));
    q.addBindValue(level);
    q.addBindValue(title);
    q.addBindValue(minXp);
    return q.exec();
}

bool GamificationRepository::upsertStreakRecord(const StreakDayRecord& rec) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "INSERT INTO streak_records (local_date, commitment_pct, study_seconds, review_completed, is_rest_day, is_emergency_pause, qualified, streak_count, evaluated_at) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?) "
        "ON CONFLICT(local_date) DO UPDATE SET commitment_pct = excluded.commitment_pct, "
        "study_seconds = excluded.study_seconds, review_completed = excluded.review_completed, "
        "is_rest_day = excluded.is_rest_day, is_emergency_pause = excluded.is_emergency_pause, "
        "qualified = excluded.qualified, streak_count = excluded.streak_count, evaluated_at = excluded.evaluated_at"));
    q.addBindValue(rec.localDate);
    q.addBindValue(rec.commitmentPct);
    q.addBindValue(rec.studySeconds);
    q.addBindValue(rec.reviewCompleted ? 1 : 0);
    q.addBindValue(rec.isRestDay ? 1 : 0);
    q.addBindValue(rec.isEmergencyPause ? 1 : 0);
    q.addBindValue(rec.qualified ? 1 : 0);
    q.addBindValue(rec.streakCount);
    q.addBindValue(rec.evaluatedAtUtc.isEmpty() ? timeutil::nowUtcIso() : rec.evaluatedAtUtc);
    return q.exec();
}

std::optional<StreakDayRecord> GamificationRepository::getStreakRecord(const QString& localDate) const {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "SELECT local_date, commitment_pct, study_seconds, review_completed, is_rest_day, is_emergency_pause, qualified, streak_count, evaluated_at "
        "FROM streak_records WHERE local_date = ?"));
    q.addBindValue(localDate);
    if (q.exec() && q.next()) {
        StreakDayRecord r;
        r.localDate = q.value(0).toString();
        r.commitmentPct = q.value(1).toDouble();
        r.studySeconds = q.value(2).toLongLong();
        r.reviewCompleted = q.value(3).toInt() != 0;
        r.isRestDay = q.value(4).toInt() != 0;
        r.isEmergencyPause = q.value(5).toInt() != 0;
        r.qualified = q.value(6).toInt() != 0;
        r.streakCount = q.value(7).toInt();
        r.evaluatedAtUtc = q.value(8).toString();
        return r;
    }
    return std::nullopt;
}

QList<StreakDayRecord> GamificationRepository::listStreakRecords(int limitDays) const {
    QList<StreakDayRecord> list;
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "SELECT local_date, commitment_pct, study_seconds, review_completed, is_rest_day, is_emergency_pause, qualified, streak_count, evaluated_at "
        "FROM streak_records ORDER BY local_date DESC LIMIT ?"));
    q.addBindValue(limitDays);
    if (q.exec()) {
        while (q.next()) {
            StreakDayRecord r;
            r.localDate = q.value(0).toString();
            r.commitmentPct = q.value(1).toDouble();
            r.studySeconds = q.value(2).toLongLong();
            r.reviewCompleted = q.value(3).toInt() != 0;
            r.isRestDay = q.value(4).toInt() != 0;
            r.isEmergencyPause = q.value(5).toInt() != 0;
            r.qualified = q.value(6).toInt() != 0;
            r.streakCount = q.value(7).toInt();
            r.evaluatedAtUtc = q.value(8).toString();
            list.append(r);
        }
    }
    return list;
}

int GamificationRepository::longestHistoricalStreak() const {
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral("SELECT COALESCE(MAX(streak_count), 0) FROM streak_records"));
    return q.next() ? q.value(0).toInt() : 0;
}

bool GamificationRepository::setRestDay(const RestDay& rd) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("INSERT OR REPLACE INTO rest_days (local_date, kind, reason, created_at) VALUES (?, ?, ?, ?)"));
    q.addBindValue(dbText(rd.localDate));
    q.addBindValue(dbText(rd.kind));
    q.addBindValue(dbText(rd.reason));
    q.addBindValue(rd.createdAtUtc.isEmpty() ? timeutil::nowUtcIso() : rd.createdAtUtc);
    return q.exec();
}

bool GamificationRepository::removeRestDay(const QString& localDate) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("DELETE FROM rest_days WHERE local_date = ?"));
    q.addBindValue(localDate);
    return q.exec();
}

std::optional<RestDay> GamificationRepository::getRestDay(const QString& localDate) const {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("SELECT local_date, kind, reason, created_at FROM rest_days WHERE local_date = ?"));
    q.addBindValue(localDate);
    if (q.exec() && q.next()) {
        RestDay r;
        r.localDate = q.value(0).toString();
        r.kind = q.value(1).toString();
        r.reason = q.value(2).toString();
        r.createdAtUtc = q.value(3).toString();
        return r;
    }
    return std::nullopt;
}

QList<RestDay> GamificationRepository::listRestDays() const {
    QList<RestDay> list;
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral("SELECT local_date, kind, reason, created_at FROM rest_days ORDER BY local_date DESC"));
    while (q.next()) {
        RestDay r;
        r.localDate = q.value(0).toString();
        r.kind = q.value(1).toString();
        r.reason = q.value(2).toString();
        r.createdAtUtc = q.value(3).toString();
        list.append(r);
    }
    return list;
}

QList<Achievement> GamificationRepository::listAllAchievements() const {
    QList<Achievement> list;
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral(
        "SELECT a.code, a.name, a.description, a.icon, a.category, a.criteria_text, a.mp_reward, a.xp_reward, "
        "CASE WHEN u.achievement_code IS NOT NULL THEN 1 ELSE 0 END, COALESCE(u.unlocked_at, '') "
        "FROM achievements a LEFT JOIN unlocked_achievements u ON a.code = u.achievement_code "
        "ORDER BY a.category ASC, a.code ASC"));
    while (q.next()) {
        Achievement a;
        a.code = q.value(0).toString();
        a.name = q.value(1).toString();
        a.description = q.value(2).toString();
        a.icon = q.value(3).toString();
        a.category = q.value(4).toString();
        a.criteriaText = q.value(5).toString();
        a.mpReward = q.value(6).toInt();
        a.xpReward = q.value(7).toInt();
        a.unlocked = q.value(8).toInt() != 0;
        a.unlockedAtUtc = q.value(9).toString();
        list.append(a);
    }
    return list;
}

bool GamificationRepository::isAchievementUnlocked(const QString& code) const {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("SELECT 1 FROM unlocked_achievements WHERE achievement_code = ?"));
    q.addBindValue(code);
    return q.exec() && q.next();
}

bool GamificationRepository::unlockAchievement(const QString& code) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("INSERT OR IGNORE INTO unlocked_achievements (achievement_code, unlocked_at) VALUES (?, ?)"));
    q.addBindValue(code);
    q.addBindValue(timeutil::nowUtcIso());
    return q.exec() && q.numRowsAffected() > 0;
}

} // namespace momentum
