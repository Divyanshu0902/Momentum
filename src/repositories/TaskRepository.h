#pragma once

#include "../database/DatabaseManager.h"
#include "../models/DomainModels.h"

#include <QList>
#include <optional>

namespace momentum {

class TaskRepository {
public:
    explicit TaskRepository(DatabaseManager& db);

    QList<Task> listAll() const;
    QList<Task> listByStatus(TaskStatus status) const;
    QList<Task> listActiveTasks() const; // todo + in_progress
    int countDailyPriorityTasks() const;
    std::optional<Task> findById(qint64 id) const;

    qint64 createTask(const Task& task, QString* errorOut = nullptr);
    bool updateTask(const Task& task, QString* errorOut = nullptr);
    bool setStatus(qint64 id, TaskStatus status, QString* errorOut = nullptr);
    bool addActualSeconds(qint64 id, qint64 deltaSeconds);
    bool deleteTask(qint64 id, QString* errorOut = nullptr);

private:
    static Task mapRow(const class QSqlQuery& q);
    DatabaseManager& m_db;
};

} // namespace momentum
