#include "ProgressionRepository.h"
#include "../utils/TimeUtils.h"

#include <QSqlError>
#include <QSqlQuery>

namespace momentum {

ProgressionRepository::ProgressionRepository(DatabaseManager& db) : m_db(db) {}

qint64 ProgressionRepository::createBossBattle(const BossBattle& boss, QString* errorOut) {
    if (boss.name.trimmed().isEmpty()) {
        if (errorOut) *errorOut = QStringLiteral("Boss battle name cannot be empty.");
        return 0;
    }
    DatabaseTransaction tx(m_db.database());
    const QString now = timeutil::nowUtcIso();
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "INSERT INTO boss_battles (name, description, difficulty, status, was_abandoned, mp_reward, xp_reward, start_date, target_date, created_at) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    q.addBindValue(dbText(boss.name.trimmed()));
    q.addBindValue(dbText(boss.description));
    q.addBindValue(boss.difficulty.isEmpty() ? QStringLiteral("Medium") : boss.difficulty);
    q.addBindValue(boss.status.isEmpty() ? QStringLiteral("active") : boss.status);
    q.addBindValue(boss.wasAbandoned ? 1 : 0);
    q.addBindValue(boss.mpReward);
    q.addBindValue(boss.xpReward);
    q.addBindValue(boss.startDate.isEmpty() ? timeutil::todayLocalDateStr() : boss.startDate);
    q.addBindValue(boss.targetDate.isEmpty() ? QDate::currentDate().addDays(7).toString(Qt::ISODate) : boss.targetDate);
    q.addBindValue(now);

    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return 0;
    }
    const qint64 bossId = q.lastInsertId().toLongLong();
    int order = 0;
    for (const auto& obj : boss.objectives) {
        QSqlQuery oq(m_db.database());
        oq.prepare(QStringLiteral("INSERT INTO boss_objectives (boss_id, title, linked_task_id, is_completed, sort_order) VALUES (?, ?, ?, ?, ?)"));
        oq.addBindValue(bossId);
        oq.addBindValue(obj.title.trimmed());
        oq.addBindValue(obj.linkedTaskId > 0 ? QVariant(obj.linkedTaskId) : QVariant());
        oq.addBindValue(obj.isCompleted ? 1 : 0);
        oq.addBindValue(order++);
        oq.exec();
    }
    tx.commit();
    return bossId;
}

QList<BossObjective> ProgressionRepository::listObjectivesForBoss(qint64 bossId) const {
    QList<BossObjective> list;
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("SELECT id, boss_id, title, COALESCE(linked_task_id, 0), is_completed, sort_order FROM boss_objectives WHERE boss_id = ? ORDER BY sort_order ASC, id ASC"));
    q.addBindValue(bossId);
    if (q.exec()) {
        while (q.next()) {
            BossObjective o;
            o.id = q.value(0).toLongLong();
            o.bossId = q.value(1).toLongLong();
            o.title = q.value(2).toString();
            o.linkedTaskId = q.value(3).toLongLong();
            o.isCompleted = q.value(4).toInt() != 0;
            o.sortOrder = q.value(5).toInt();
            list.append(o);
        }
    }
    return list;
}

QList<BossBattle> ProgressionRepository::listBossBattles() const {
    QList<BossBattle> list;
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral(
        "SELECT id, name, description, difficulty, status, was_abandoned, mp_reward, xp_reward, start_date, target_date, COALESCE(completed_at, ''), created_at "
        "FROM boss_battles ORDER BY CASE status WHEN 'active' THEN 0 WHEN 'paused' THEN 1 WHEN 'abandoned' THEN 2 ELSE 3 END, id DESC"));
    while (q.next()) {
        BossBattle b;
        b.id = q.value(0).toLongLong();
        b.name = q.value(1).toString();
        b.description = q.value(2).toString();
        b.difficulty = q.value(3).toString();
        b.status = q.value(4).toString();
        b.wasAbandoned = q.value(5).toInt() != 0;
        b.mpReward = q.value(6).toInt();
        b.xpReward = q.value(7).toInt();
        b.startDate = q.value(8).toString();
        b.targetDate = q.value(9).toString();
        b.completedAtUtc = q.value(10).toString();
        b.createdAtUtc = q.value(11).toString();
        b.objectives = listObjectivesForBoss(b.id);
        list.append(b);
    }
    return list;
}

std::optional<BossBattle> ProgressionRepository::findBossBattle(qint64 id) const {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "SELECT id, name, description, difficulty, status, was_abandoned, mp_reward, xp_reward, start_date, target_date, COALESCE(completed_at, ''), created_at "
        "FROM boss_battles WHERE id = ?"));
    q.addBindValue(id);
    if (q.exec() && q.next()) {
        BossBattle b;
        b.id = q.value(0).toLongLong();
        b.name = q.value(1).toString();
        b.description = q.value(2).toString();
        b.difficulty = q.value(3).toString();
        b.status = q.value(4).toString();
        b.wasAbandoned = q.value(5).toInt() != 0;
        b.mpReward = q.value(6).toInt();
        b.xpReward = q.value(7).toInt();
        b.startDate = q.value(8).toString();
        b.targetDate = q.value(9).toString();
        b.completedAtUtc = q.value(10).toString();
        b.createdAtUtc = q.value(11).toString();
        b.objectives = listObjectivesForBoss(b.id);
        return b;
    }
    return std::nullopt;
}

bool ProgressionRepository::updateBossStatus(qint64 id, const QString& status, bool markAbandoned, const QString& completedAtUtc) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "UPDATE boss_battles SET status = ?, was_abandoned = CASE WHEN ? = 1 THEN 1 ELSE was_abandoned END, "
        "completed_at = CASE WHEN ? != '' THEN ? ELSE completed_at END WHERE id = ?"));
    q.addBindValue(status);
    q.addBindValue(markAbandoned ? 1 : 0);
    q.addBindValue(completedAtUtc);
    q.addBindValue(completedAtUtc);
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

bool ProgressionRepository::setObjectiveCompleted(qint64 objectiveId, bool completed) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("UPDATE boss_objectives SET is_completed = ? WHERE id = ?"));
    q.addBindValue(completed ? 1 : 0);
    q.addBindValue(objectiveId);
    return q.exec() && q.numRowsAffected() > 0;
}

qint64 ProgressionRepository::addBossObjective(qint64 bossId, const QString& title, qint64 linkedTaskId) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("INSERT INTO boss_objectives (boss_id, title, linked_task_id, is_completed, sort_order) VALUES (?, ?, ?, 0, 99)"));
    q.addBindValue(bossId);
    q.addBindValue(title.trimmed());
    q.addBindValue(linkedTaskId > 0 ? QVariant(linkedTaskId) : QVariant());
    if (!q.exec()) return 0;
    return q.lastInsertId().toLongLong();
}

bool ProgressionRepository::deleteBossBattle(qint64 id) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("DELETE FROM boss_battles WHERE id = ?"));
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

int ProgressionRepository::countCompletedBosses() const {
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral("SELECT COUNT(*) FROM boss_battles WHERE status = 'completed'"));
    return q.next() ? q.value(0).toInt() : 0;
}

QList<Quest> ProgressionRepository::listQuests() const {
    QList<Quest> list;
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral(
        "SELECT id, code, scope, title, description, metric_type, target_value, current_value, "
        "mp_reward, xp_reward, period_key, is_completed, reward_claimed, is_enabled FROM quests ORDER BY scope ASC, id ASC"));
    while (q.next()) {
        Quest qt;
        qt.id = q.value(0).toLongLong();
        qt.code = q.value(1).toString();
        qt.scope = q.value(2).toString();
        qt.title = q.value(3).toString();
        qt.description = q.value(4).toString();
        qt.metricType = q.value(5).toString();
        qt.targetValue = q.value(6).toInt();
        qt.currentValue = q.value(7).toInt();
        qt.mpReward = q.value(8).toInt();
        qt.xpReward = q.value(9).toInt();
        qt.periodKey = q.value(10).toString();
        qt.isCompleted = q.value(11).toInt() != 0;
        qt.rewardClaimed = q.value(12).toInt() != 0;
        qt.isEnabled = q.value(13).toInt() != 0;
        list.append(qt);
    }
    return list;
}

bool ProgressionRepository::upsertQuest(const Quest& quest) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "INSERT INTO quests (code, scope, title, description, metric_type, target_value, current_value, mp_reward, xp_reward, period_key, is_completed, reward_claimed, is_enabled) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?) "
        "ON CONFLICT(code) DO UPDATE SET scope = excluded.scope, title = excluded.title, description = excluded.description, "
        "metric_type = excluded.metric_type, target_value = excluded.target_value, current_value = excluded.current_value, "
        "mp_reward = excluded.mp_reward, xp_reward = excluded.xp_reward, period_key = excluded.period_key, "
        "is_completed = excluded.is_completed, reward_claimed = excluded.reward_claimed, is_enabled = excluded.is_enabled"));
    q.addBindValue(quest.code);
    q.addBindValue(quest.scope);
    q.addBindValue(quest.title);
    q.addBindValue(quest.description);
    q.addBindValue(quest.metricType);
    q.addBindValue(quest.targetValue);
    q.addBindValue(quest.currentValue);
    q.addBindValue(quest.mpReward);
    q.addBindValue(quest.xpReward);
    q.addBindValue(quest.periodKey);
    q.addBindValue(quest.isCompleted ? 1 : 0);
    q.addBindValue(quest.rewardClaimed ? 1 : 0);
    q.addBindValue(quest.isEnabled ? 1 : 0);
    return q.exec();
}

bool ProgressionRepository::updateQuestProgress(const QString& code, const QString& periodKey, int currentValue, bool completed) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "UPDATE quests SET current_value = ?, is_completed = ? WHERE code = ? AND period_key = ?"));
    q.addBindValue(currentValue);
    q.addBindValue(completed ? 1 : 0);
    q.addBindValue(code);
    q.addBindValue(periodKey);
    return q.exec();
}

bool ProgressionRepository::markQuestRewardClaimed(const QString& code, const QString& periodKey) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("UPDATE quests SET reward_claimed = 1 WHERE code = ? AND period_key = ?"));
    q.addBindValue(code);
    q.addBindValue(periodKey);
    return q.exec() && q.numRowsAffected() > 0;
}

QList<PersonalRecord> ProgressionRepository::listPersonalRecords() const {
    QList<PersonalRecord> list;
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral("SELECT record_key, title, unit, current_value, previous_value, is_new, record_date, updated_at FROM personal_records ORDER BY record_key ASC"));
    while (q.next()) {
        PersonalRecord r;
        r.recordKey = q.value(0).toString();
        r.title = q.value(1).toString();
        r.unit = q.value(2).toString();
        r.currentValue = q.value(3).toDouble();
        r.previousValue = q.value(4).toDouble();
        r.isNew = q.value(5).toInt() != 0;
        r.recordDate = q.value(6).toString();
        r.updatedAtUtc = q.value(7).toString();
        list.append(r);
    }
    return list;
}

std::optional<PersonalRecord> ProgressionRepository::getPersonalRecord(const QString& key) const {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("SELECT record_key, title, unit, current_value, previous_value, is_new, record_date, updated_at FROM personal_records WHERE record_key = ?"));
    q.addBindValue(key);
    if (q.exec() && q.next()) {
        PersonalRecord r;
        r.recordKey = q.value(0).toString();
        r.title = q.value(1).toString();
        r.unit = q.value(2).toString();
        r.currentValue = q.value(3).toDouble();
        r.previousValue = q.value(4).toDouble();
        r.isNew = q.value(5).toInt() != 0;
        r.recordDate = q.value(6).toString();
        r.updatedAtUtc = q.value(7).toString();
        return r;
    }
    return std::nullopt;
}

bool ProgressionRepository::updatePersonalRecord(const QString& key, double newValue, const QString& recordDate) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "UPDATE personal_records SET previous_value = current_value, current_value = ?, is_new = 1, record_date = ?, updated_at = ? "
        "WHERE record_key = ?"));
    q.addBindValue(newValue);
    q.addBindValue(recordDate);
    q.addBindValue(timeutil::nowUtcIso());
    q.addBindValue(key);
    return q.exec() && q.numRowsAffected() > 0;
}

bool ProgressionRepository::insertTimelineEvent(const TimelineEvent& ev) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("INSERT OR IGNORE INTO milestone_events (event_key, category, title, description, occurred_at) VALUES (?, ?, ?, ?, ?)"));
    q.addBindValue(dbText(ev.eventKey));
    q.addBindValue(dbText(ev.category));
    q.addBindValue(dbText(ev.title));
    q.addBindValue(dbText(ev.description));
    q.addBindValue(ev.occurredAtUtc.isEmpty() ? timeutil::nowUtcIso() : ev.occurredAtUtc);
    return q.exec() && q.numRowsAffected() > 0;
}

QList<TimelineEvent> ProgressionRepository::listTimelineEvents(const QString& categoryFilter) const {
    QList<TimelineEvent> list;
    QSqlQuery q(m_db.database());
    if (categoryFilter.isEmpty() || categoryFilter == QLatin1String("All")) {
        q.exec(QStringLiteral("SELECT id, event_key, category, title, description, occurred_at FROM milestone_events ORDER BY occurred_at DESC, id DESC"));
    } else {
        q.prepare(QStringLiteral("SELECT id, event_key, category, title, description, occurred_at FROM milestone_events WHERE category = ? ORDER BY occurred_at DESC, id DESC"));
        q.addBindValue(categoryFilter);
        q.exec();
    }
    while (q.next()) {
        TimelineEvent ev;
        ev.id = q.value(0).toLongLong();
        ev.eventKey = q.value(1).toString();
        ev.category = q.value(2).toString();
        ev.title = q.value(3).toString();
        ev.description = q.value(4).toString();
        ev.occurredAtUtc = q.value(5).toString();
        list.append(ev);
    }
    return list;
}

} // namespace momentum
