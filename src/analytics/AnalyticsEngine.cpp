#include "AnalyticsEngine.h"
#include "../utils/TimeUtils.h"

#include <QSqlQuery>

namespace momentum {

AnalyticsEngine::AnalyticsEngine(DatabaseManager& db, GamificationRepository& gamRepo)
    : m_db(db), m_gamRepo(gamRepo) {}

QDate AnalyticsEngine::rangeStartDate(AnalyticsRange range) const {
    const QDate today = QDate::currentDate();
    switch (range) {
    case AnalyticsRange::Day:      return today;
    case AnalyticsRange::Week:     return today.addDays(-6);
    case AnalyticsRange::Month:    return today.addDays(-29);
    case AnalyticsRange::Year:     return QDate(today.year(), today.month(), 1).addMonths(-11);
    case AnalyticsRange::Lifetime: return QDate(1970, 1, 1);
    }
    return today.addDays(-6);
}

QDate AnalyticsEngine::earliestActivityDate() const {
    QDate earliest = QDate::currentDate();
    QSqlQuery q(m_db.database());

    auto checkDate = [&](const QString& dStr) {
        if (dStr.isEmpty()) return;
        const QDate d = QDate::fromString(dStr.left(10), Qt::ISODate);
        if (d.isValid() && d < earliest) earliest = d;
    };

    if (q.exec(QStringLiteral("SELECT MIN(local_date) FROM focus_sessions WHERE mode = 'focus'")) && q.next()) {
        checkDate(q.value(0).toString());
    }
    if (q.exec(QStringLiteral("SELECT MIN(local_date) FROM study_sessions")) && q.next()) {
        checkDate(q.value(0).toString());
    }
    if (q.exec(QStringLiteral("SELECT MIN(local_date) FROM daily_commitments")) && q.next()) {
        checkDate(q.value(0).toString());
    }
    if (q.exec(QStringLiteral("SELECT completed_at FROM tasks WHERE status = 'completed' AND completed_at IS NOT NULL"))) {
        while (q.next()) {
            checkDate(timeutil::localDateFromUtcIso(q.value(0).toString()));
        }
    }
    return earliest;
}

double AnalyticsEngine::queryMetricForDateRange(const QString& startStr, const QString& endStr, AnalyticsMetric metric) const {
    QSqlQuery q(m_db.database());
    if (metric == AnalyticsMetric::HoursStudied) {
        q.prepare(QStringLiteral(
            "SELECT ((SELECT COALESCE(SUM(actual_seconds), 0) FROM focus_sessions WHERE mode = 'focus' AND local_date >= ? AND local_date <= ?) + "
            "(SELECT COALESCE(SUM(actual_seconds), 0) FROM study_sessions WHERE local_date >= ? AND local_date <= ?)) / 3600.0"));
        q.addBindValue(startStr);
        q.addBindValue(endStr);
        q.addBindValue(startStr);
        q.addBindValue(endStr);
        if (q.exec() && q.next()) return q.value(0).toDouble();
    } else if (metric == AnalyticsMetric::CompletedSessions) {
        q.prepare(QStringLiteral(
            "SELECT (SELECT COUNT(*) FROM focus_sessions WHERE mode = 'focus' AND local_date >= ? AND local_date <= ?) + "
            "(SELECT COUNT(*) FROM study_sessions WHERE local_date >= ? AND local_date <= ?)"));
        q.addBindValue(startStr);
        q.addBindValue(endStr);
        q.addBindValue(startStr);
        q.addBindValue(endStr);
        if (q.exec() && q.next()) return q.value(0).toDouble();
    } else if (metric == AnalyticsMetric::TasksCompleted) {
        q.exec(QStringLiteral("SELECT completed_at FROM tasks WHERE status = 'completed' AND completed_at IS NOT NULL"));
        int cnt = 0;
        while (q.next()) {
            const QString ld = timeutil::localDateFromUtcIso(q.value(0).toString());
            if (ld >= startStr && ld <= endStr) ++cnt;
        }
        return cnt;
    } else if (metric == AnalyticsMetric::CommitmentCompletionPct) {
        q.prepare(QStringLiteral(
            "SELECT COUNT(*), COALESCE(SUM(CASE WHEN status='completed' THEN 1 ELSE 0 END), 0) "
            "FROM daily_commitments WHERE local_date >= ? AND local_date <= ? AND confirmed_at IS NOT NULL AND confirmed_at != ''"));
        q.addBindValue(startStr);
        q.addBindValue(endStr);
        if (q.exec() && q.next() && q.value(0).toInt() > 0) {
            return (q.value(1).toDouble() * 100.0) / q.value(0).toDouble();
        }
    }
    return 0.0;
}

AnalyticsSummary AnalyticsEngine::buildSummary(AnalyticsRange range) const {
    AnalyticsSummary s;
    const QString startStr = rangeStartDate(range).toString(Qt::ISODate);
    const QString endStr = QDate::currentDate().toString(Qt::ISODate);

    QSqlQuery q(m_db.database());

    q.prepare(QStringLiteral("SELECT COALESCE(SUM(actual_seconds), 0), COUNT(*) FROM focus_sessions WHERE mode = 'focus' AND local_date >= ? AND local_date <= ?"));
    q.addBindValue(startStr);
    q.addBindValue(endStr);
    qint64 focusSec = 0;
    if (q.exec() && q.next()) {
        focusSec = q.value(0).toLongLong();
        s.pomodoroSessions = q.value(1).toInt();
    }

    q.prepare(QStringLiteral("SELECT COALESCE(SUM(actual_seconds), 0), COUNT(*) FROM study_sessions WHERE local_date >= ? AND local_date <= ?"));
    q.addBindValue(startStr);
    q.addBindValue(endStr);
    qint64 studySec = 0;
    if (q.exec() && q.next()) {
        studySec = q.value(0).toLongLong();
        s.stopwatchSessions = q.value(1).toInt();
    }

    s.totalFocusedSeconds = focusSec + studySec;
    const int totalSessions = s.pomodoroSessions + s.stopwatchSessions;
    s.averageSessionMinutes = totalSessions > 0 ? (static_cast<double>(s.totalFocusedSeconds) / 60.0) / totalSessions : 0.0;

    q.exec(QStringLiteral("SELECT completed_at FROM tasks WHERE status = 'completed' AND completed_at IS NOT NULL"));
    while (q.next()) {
        const QString ld = timeutil::localDateFromUtcIso(q.value(0).toString());
        if (ld >= startStr && ld <= endStr) {
            ++s.tasksCompleted;
        }
    }

    q.prepare(QStringLiteral("SELECT COUNT(*) FROM distractions WHERE local_date >= ? AND local_date <= ?"));
    q.addBindValue(startStr);
    q.addBindValue(endStr);
    if (q.exec() && q.next()) s.distractionEntries = q.value(0).toInt();

    q.prepare(QStringLiteral(
        "SELECT COUNT(*), COALESCE(SUM(CASE WHEN status = 'completed' THEN 1 ELSE 0 END), 0) "
        "FROM daily_commitments WHERE local_date >= ? AND local_date <= ? AND confirmed_at IS NOT NULL AND confirmed_at != ''"));
    q.addBindValue(startStr);
    q.addBindValue(endStr);
    if (q.exec() && q.next() && q.value(0).toInt() > 0) {
        s.commitmentCompletionRate = (q.value(1).toDouble() * 100.0) / q.value(0).toDouble();
    }

    q.prepare(QStringLiteral("SELECT COALESCE(SUM(amount), 0) FROM points_transactions WHERE tx_type = 'earn' AND local_date >= ? AND local_date <= ?"));
    q.addBindValue(startStr);
    q.addBindValue(endStr);
    if (q.exec() && q.next()) s.mpEarned = q.value(0).toInt();

    q.exec(QStringLiteral("SELECT amount, created_at FROM xp_transactions"));
    while (q.next()) {
        const QString ld = timeutil::localDateFromUtcIso(q.value(1).toString());
        if (ld >= startStr && ld <= endStr) {
            s.xpEarned += q.value(0).toInt();
        }
    }

    int cur = 0;
    const QDate today = QDate::currentDate();
    QDate cursor = today;
    const auto todayRec = m_gamRepo.getStreakRecord(today.toString(Qt::ISODate));
    if (!todayRec || !todayRec->qualified) {
        cursor = today.addDays(-1);
    }
    for (int i = 0; i < 730; ++i) {
        const QString cStr = cursor.toString(Qt::ISODate);
        const auto rec = m_gamRepo.getStreakRecord(cStr);
        const auto rest = m_gamRepo.getRestDay(cStr);
        if (rec && rec->qualified) ++cur;
        else if ((rec && (rec->isRestDay || rec->isEmergencyPause)) || rest.has_value()) {}
        else break;
        cursor = cursor.addDays(-1);
    }
    s.currentStreak = cur;
    s.longestStreak = qMax(cur, m_gamRepo.longestHistoricalStreak());
    return s;
}

QList<AnalyticsPoint> AnalyticsEngine::buildSeries(AnalyticsRange range, AnalyticsMetric metric) const {
    QList<AnalyticsPoint> points;
    const QDate today = QDate::currentDate();

    if (range == AnalyticsRange::Day) {
        const QString todayStr = today.toString(Qt::ISODate);
        const QString labels[6] = {"00-04", "04-08", "08-12", "12-16", "16-20", "20-24"};
        double buckets[6] = {0, 0, 0, 0, 0, 0};

        QSqlQuery q(m_db.database());
        if (metric == AnalyticsMetric::HoursStudied || metric == AnalyticsMetric::CompletedSessions) {
            q.prepare(QStringLiteral("SELECT actual_seconds, ended_at FROM focus_sessions WHERE mode = 'focus' AND local_date = ?"));
            q.addBindValue(todayStr);
            if (q.exec()) {
                while (q.next()) {
                    const int hr = timeutil::fromUtcIso(q.value(1).toString()).toLocalTime().time().hour();
                    const int b = qBound(0, hr / 4, 5);
                    buckets[b] += (metric == AnalyticsMetric::HoursStudied) ? (q.value(0).toDouble() / 3600.0) : 1.0;
                }
            }
            q.prepare(QStringLiteral("SELECT actual_seconds, ended_at FROM study_sessions WHERE local_date = ?"));
            q.addBindValue(todayStr);
            if (q.exec()) {
                while (q.next()) {
                    const int hr = timeutil::fromUtcIso(q.value(1).toString()).toLocalTime().time().hour();
                    const int b = qBound(0, hr / 4, 5);
                    buckets[b] += (metric == AnalyticsMetric::HoursStudied) ? (q.value(0).toDouble() / 3600.0) : 1.0;
                }
            }
        } else if (metric == AnalyticsMetric::TasksCompleted) {
            q.exec(QStringLiteral("SELECT completed_at FROM tasks WHERE status = 'completed' AND completed_at IS NOT NULL"));
            while (q.next()) {
                const QDateTime localDt = timeutil::fromUtcIso(q.value(0).toString()).toLocalTime();
                if (localDt.date().toString(Qt::ISODate) == todayStr) {
                    const int b = qBound(0, localDt.time().hour() / 4, 5);
                    buckets[b] += 1.0;
                }
            }
        } else if (metric == AnalyticsMetric::CommitmentCompletionPct) {
            q.prepare(QStringLiteral(
                "SELECT status, completed_at FROM daily_commitments "
                "WHERE local_date = ? AND confirmed_at IS NOT NULL AND confirmed_at != ''"));
            q.addBindValue(todayStr);
            int totalConfirmed = 0;
            int completedByBucket[6] = {0, 0, 0, 0, 0, 0};
            const int curBucket = qBound(0, QTime::currentTime().hour() / 4, 5);
            if (q.exec()) {
                while (q.next()) {
                    ++totalConfirmed;
                    if (q.value(0).toString() == QLatin1String("completed")) {
                        const QString compIso = q.value(1).toString();
                        int b = curBucket;
                        if (!compIso.isEmpty()) {
                            const QDateTime cDt = timeutil::fromUtcIso(compIso).toLocalTime();
                            if (cDt.isValid() && cDt.date().toString(Qt::ISODate) == todayStr) {
                                b = qBound(0, cDt.time().hour() / 4, 5);
                            } else if (cDt.isValid() && cDt.date().toString(Qt::ISODate) < todayStr) {
                                b = 0;
                            }
                        }
                        for (int k = b; k < 6; ++k) ++completedByBucket[k];
                    }
                }
            }
            if (totalConfirmed > 0) {
                for (int k = 0; k <= curBucket; ++k) {
                    buckets[k] = (static_cast<double>(completedByBucket[k]) * 100.0) / static_cast<double>(totalConfirmed);
                }
            }
        }

        for (int i = 0; i < 6; ++i) {
            AnalyticsPoint p;
            p.label = labels[i];
            p.dateKey = todayStr;
            p.value = buckets[i];
            p.tooltipDetail = QStringLiteral("%1 (%2)").arg(labels[i], todayStr);
            points.append(p);
        }
        return points;
    }

    if (range == AnalyticsRange::Week || range == AnalyticsRange::Month) {
        const int numDays = (range == AnalyticsRange::Week) ? 7 : 30;
        const QDate start = today.addDays(-(numDays - 1));
        for (int i = 0; i < numDays; ++i) {
            const QDate d = start.addDays(i);
            const QString dStr = d.toString(Qt::ISODate);
            AnalyticsPoint p;
            p.label = (numDays <= 7) ? d.toString(QStringLiteral("ddd")) : d.toString(QStringLiteral("MM/dd"));
            p.dateKey = dStr;
            p.value = queryMetricForDateRange(dStr, dStr, metric);
            p.tooltipDetail = d.toString(QStringLiteral("yyyy-MM-dd"));
            points.append(p);
        }
        return points;
    }

    if (range == AnalyticsRange::Year) {
        // Last 12 local calendar months
        const QDate firstMonth(today.year(), today.month(), 1);
        const QDate startMonth = firstMonth.addMonths(-11);
        for (int i = 0; i < 12; ++i) {
            const QDate mStart = startMonth.addMonths(i);
            const QDate mEnd = QDate(mStart.year(), mStart.month(), mStart.daysInMonth());
            AnalyticsPoint p;
            p.label = mStart.toString(QStringLiteral("MMM"));
            p.dateKey = mStart.toString(QStringLiteral("yyyy-MM"));
            p.value = queryMetricForDateRange(mStart.toString(Qt::ISODate), mEnd.toString(Qt::ISODate), metric);
            p.tooltipDetail = mStart.toString(QStringLiteral("MMM yyyy"));
            points.append(p);
        }
        return points;
    }

    // AnalyticsRange::Lifetime — Cumulative total curve over recorded history
    const QDate firstDate = earliestActivityDate();
    const QDate firstMonth(firstDate.year(), firstDate.month(), 1);
    const QDate curMonth(today.year(), today.month(), 1);
    const int monthsSpan = (curMonth.year() - firstMonth.year()) * 12 + (curMonth.month() - firstMonth.month()) + 1;
    const bool useYearlyBuckets = (monthsSpan > 36);
    const bool isCumulativeMetric = (metric != AnalyticsMetric::CommitmentCompletionPct);

    double runningTotal = 0.0;
    if (useYearlyBuckets) {
        for (int y = firstDate.year(); y <= today.year(); ++y) {
            const QString sStr = QDate(y, 1, 1).toString(Qt::ISODate);
            const QString eStr = QDate(y, 12, 31).toString(Qt::ISODate);
            const double val = queryMetricForDateRange(sStr, eStr, metric);
            if (isCumulativeMetric) runningTotal += val;
            AnalyticsPoint p;
            p.label = QString::number(y);
            p.dateKey = p.label;
            p.value = isCumulativeMetric ? runningTotal : val;
            p.tooltipDetail = isCumulativeMetric
                ? QStringLiteral("Lifetime Total (%1)").arg(y)
                : QStringLiteral("%1").arg(y);
            points.append(p);
        }
    } else {
        for (int i = 0; i < monthsSpan; ++i) {
            const QDate mStart = firstMonth.addMonths(i);
            const QDate mEnd = QDate(mStart.year(), mStart.month(), mStart.daysInMonth());
            const double val = queryMetricForDateRange(mStart.toString(Qt::ISODate), mEnd.toString(Qt::ISODate), metric);
            if (isCumulativeMetric) runningTotal += val;
            AnalyticsPoint p;
            p.label = mStart.toString(QStringLiteral("MMM yy"));
            p.dateKey = mStart.toString(QStringLiteral("yyyy-MM"));
            p.value = isCumulativeMetric ? runningTotal : val;
            p.tooltipDetail = isCumulativeMetric
                ? QStringLiteral("Lifetime Total (%1)").arg(mStart.toString(QStringLiteral("MMM yyyy")))
                : mStart.toString(QStringLiteral("MMM yyyy"));
            points.append(p);
        }
    }

    // Ensure at least 2 points when all lifetime data lies in a single month so the curve renders smoothly
    if (points.size() == 1 && points.first().value > 0.0) {
        AnalyticsPoint baseline;
        baseline.label = QStringLiteral("Start");
        baseline.dateKey = points.first().dateKey;
        baseline.value = 0.0;
        baseline.tooltipDetail = QStringLiteral("Lifetime Start");
        points.prepend(baseline);
    }

    return points;
}

QList<StreakDayRecord> AnalyticsEngine::buildStreakCalendar(int days) const {
    QList<StreakDayRecord> out;
    const QDate start = QDate::currentDate().addDays(-(days - 1));
    for (int i = 0; i < days; ++i) {
        const QString dStr = start.addDays(i).toString(Qt::ISODate);
        auto rec = m_gamRepo.getStreakRecord(dStr);
        auto rest = m_gamRepo.getRestDay(dStr);
        if (rec) {
            if (rest) {
                rec->isRestDay = (rest->kind == QLatin1String("rest_day"));
                rec->isEmergencyPause = (rest->kind == QLatin1String("emergency_pause"));
            }
            out.append(*rec);
        } else {
            StreakDayRecord empty;
            empty.localDate = dStr;
            if (rest) {
                empty.isRestDay = (rest->kind == QLatin1String("rest_day"));
                empty.isEmergencyPause = (rest->kind == QLatin1String("emergency_pause"));
            }
            out.append(empty);
        }
    }
    return out;
}

} // namespace momentum
