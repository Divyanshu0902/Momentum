#include "NorthStarRepository.h"
#include "../utils/TimeUtils.h"

#include <QSqlQuery>

namespace momentum {

NorthStarRepository::NorthStarRepository(DatabaseManager& db) : m_db(db) {}

QList<NorthStarQuestion> NorthStarRepository::listNorthStarQuestions() const {
    QList<NorthStarQuestion> list;
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral("SELECT question_key, question_text, answer_text, sort_order, updated_at FROM north_star_responses ORDER BY sort_order ASC"));
    while (q.next()) {
        NorthStarQuestion item;
        item.questionKey = q.value(0).toString();
        item.questionText = q.value(1).toString();
        item.answerText = q.value(2).toString();
        item.sortOrder = q.value(3).toInt();
        item.updatedAtUtc = q.value(4).toString();
        list.append(item);
    }
    return list;
}

bool NorthStarRepository::saveNorthStarAnswer(const QString& key, const QString& answerText) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("UPDATE north_star_responses SET answer_text = ?, updated_at = ? WHERE question_key = ?"));
    q.addBindValue(dbText(answerText));
    q.addBindValue(timeutil::nowUtcIso());
    q.addBindValue(key);
    return q.exec() && q.numRowsAffected() > 0;
}

QList<PersonalReminder> NorthStarRepository::listReminders(bool enabledOnly) const {
    QList<PersonalReminder> list;
    QSqlQuery q(m_db.database());
    QString sql = QStringLiteral("SELECT id, category, message, is_builtin, is_enabled, created_at FROM personal_reminders ");
    if (enabledOnly) sql += QStringLiteral("WHERE is_enabled = 1 ");
    sql += QStringLiteral("ORDER BY is_builtin ASC, id DESC");
    if (q.exec(sql)) {
        while (q.next()) {
            PersonalReminder r;
            r.id = q.value(0).toLongLong();
            r.category = q.value(1).toString();
            r.message = q.value(2).toString();
            r.isBuiltin = q.value(3).toInt() != 0;
            r.isEnabled = q.value(4).toInt() != 0;
            r.createdAtUtc = q.value(5).toString();
            list.append(r);
        }
    }
    return list;
}

qint64 NorthStarRepository::createReminder(const QString& category, const QString& message) {
    if (message.trimmed().isEmpty()) return 0;
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("INSERT INTO personal_reminders (category, message, is_builtin, is_enabled, created_at) VALUES (?, ?, 0, 1, ?)"));
    q.addBindValue(dbText(category));
    q.addBindValue(dbText(message.trimmed()));
    q.addBindValue(timeutil::nowUtcIso());
    if (!q.exec()) return 0;
    return q.lastInsertId().toLongLong();
}

bool NorthStarRepository::updateReminder(qint64 id, const QString& category, const QString& message, bool enabled) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("UPDATE personal_reminders SET category = ?, message = ?, is_enabled = ? WHERE id = ?"));
    q.addBindValue(dbText(category));
    q.addBindValue(dbText(message.trimmed()));
    q.addBindValue(enabled ? 1 : 0);
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

bool NorthStarRepository::deleteReminder(qint64 id) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("DELETE FROM personal_reminders WHERE id = ?"));
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

QList<NegativeThoughtReframe> NorthStarRepository::listNegativeThoughts() const {
    QList<NegativeThoughtReframe> list;
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral("SELECT id, negative_thought, constructive_alternative, is_builtin, created_at FROM negative_thoughts ORDER BY is_builtin ASC, id DESC"));
    while (q.next()) {
        NegativeThoughtReframe n;
        n.id = q.value(0).toLongLong();
        n.negativeThought = q.value(1).toString();
        n.constructiveAlternative = q.value(2).toString();
        n.isBuiltin = q.value(3).toInt() != 0;
        n.createdAtUtc = q.value(4).toString();
        list.append(n);
    }
    return list;
}

qint64 NorthStarRepository::createNegativeThought(const QString& neg, const QString& alt) {
    if (neg.trimmed().isEmpty() || alt.trimmed().isEmpty()) return 0;
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("INSERT INTO negative_thoughts (negative_thought, constructive_alternative, is_builtin, created_at) VALUES (?, ?, 0, ?)"));
    q.addBindValue(neg.trimmed());
    q.addBindValue(alt.trimmed());
    q.addBindValue(timeutil::nowUtcIso());
    if (!q.exec()) return 0;
    return q.lastInsertId().toLongLong();
}

bool NorthStarRepository::updateNegativeThought(qint64 id, const QString& neg, const QString& alt) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("UPDATE negative_thoughts SET negative_thought = ?, constructive_alternative = ? WHERE id = ?"));
    q.addBindValue(neg.trimmed());
    q.addBindValue(alt.trimmed());
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

bool NorthStarRepository::deleteNegativeThought(qint64 id) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("DELETE FROM negative_thoughts WHERE id = ?"));
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

QString NorthStarRepository::getSetting(const QString& key, const QString& defaultVal) const {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("SELECT value FROM application_settings WHERE key = ?"));
    q.addBindValue(key);
    if (q.exec() && q.next()) {
        return q.value(0).toString();
    }
    return defaultVal;
}

int NorthStarRepository::getIntSetting(const QString& key, int defaultVal) const {
    bool ok = false;
    int val = getSetting(key).toInt(&ok);
    return ok ? val : defaultVal;
}

bool NorthStarRepository::getBoolSetting(const QString& key, bool defaultVal) const {
    const QString s = getSetting(key);
    if (s.isEmpty()) return defaultVal;
    return s == QLatin1String("1") || s.compare(QLatin1String("true"), Qt::CaseInsensitive) == 0;
}

bool NorthStarRepository::setSetting(const QString& key, const QString& value) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("INSERT OR REPLACE INTO application_settings (key, value, updated_at) VALUES (?, ?, ?)"));
    q.addBindValue(key);
    q.addBindValue(dbText(value));
    q.addBindValue(timeutil::nowUtcIso());
    return q.exec();
}

QMap<QString, QString> NorthStarRepository::allSettings() const {
    QMap<QString, QString> map;
    QSqlQuery q(m_db.database());
    q.exec(QStringLiteral("SELECT key, value FROM application_settings"));
    while (q.next()) {
        map.insert(q.value(0).toString(), q.value(1).toString());
    }
    return map;
}

} // namespace momentum
