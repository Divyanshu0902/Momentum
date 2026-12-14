#include "TaskRepository.h"
#include "../utils/TimeUtils.h"

#include <QSqlError>
#include <QSqlQuery>

namespace momentum {

TaskRepository::TaskRepository(DatabaseManager& db) : m_db(db) {}

Task TaskRepository::mapRow(const QSqlQuery& q) {
    Task t;
    t.id = q.value(0).toLongLong();
    t.title = q.value(1).toString();
    t.description = q.value(2).toString();
    t.status = taskStatusFromString(q.value(3).toString());
    t.priority = q.value(4).toInt();
    t.isDailyPriority = q.value(5).toInt() != 0;
    t.estimatedMinutes = q.value(6).toInt();
    t.actualSeconds = q.value(7).toLongLong();
    t.createdAtUtc = q.value(8).toString();
    t.completedAtUtc = q.value(9).toString();
    t.updatedAtUtc = q.value(10).toString();
    return t;
}

QList<Task> TaskRepository::listAll() const {
    QList<Task> result;
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral(
        "SELECT id, title, description, status, priority, is_daily_priority, "
        "estimated_minutes, actual_seconds, created_at, completed_at, updated_at "
        "FROM tasks ORDER BY is_daily_priority DESC, priority ASC, id DESC"));
    while (q.next()) {
        result.append(mapRow(q));
    }
    return result;
}

QList<Task> TaskRepository::listByStatus(TaskStatus status) const {
    QList<Task> result;
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "SELECT id, title, description, status, priority, is_daily_priority, "
        "estimated_minutes, actual_seconds, created_at, completed_at, updated_at "
        "FROM tasks WHERE status = ? ORDER BY is_daily_priority DESC, priority ASC, id DESC"));
    q.addBindValue(taskStatusToString(status));
    if (q.exec()) {
        while (q.next()) {
            result.append(mapRow(q));
        }
    }
    return result;
}

QList<Task> TaskRepository::listActiveTasks() const {
    QList<Task> result;
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral(
        "SELECT id, title, description, status, priority, is_daily_priority, "
        "estimated_minutes, actual_seconds, created_at, completed_at, updated_at "
        "FROM tasks WHERE status != 'completed' ORDER BY is_daily_priority DESC, priority ASC, id DESC"));
    while (q.next()) {
        result.append(mapRow(q));
    }
    return result;
}

int TaskRepository::countDailyPriorityTasks() const {
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral("SELECT COUNT(*) FROM tasks WHERE is_daily_priority = 1 AND status != 'completed'"));
    return q.next() ? q.value(0).toInt() : 0;
}

std::optional<Task> TaskRepository::findById(qint64 id) const {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "SELECT id, title, description, status, priority, is_daily_priority, "
        "estimated_minutes, actual_seconds, created_at, completed_at, updated_at "
        "FROM tasks WHERE id = ?"));
    q.addBindValue(id);
    if (q.exec() && q.next()) {
        return mapRow(q);
    }
    return std::nullopt;
}

qint64 TaskRepository::createTask(const Task& task, QString* errorOut) {
    if (task.title.trimmed().isEmpty()) {
        if (errorOut) *errorOut = QStringLiteral("Task title cannot be empty.");
        return 0;
    }
    if (task.isDailyPriority && countDailyPriorityTasks() >= 3) {
        if (errorOut) *errorOut = QStringLiteral("Maximum of 3 active daily priority tasks reached.");
        return 0;
    }

    const QString now = timeutil::nowUtcIso();
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "INSERT INTO tasks (title, description, status, priority, is_daily_priority, estimated_minutes, actual_seconds, created_at, completed_at, updated_at) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    q.addBindValue(dbText(task.title.trimmed()));
    q.addBindValue(dbText(task.description));
    q.addBindValue(taskStatusToString(task.status));
    q.addBindValue(task.priority);
    q.addBindValue(task.isDailyPriority ? 1 : 0);
    q.addBindValue(qMax(1, task.estimatedMinutes));
    q.addBindValue(qMax<qint64>(0, task.actualSeconds));
    q.addBindValue(now);
    q.addBindValue(task.status == TaskStatus::Completed ? now : QVariant());
    q.addBindValue(now);

    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return 0;
    }
    return q.lastInsertId().toLongLong();
}

bool TaskRepository::updateTask(const Task& task, QString* errorOut) {
    if (task.title.trimmed().isEmpty()) {
        if (errorOut) *errorOut = QStringLiteral("Task title cannot be empty.");
        return false;
    }
    auto existing = findById(task.id);
    if (!existing) {
        if (errorOut) *errorOut = QStringLiteral("Task not found.");
        return false;
    }
    if (task.isDailyPriority && !existing->isDailyPriority && task.status != TaskStatus::Completed) {
        if (countDailyPriorityTasks() >= 3) {
            if (errorOut) *errorOut = QStringLiteral("Maximum of 3 active daily priority tasks reached.");
            return false;
        }
    }

    const QString now = timeutil::nowUtcIso();
    QString completedAt = existing->completedAtUtc;
    if (task.status == TaskStatus::Completed && existing->status != TaskStatus::Completed) {
        completedAt = now;
    } else if (task.status != TaskStatus::Completed) {
        completedAt.clear();
    }

    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral(
        "UPDATE tasks SET title = ?, description = ?, status = ?, priority = ?, is_daily_priority = ?, "
        "estimated_minutes = ?, completed_at = ?, updated_at = ? WHERE id = ?"));
    q.addBindValue(dbText(task.title.trimmed()));
    q.addBindValue(dbText(task.description));
    q.addBindValue(taskStatusToString(task.status));
    q.addBindValue(task.priority);
    q.addBindValue(task.isDailyPriority ? 1 : 0);
    q.addBindValue(qMax(1, task.estimatedMinutes));
    q.addBindValue(completedAt.isEmpty() ? QVariant() : completedAt);
    q.addBindValue(now);
    q.addBindValue(task.id);

    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return false;
    }
    return true;
}

bool TaskRepository::setStatus(qint64 id, TaskStatus status, QString* errorOut) {
    const QString now = timeutil::nowUtcIso();
    QSqlQuery q(m_db.database());
    if (status == TaskStatus::Completed) {
        q.prepare(QStringLiteral("UPDATE tasks SET status = 'completed', completed_at = COALESCE(NULLIF(completed_at,''), ?), updated_at = ? WHERE id = ?"));
        q.addBindValue(now);
        q.addBindValue(now);
        q.addBindValue(id);
    } else {
        q.prepare(QStringLiteral("UPDATE tasks SET status = ?, completed_at = NULL, updated_at = ? WHERE id = ?"));
        q.addBindValue(taskStatusToString(status));
        q.addBindValue(now);
        q.addBindValue(id);
    }
    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool TaskRepository::addActualSeconds(qint64 id, qint64 deltaSeconds) {
    if (id <= 0 || deltaSeconds <= 0) return false;
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("UPDATE tasks SET actual_seconds = actual_seconds + ?, updated_at = ? WHERE id = ?"));
    q.addBindValue(deltaSeconds);
    q.addBindValue(timeutil::nowUtcIso());
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

bool TaskRepository::deleteTask(qint64 id, QString* errorOut) {
    // ON DELETE SET NULL preserves focus_sessions, study_sessions, daily_commitments, boss_objectives
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("DELETE FROM tasks WHERE id = ?"));
    q.addBindValue(id);
    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

} // namespace momentum
