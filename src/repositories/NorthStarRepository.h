#pragma once

#include "../database/DatabaseManager.h"
#include "../models/DomainModels.h"

#include <QList>
#include <QMap>

namespace momentum {

class NorthStarRepository {
public:
    explicit NorthStarRepository(DatabaseManager& db);

    // North Star 7 questions
    QList<NorthStarQuestion> listNorthStarQuestions() const;
    bool saveNorthStarAnswer(const QString& key, const QString& answerText);

    // Personal & built-in reminders
    QList<PersonalReminder> listReminders(bool enabledOnly = false) const;
    qint64 createReminder(const QString& category, const QString& message);
    bool updateReminder(qint64 id, const QString& category, const QString& message, bool enabled);
    bool deleteReminder(qint64 id);

    // Negative thought -> constructive alternative
    QList<NegativeThoughtReframe> listNegativeThoughts() const;
    qint64 createNegativeThought(const QString& neg, const QString& alt);
    bool updateNegativeThought(qint64 id, const QString& neg, const QString& alt);
    bool deleteNegativeThought(qint64 id);

    // Application Settings
    QString getSetting(const QString& key, const QString& defaultVal = QString()) const;
    int getIntSetting(const QString& key, int defaultVal = 0) const;
    bool getBoolSetting(const QString& key, bool defaultVal = false) const;
    bool setSetting(const QString& key, const QString& value);
    QMap<QString, QString> allSettings() const;

private:
    DatabaseManager& m_db;
};

} // namespace momentum
