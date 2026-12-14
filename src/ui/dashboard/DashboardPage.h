#pragma once

#include "../../core/ApplicationController.h"

#include <QWidget>

class QComboBox;
class QFrame;
class QLabel;
class QProgressBar;
class QPropertyAnimation;
class QPushButton;
class QVBoxLayout;

namespace momentum {

class CircularTimerWidget;

class DashboardPage : public QWidget {
    Q_OBJECT
public:
    explicit DashboardPage(ApplicationController& app, QWidget* parent = nullptr);

    void refresh();

signals:
    void navigateRequested(const QString& destination);
    void openNorthStarRequested();
    void openDistractionDialogRequested();
    void toggleFloatingWidgetRequested();

private slots:
    void updateLiveTimer();
    void onQuickNewTask();
    void onQuickAddCommitment();
    void rotateReminder();

private:
    QString computeGreeting() const;
    QString computeContextualSubtitle() const;

    ApplicationController& m_app;

    // Header greeting
    QLabel* m_greetingLabel = nullptr;
    QLabel* m_dateLabel = nullptr;
    QLabel* m_contextSubtitle = nullptr;

    // Hero focus session card
    CircularTimerWidget* m_heroDial = nullptr;
    QPushButton* m_pomoPill = nullptr;
    QPushButton* m_swPill = nullptr;
    QComboBox* m_taskCombo = nullptr;
    QPushButton* m_primaryCtaBtn = nullptr;
    QPushButton* m_secondaryCtaBtn = nullptr;
    QPushButton* m_distractBtn = nullptr;
    QFrame* m_swStudyChip = nullptr;
    QLabel* m_swStudyClock = nullptr;
    QFrame* m_swBreakChip = nullptr;
    QLabel* m_swBreakClock = nullptr;
    QFrame* m_completionBanner = nullptr;
    QLabel* m_completionBannerLabel = nullptr;
    bool m_showCompletionBanner = false;
    QString m_lastCompletionText;

    // Priorities card
    QLabel* m_commitHeaderMeta = nullptr;
    QPushButton* m_confirmContractBtn = nullptr;
    QPushButton* m_dailyReviewBtn = nullptr;
    QVBoxLayout* m_commitmentsLayout = nullptr;

    // Secondary column (35%)
    QLabel* m_studyTotalLabel = nullptr;
    QLabel* m_studyGoalLabel = nullptr;
    QProgressBar* m_studyGoalBar = nullptr;
    QPropertyAnimation* m_studyBarAnim = nullptr;
    QLabel* m_studyMetaLabel = nullptr;

    QLabel* m_streakValueLabel = nullptr;
    QLabel* m_streakMetaLabel = nullptr;
    QLabel* m_qualCommitLabel = nullptr;
    QLabel* m_qualStudyLabel = nullptr;
    QLabel* m_qualReviewLabel = nullptr;
    QLabel* m_levelMpFooter = nullptr;

    QLabel* m_northStarGoalLabel = nullptr;
    QLabel* m_rotatingReminderLabel = nullptr;
    QString m_currentReminderText;

    QLabel* m_questTitleLabel = nullptr;
    QLabel* m_questMetaLabel = nullptr;
    QProgressBar* m_questBar = nullptr;
};

} // namespace momentum
