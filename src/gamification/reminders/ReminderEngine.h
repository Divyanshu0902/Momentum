#pragma once

#include "../../models/DomainModels.h"
#include "../../repositories/NorthStarRepository.h"

#include <QObject>

namespace momentum {

enum class ReminderTrigger {
    SessionStart,
    StudyMilestone,
    AbandonedReturn,
    DailyReview,
    WeeklyReview,
    ComebackUnlocked
};

class ReminderEngine : public QObject {
    Q_OBJECT
public:
    explicit ReminderEngine(NorthStarRepository& repo, QObject* parent = nullptr);

    QString selectMessage(ReminderTrigger trigger, int milestoneMinutes = 0, bool isDeepWork = false, const QString& preferredCategory = QString()) const;
    QString primaryNorthStarAnchor() const;
    bool isWithinQuietHours(int currentHourLocal = -1) const;

private:
    QString defaultMilestoneMessage(int minutes) const;
    NorthStarRepository& m_repo;
};

} // namespace momentum
