#include "ReminderEngine.h"

#include <QRandomGenerator>
#include <QTime>

namespace momentum {

ReminderEngine::ReminderEngine(NorthStarRepository& repo, QObject* parent)
    : QObject(parent), m_repo(repo) {}

bool ReminderEngine::isWithinQuietHours(int currentHourLocal) const {
    const int startH = m_repo.getIntSetting(QStringLiteral("reminders.quiet_start_hour"), 23);
    const int endH = m_repo.getIntSetting(QStringLiteral("reminders.quiet_end_hour"), 6);
    if (startH == endH) return false;
    int h = (currentHourLocal >= 0 && currentHourLocal <= 23) ? currentHourLocal : QTime::currentTime().hour();
    if (startH < endH) {
        return h >= startH && h < endH;
    }
    return h >= startH || h < endH;
}

QString ReminderEngine::primaryNorthStarAnchor() const {
    const auto qs = m_repo.listNorthStarQuestions();
    for (const auto& q : qs) {
        if (!q.answerText.trimmed().isEmpty()) {
            return q.answerText.trimmed();
        }
    }
    return QStringLiteral("Build trust through action. Consistency over perfection.");
}

QString ReminderEngine::defaultMilestoneMessage(int minutes) const {
    switch (minutes) {
    case 30:  return QStringLiteral("You chose to stay with the work instead of escaping into distractions.");
    case 60:  return QStringLiteral("You're keeping a promise you made to yourself.");
    case 90:  return QStringLiteral("Your future engineering skills are being built through today's practice.");
    case 120: return QStringLiteral("You don't need to know everything today. You need to understand something more than yesterday.");
    case 180: return QStringLiteral("Your technical depth is built through thousands of focused minutes like these.");
    case 240: return QStringLiteral("Four hours of deep, honest work. Rest well and protect your sustainability.");
    default:  return QStringLiteral("Every focused minute strengthens self-trust.");
    }
}

QString ReminderEngine::selectMessage(ReminderTrigger trigger, int milestoneMinutes, bool isDeepWork, const QString& preferredCategory) const {
    if (!m_repo.getBoolSetting(QStringLiteral("reminders.enabled"), true)) {
        return QString();
    }
    if (isDeepWork && m_repo.getBoolSetting(QStringLiteral("reminders.mute_deep_work"), false)) {
        return QString();
    }
    if (isWithinQuietHours()) {
        return QString();
    }

    const bool builtinEnabled = m_repo.getBoolSetting(QStringLiteral("reminders.builtin_enabled"), true);
    const auto all = m_repo.listReminders(true);

    QString targetCategory = preferredCategory;
    if (targetCategory.isEmpty()) {
        if (trigger == ReminderTrigger::AbandonedReturn || trigger == ReminderTrigger::ComebackUnlocked) {
            targetCategory = QStringLiteral("Recovery after setbacks");
        } else if (trigger == ReminderTrigger::SessionStart) {
            targetCategory = QStringLiteral("Overcoming procrastination");
        }
    }

    // Priority 1: User-authored personal reminders matching category (or any personal reminder)
    QList<PersonalReminder> personalMatches;
    QList<PersonalReminder> personalAny;
    QList<PersonalReminder> builtinMatches;
    QList<PersonalReminder> builtinAny;

    for (const auto& r : all) {
        if (!r.isBuiltin) {
            personalAny.append(r);
            if (!targetCategory.isEmpty() && r.category == targetCategory) {
                personalMatches.append(r);
            }
        } else if (builtinEnabled) {
            builtinAny.append(r);
            if (!targetCategory.isEmpty() && r.category == targetCategory) {
                builtinMatches.append(r);
            }
        }
    }

    auto pickRandom = [](const QList<PersonalReminder>& list) -> QString {
        if (list.isEmpty()) return QString();
        int idx = static_cast<int>(QRandomGenerator::global()->bounded(list.size()));
        return list.at(idx).message;
    };

    if (!personalMatches.isEmpty()) return pickRandom(personalMatches);
    if (!personalAny.isEmpty()) return pickRandom(personalAny);

    if (trigger == ReminderTrigger::StudyMilestone && milestoneMinutes > 0) {
        return defaultMilestoneMessage(milestoneMinutes);
    }

    if (!builtinMatches.isEmpty()) return pickRandom(builtinMatches);
    if (!builtinAny.isEmpty()) return pickRandom(builtinAny);

    return QStringLiteral("You don't need to be perfect. You need to keep showing up.");
}

} // namespace momentum
