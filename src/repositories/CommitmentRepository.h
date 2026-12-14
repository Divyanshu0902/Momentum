#pragma once

#include "../database/DatabaseManager.h"
#include "../models/DomainModels.h"

#include <QList>
#include <optional>

namespace momentum {

class CommitmentRepository {
public:
    explicit CommitmentRepository(DatabaseManager& db);

    QList<DailyCommitment> listForDate(const QString& localDate) const;
    std::optional<DailyCommitment> findById(qint64 id) const;
    qint64 createCommitment(const DailyCommitment& c, QString* errorOut = nullptr);
    bool updateCommitment(const DailyCommitment& c, const QString& changeReason = QString(), QString* errorOut = nullptr);
    bool setCommitmentStatus(qint64 id, const QString& status, const QString& reason = QString(), QString* errorOut = nullptr);
    bool confirmContractForDate(const QString& localDate);
    bool isContractConfirmedForDate(const QString& localDate) const;
    bool deleteCommitment(qint64 id);
    QList<DailyCommitmentLog> listLogsForCommitment(qint64 commitmentId) const;

    bool saveDailyReview(const DailyReview& r, QString* errorOut = nullptr);
    std::optional<DailyReview> getDailyReview(const QString& localDate) const;

    bool saveWeeklyReview(const WeeklyReview& r, QString* errorOut = nullptr);
    std::optional<WeeklyReview> getWeeklyReview(const QString& weekStartDate) const;

private:
    void logAction(qint64 commitmentId, const QString& action, const QString& details);
    DatabaseManager& m_db;
};

} // namespace momentum
