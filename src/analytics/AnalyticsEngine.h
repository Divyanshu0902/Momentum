#pragma once

#include "../database/DatabaseManager.h"
#include "../models/DomainModels.h"
#include "../repositories/GamificationRepository.h"

#include <QList>

namespace momentum {

enum class AnalyticsRange {
    Day,
    Week,
    Month,
    Year,
    Lifetime
};

enum class AnalyticsMetric {
    HoursStudied,
    CompletedSessions,
    TasksCompleted,
    CommitmentCompletionPct
};

class AnalyticsEngine {
public:
    AnalyticsEngine(DatabaseManager& db, GamificationRepository& gamRepo);

    AnalyticsSummary buildSummary(AnalyticsRange range) const;
    QList<AnalyticsPoint> buildSeries(AnalyticsRange range, AnalyticsMetric metric) const;
    QList<StreakDayRecord> buildStreakCalendar(int days = 35) const;

private:
    QDate rangeStartDate(AnalyticsRange range) const;
    QDate earliestActivityDate() const;
    double queryMetricForDateRange(const QString& startStr, const QString& endStr, AnalyticsMetric metric) const;

    DatabaseManager& m_db;
    GamificationRepository& m_gamRepo;
};

} // namespace momentum
