#include "CommitmentRepository.h"
#include "../utils/TimeUtils.h"

#include <QSqlError>
#include <QSqlQuery>

namespace momentum {

CommitmentRepository::CommitmentRepository(DatabaseManager& db) : m_db(db) {}

QList<DailyCommitment> CommitmentRepository::listForDate(const QString& localDate) const {
    QList<DailyCommitment> list;
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "SELECT id, local_date, slot_index, title, description, estimated_minutes, COALESCE(task_id, 0), "
        "completion_criteria, status, confirmed_at, completed_at, updated_at "
        "FROM daily_commitments WHERE local_date = ? ORDER BY slot_index ASC, id ASC"));
    q.addBindValue(localDate);
    if (q.exec()) {
        while (q.next()) {
            DailyCommitment c;
            c.id = q.value(0).toLongLong();
            c.localDate = q.value(1).toString();
            c.slotIndex = q.value(2).toInt();
            c.title = q.value(3).toString();
            c.description = q.value(4).toString();
            c.estimatedMinutes = q.value(5).toInt();
            c.taskId = q.value(6).toLongLong();
            c.completionCriteria = q.value(7).toString();
            c.status = q.value(8).toString();
            c.confirmedAtUtc = q.value(9).toString();
            c.completedAtUtc = q.value(10).toString();
            c.updatedAtUtc = q.value(11).toString();
            list.append(c);
        }
    }
    return list;
}

std::optional<DailyCommitment> CommitmentRepository::findById(qint64 id) const {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "SELECT id, local_date, slot_index, title, description, estimated_minutes, COALESCE(task_id, 0), "
        "completion_criteria, status, confirmed_at, completed_at, updated_at "
        "FROM daily_commitments WHERE id = ?"));
    q.addBindValue(id);
    if (q.exec() && q.next()) {
        DailyCommitment c;
        c.id = q.value(0).toLongLong();
        c.localDate = q.value(1).toString();
        c.slotIndex = q.value(2).toInt();
        c.title = q.value(3).toString();
        c.description = q.value(4).toString();
        c.estimatedMinutes = q.value(5).toInt();
        c.taskId = q.value(6).toLongLong();
        c.completionCriteria = q.value(7).toString();
        c.status = q.value(8).toString();
        c.confirmedAtUtc = q.value(9).toString();
        c.completedAtUtc = q.value(10).toString();
        c.updatedAtUtc = q.value(11).toString();
        return c;
    }
    return std::nullopt;
}

qint64 CommitmentRepository::createCommitment(const DailyCommitment& c, QString* errorOut) {
    if (c.title.trimmed().isEmpty()) {
        if (errorOut) *errorOut = QStringLiteral("Commitment title cannot be empty.");
        return 0;
    }
    const QString date = c.localDate.isEmpty() ? timeutil::todayLocalDateStr() : c.localDate;
    const auto existing = listForDate(date);
    if (existing.size() >= 3) {
        if (errorOut) *errorOut = QStringLiteral("Maximum of 3 priority commitments per day.");
        return 0;
    }

    const QString now = timeutil::nowUtcIso();
    int slot = c.slotIndex > 0 ? c.slotIndex : (existing.size() + 1);
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "INSERT INTO daily_commitments (local_date, slot_index, title, description, estimated_minutes, task_id, completion_criteria, status, confirmed_at, completed_at, updated_at) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    q.addBindValue(date);
    q.addBindValue(slot);
    q.addBindValue(dbText(c.title.trimmed()));
    q.addBindValue(dbText(c.description));
    q.addBindValue(qMax(5, c.estimatedMinutes));
    q.addBindValue(c.taskId > 0 ? QVariant(c.taskId) : QVariant());
    q.addBindValue(dbText(c.completionCriteria));
    q.addBindValue(c.status.isEmpty() ? QStringLiteral("pending") : c.status);
    q.addBindValue(c.confirmedAtUtc.isEmpty() ? QVariant() : c.confirmedAtUtc);
    q.addBindValue(c.completedAtUtc.isEmpty() ? QVariant() : c.completedAtUtc);
    q.addBindValue(now);

    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return 0;
    }
    const qint64 id = q.lastInsertId().toLongLong();
    logAction(id, QStringLiteral("created"), c.title.trimmed());
    return id;
}

bool CommitmentRepository::updateCommitment(const DailyCommitment& c, const QString& changeReason, QString* errorOut) {
    auto prev = findById(c.id);
    if (!prev) {
        if (errorOut) *errorOut = QStringLiteral("Commitment not found.");
        return false;
    }
    const QString now = timeutil::nowUtcIso();
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "UPDATE daily_commitments SET title = ?, description = ?, estimated_minutes = ?, task_id = ?, "
        "completion_criteria = ?, updated_at = ? WHERE id = ?"));
    q.addBindValue(dbText(c.title.trimmed()));
    q.addBindValue(dbText(c.description));
    q.addBindValue(qMax(5, c.estimatedMinutes));
    q.addBindValue(c.taskId > 0 ? QVariant(c.taskId) : QVariant());
    q.addBindValue(dbText(c.completionCriteria));
    q.addBindValue(now);
    q.addBindValue(c.id);
    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return false;
    }
    if (!prev->confirmedAtUtc.isEmpty()) {
        logAction(c.id, QStringLiteral("modified_after_confirm"),
                  changeReason.isEmpty() ? QStringLiteral("Updated commitment details") : changeReason);
    }
    return true;
}

bool CommitmentRepository::setCommitmentStatus(qint64 id, const QString& status, const QString& reason, QString* errorOut) {
    auto prev = findById(id);
    if (!prev) {
        if (errorOut) *errorOut = QStringLiteral("Commitment not found.");
        return false;
    }
    const QString now = timeutil::nowUtcIso();
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "UPDATE daily_commitments SET status = ?, completed_at = ?, updated_at = ? WHERE id = ?"));
    q.addBindValue(status);
    q.addBindValue(status == QLatin1String("completed") ? now : QVariant());
    q.addBindValue(now);
    q.addBindValue(id);
    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return false;
    }
    logAction(id, QStringLiteral("status_") + status, reason.isEmpty() ? status : reason);
    return true;
}

bool CommitmentRepository::confirmContractForDate(const QString& localDate) {
    const QString now = timeutil::nowUtcIso();
    const auto list = listForDate(localDate);
    if (list.isEmpty()) return false;
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("UPDATE daily_commitments SET confirmed_at = COALESCE(NULLIF(confirmed_at,''), ?), updated_at = ? WHERE local_date = ?"));
    q.addBindValue(now);
    q.addBindValue(now);
    q.addBindValue(localDate);
    if (!q.exec()) return false;
    for (const auto& c : list) {
        if (c.confirmedAtUtc.isEmpty()) {
            logAction(c.id, QStringLiteral("confirmed"), QStringLiteral("Daily contract confirmed"));
        }
    }
    return true;
}

bool CommitmentRepository::isContractConfirmedForDate(const QString& localDate) const {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("SELECT COUNT(*) FROM daily_commitments WHERE local_date = ? AND confirmed_at IS NOT NULL AND confirmed_at != ''"));
    q.addBindValue(localDate);
    return q.exec() && q.next() && q.value(0).toInt() > 0;
}

bool CommitmentRepository::deleteCommitment(qint64 id) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("DELETE FROM daily_commitments WHERE id = ?"));
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

QList<DailyCommitmentLog> CommitmentRepository::listLogsForCommitment(qint64 commitmentId) const {
    QList<DailyCommitmentLog> logs;
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("SELECT id, commitment_id, action, details, created_at FROM daily_commitment_logs WHERE commitment_id = ? ORDER BY id DESC"));
    q.addBindValue(commitmentId);
    if (q.exec()) {
        while (q.next()) {
            DailyCommitmentLog l;
            l.id = q.value(0).toLongLong();
            l.commitmentId = q.value(1).toLongLong();
            l.action = q.value(2).toString();
            l.details = q.value(3).toString();
            l.createdAtUtc = q.value(4).toString();
            logs.append(l);
        }
    }
    return logs;
}

void CommitmentRepository::logAction(qint64 commitmentId, const QString& action, const QString& details) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("INSERT INTO daily_commitment_logs (commitment_id, action, details, created_at) VALUES (?, ?, ?, ?)"));
    q.addBindValue(commitmentId);
    q.addBindValue(action);
    q.addBindValue(details);
    q.addBindValue(timeutil::nowUtcIso());
    q.exec();
}

bool CommitmentRepository::saveDailyReview(const DailyReview& r, QString* errorOut) {
    const QString date = r.localDate.isEmpty() ? timeutil::todayLocalDateStr() : r.localDate;
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "INSERT INTO daily_reviews (local_date, completed_summary, missed_summary, blockers, improvement_plan, completed_count, total_count, created_at) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?) "
        "ON CONFLICT(local_date) DO UPDATE SET completed_summary = excluded.completed_summary, "
        "missed_summary = excluded.missed_summary, blockers = excluded.blockers, "
        "improvement_plan = excluded.improvement_plan, completed_count = excluded.completed_count, total_count = excluded.total_count"));
    q.addBindValue(date);
    q.addBindValue(dbText(r.completedSummary));
    q.addBindValue(dbText(r.missedSummary));
    q.addBindValue(dbText(r.blockers));
    q.addBindValue(dbText(r.improvementPlan));
    q.addBindValue(r.completedCount);
    q.addBindValue(r.totalCount);
    q.addBindValue(timeutil::nowUtcIso());
    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return false;
    }
    return true;
}

std::optional<DailyReview> CommitmentRepository::getDailyReview(const QString& localDate) const {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "SELECT id, local_date, completed_summary, missed_summary, blockers, improvement_plan, completed_count, total_count, created_at "
        "FROM daily_reviews WHERE local_date = ?"));
    q.addBindValue(localDate);
    if (q.exec() && q.next()) {
        DailyReview r;
        r.id = q.value(0).toLongLong();
        r.localDate = q.value(1).toString();
        r.completedSummary = q.value(2).toString();
        r.missedSummary = q.value(3).toString();
        r.blockers = q.value(4).toString();
        r.improvementPlan = q.value(5).toString();
        r.completedCount = q.value(6).toInt();
        r.totalCount = q.value(7).toInt();
        r.createdAtUtc = q.value(8).toString();
        return r;
    }
    return std::nullopt;
}

bool CommitmentRepository::saveWeeklyReview(const WeeklyReview& r, QString* errorOut) {
    const QString wk = r.weekStartDate.isEmpty() ? timeutil::weekStartLocalDateStr() : r.weekStartDate;
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "INSERT INTO weekly_reviews (week_start_date, summary, wins, adjustments, created_at) "
        "VALUES (?, ?, ?, ?, ?) "
        "ON CONFLICT(week_start_date) DO UPDATE SET summary = excluded.summary, wins = excluded.wins, adjustments = excluded.adjustments"));
    q.addBindValue(wk);
    q.addBindValue(dbText(r.summary));
    q.addBindValue(dbText(r.wins));
    q.addBindValue(dbText(r.adjustments));
    q.addBindValue(timeutil::nowUtcIso());
    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return false;
    }
    return true;
}

std::optional<WeeklyReview> CommitmentRepository::getWeeklyReview(const QString& weekStartDate) const {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("SELECT id, week_start_date, summary, wins, adjustments, created_at FROM weekly_reviews WHERE week_start_date = ?"));
    q.addBindValue(weekStartDate);
    if (q.exec() && q.next()) {
        WeeklyReview r;
        r.id = q.value(0).toLongLong();
        r.weekStartDate = q.value(1).toString();
        r.summary = q.value(2).toString();
        r.wins = q.value(3).toString();
        r.adjustments = q.value(4).toString();
        r.createdAtUtc = q.value(5).toString();
        return r;
    }
    return std::nullopt;
}

} // namespace momentum
