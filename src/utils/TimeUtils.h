#pragma once

#include <QDate>
#include <QDateTime>
#include <QString>
#include <QTimeZone>
#include <QUuid>

namespace momentum::timeutil {

inline QString nowUtcIso() {
    return QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
}

inline QDateTime fromUtcIso(const QString& iso) {
    if (iso.isEmpty()) return {};
    QDateTime dt = QDateTime::fromString(iso, Qt::ISODateWithMs);
    if (!dt.isValid()) {
        dt = QDateTime::fromString(iso, Qt::ISODate);
    }
    dt.setTimeZone(QTimeZone::utc());
    return dt;
}

inline QString utcIsoToLocalDisplay(const QString& iso, const QString& fmt = QStringLiteral("yyyy-MM-dd hh:mm AP")) {
    QDateTime dt = fromUtcIso(iso);
    if (!dt.isValid()) return QString();
    return dt.toLocalTime().toString(fmt);
}

inline QString todayLocalDateStr() {
    return QDate::currentDate().toString(Qt::ISODate);
}

inline QString localDateFromUtcIso(const QString& iso) {
    QDateTime dt = fromUtcIso(iso);
    if (!dt.isValid()) return todayLocalDateStr();
    return dt.toLocalTime().date().toString(Qt::ISODate);
}

inline QString weekStartLocalDateStr(const QDate& date = QDate::currentDate()) {
    int dow = date.dayOfWeek(); // 1 = Monday .. 7 = Sunday
    QDate monday = date.addDays(-(dow - 1));
    return monday.toString(Qt::ISODate);
}

inline QString formatSecondsClock(qint64 totalSeconds) {
    if (totalSeconds < 0) totalSeconds = 0;
    qint64 hrs = totalSeconds / 3600;
    qint64 mins = (totalSeconds % 3600) / 60;
    qint64 secs = totalSeconds % 60;
    if (hrs > 0) {
        return QStringLiteral("%1:%2:%3")
            .arg(hrs, 2, 10, QLatin1Char('0'))
            .arg(mins, 2, 10, QLatin1Char('0'))
            .arg(secs, 2, 10, QLatin1Char('0'));
    }
    return QStringLiteral("%1:%2")
        .arg(mins, 2, 10, QLatin1Char('0'))
        .arg(secs, 2, 10, QLatin1Char('0'));
}

inline QString formatDurationHuman(qint64 totalSeconds) {
    if (totalSeconds < 60) {
        return QStringLiteral("%1s").arg(totalSeconds);
    }
    qint64 totalMinutes = totalSeconds / 60;
    qint64 hrs = totalMinutes / 60;
    qint64 mins = totalMinutes % 60;
    if (hrs > 0) {
        return QStringLiteral("%1h %2m").arg(hrs).arg(mins);
    }
    return QStringLiteral("%1m").arg(mins);
}

inline QString generateUuid() {
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

} // namespace momentum::timeutil
