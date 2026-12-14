#pragma once

#include "../../database/DatabaseManager.h"
#include "../../models/DomainModels.h"
#include "../../repositories/GamificationRepository.h"
#include "../../repositories/ProgressionRepository.h"

#include <QObject>

namespace momentum {

class PersonalRecordService : public QObject {
    Q_OBJECT
public:
    PersonalRecordService(DatabaseManager& db,
                          ProgressionRepository& progression,
                          GamificationRepository& gamRepo,
                          QObject* parent = nullptr);

    QList<PersonalRecord> evaluateAllRecords();
    QList<PersonalRecord> listRecords() const;

signals:
    void newPersonalRecord(const PersonalRecord& record);

private:
    void evaluateHigherRecord(const QString& key, double value, const QString& dateStr);

    DatabaseManager& m_db;
    ProgressionRepository& m_progression;
    GamificationRepository& m_gamRepo;
};

} // namespace momentum
