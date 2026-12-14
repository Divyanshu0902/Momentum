#include "DashboardPage.h"
#include "../components/CircularTimerWidget.h"
#include "../../core/Theme.h"
#include "../../utils/TimeUtils.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProgressBar>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QStyle>
#include <QTime>
#include <QVBoxLayout>

namespace momentum {

DashboardPage::DashboardPage(ApplicationController& app, QWidget* parent)
    : QWidget(parent), m_app(app) {
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto* canvas = new QWidget();
    auto* root = new QGridLayout(canvas);
    root->setContentsMargins(12, 8, 12, 16);
    root->setHorizontalSpacing(20);
    root->setVerticalSpacing(0);
    root->setColumnStretch(0, 13); // ~65%
    root->setColumnStretch(1, 7);  // ~35%

    // =========================================================================
    // MAIN COLUMN (~65%)
    // =========================================================================
    auto* mainCol = new QVBoxLayout();
    mainCol->setSpacing(16);

    // 1. Contextual Greeting & Daily Heading
    auto* greetBox = new QVBoxLayout();
    greetBox->setSpacing(4);

    auto* greetTop = new QHBoxLayout();
    m_greetingLabel = new QLabel();
    m_greetingLabel->setObjectName(QStringLiteral("HeroTitle"));
    m_dateLabel = new QLabel();
    m_dateLabel->setObjectName(QStringLiteral("SecondaryText"));
    greetTop->addWidget(m_greetingLabel);
    greetTop->addStretch();
    greetTop->addWidget(m_dateLabel, 0, Qt::AlignVCenter);

    m_contextSubtitle = new QLabel();
    m_contextSubtitle->setObjectName(QStringLiteral("SecondaryText"));
    m_contextSubtitle->setWordWrap(true);

    greetBox->addLayout(greetTop);
    greetBox->addWidget(m_contextSubtitle);
    mainCol->addLayout(greetBox);

    // 2. Hero Focus Session Card (Visual Center)
    auto* heroCard = new QFrame();
    heroCard->setObjectName(QStringLiteral("HeroCard"));
    auto* heroLay = new QHBoxLayout(heroCard);
    heroLay->setContentsMargins(24, 22, 24, 22);
    heroLay->setSpacing(24);

    // Left: Clean Circular Timer Display
    m_heroDial = new CircularTimerWidget();
    m_heroDial->setFixedSize(196, 196);
    heroLay->addWidget(m_heroDial, 0, Qt::AlignVCenter);

    // Right: Focus Controls & Next Task Selection
    auto* heroControls = new QVBoxLayout();
    heroControls->setSpacing(12);

    // Mode Switcher Row
    auto* modeRow = new QHBoxLayout();
    modeRow->setSpacing(6);
    auto* modeContainer = new QFrame();
    modeContainer->setStyleSheet(QStringLiteral("background:#111111; border:1px solid #2A2A2A; border-radius:10px;"));
    auto* mcLay = new QHBoxLayout(modeContainer);
    mcLay->setContentsMargins(3, 3, 3, 3);
    mcLay->setSpacing(2);

    m_pomoPill = new QPushButton(QStringLiteral("Pomodoro"));
    m_pomoPill->setObjectName(QStringLiteral("SegmentPill"));
    m_swPill = new QPushButton(QStringLiteral("Stopwatch"));
    m_swPill->setObjectName(QStringLiteral("SegmentPill"));
    connect(m_pomoPill, &QPushButton::clicked, this, [this]() {
        m_showCompletionBanner = false;
        m_app.timer().setMode(TimerMode::Pomodoro);
    });
    connect(m_swPill, &QPushButton::clicked, this, [this]() {
        m_showCompletionBanner = false;
        m_app.timer().setMode(TimerMode::Stopwatch);
    });
    mcLay->addWidget(m_pomoPill);
    mcLay->addWidget(m_swPill);

    auto* studioLink = new QPushButton(QStringLiteral("Open Focus Studio →"));
    studioLink->setObjectName(QStringLiteral("GhostButton"));
    connect(studioLink, &QPushButton::clicked, this, [this]() {
        emit navigateRequested(QStringLiteral("pomodoro"));
    });

    modeRow->addWidget(modeContainer);
    modeRow->addStretch();
    modeRow->addWidget(studioLink);
    heroControls->addLayout(modeRow);

    // Task Selection Row ("What should I work on?")
    auto* taskTitle = new QLabel(QStringLiteral("FOCUS TARGET"));
    taskTitle->setStyleSheet(QStringLiteral("font-size: 11px; font-weight: 700; letter-spacing: 1px; color: #777777;"));
    heroControls->addWidget(taskTitle);

    auto* taskRow = new QHBoxLayout();
    taskRow->setSpacing(8);
    m_taskCombo = new QComboBox();
    m_taskCombo->setMinimumHeight(36);
    m_taskCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_taskCombo->setMinimumContentsLength(16);
    connect(m_taskCombo, QOverload<int>::of(&QComboBox::activated), this, [this](int idx) {
        m_app.timer().setActiveTask(m_taskCombo->itemData(idx).toLongLong());
    });

    auto* quickTaskBtn = new QPushButton(QStringLiteral("+ Task"));
    quickTaskBtn->setMinimumHeight(36);
    connect(quickTaskBtn, &QPushButton::clicked, this, &DashboardPage::onQuickNewTask);

    taskRow->addWidget(m_taskCombo, 1);
    taskRow->addWidget(quickTaskBtn);
    heroControls->addLayout(taskRow);

    // Restrained Post-Session Completion Banner
    m_completionBanner = new QFrame();
    m_completionBanner->setStyleSheet(QStringLiteral("background:#14221B; border:1px solid #2A5740; border-radius:10px;"));
    auto* cbLay = new QHBoxLayout(m_completionBanner);
    cbLay->setContentsMargins(12, 8, 8, 8);
    m_completionBannerLabel = new QLabel();
    m_completionBannerLabel->setStyleSheet(QStringLiteral("color:#65B98A; font-weight:600; font-size:12.5px;"));
    auto* dismissBannerBtn = new QPushButton(QStringLiteral("Dismiss"));
    dismissBannerBtn->setObjectName(QStringLiteral("GhostButton"));
    connect(dismissBannerBtn, &QPushButton::clicked, this, [this]() {
        m_showCompletionBanner = false;
        m_completionBanner->setVisible(false);
    });
    cbLay->addWidget(m_completionBannerLabel, 1);
    cbLay->addWidget(dismissBannerBtn);
    m_completionBanner->setVisible(false);
    heroControls->addWidget(m_completionBanner);

    // Primary Action Row ("How do I start?")
    auto* actionRow = new QHBoxLayout();
    actionRow->setSpacing(10);

    m_primaryCtaBtn = new QPushButton(QStringLiteral("Start Focus"));
    m_primaryCtaBtn->setObjectName(QStringLiteral("PrimaryButton"));
    m_primaryCtaBtn->setMinimumHeight(40);
    m_primaryCtaBtn->setMinimumWidth(145);
    connect(m_primaryCtaBtn, &QPushButton::clicked, this, [this]() {
        m_showCompletionBanner = false;
        const auto st = m_app.timer().runStatus();
        if (st == TimerRunStatus::Running) m_app.timer().pause();
        else if (st == TimerRunStatus::Paused) m_app.timer().resume();
        else m_app.timer().start();
    });

    m_secondaryCtaBtn = new QPushButton(QStringLiteral("Stop && Save"));
    m_secondaryCtaBtn->setMinimumHeight(40);
    connect(m_secondaryCtaBtn, &QPushButton::clicked, this, [this]() {
        if (m_app.timer().mode() == TimerMode::Stopwatch) {
            m_app.timer().stopStopwatchAndSave();
        } else if (m_app.timer().pomodoroPhase() != PomodoroPhase::Focus) {
            m_app.timer().skipBreak();
        } else {
            if (QMessageBox::question(this, QStringLiteral("End Session Early"),
                QStringLiteral("Save elapsed study time and end this Pomodoro early?")) == QMessageBox::Yes) {
                m_app.timer().terminatePomodoroEarly(true);
            }
        }
    });

    m_distractBtn = new QPushButton(QStringLiteral("Log Distraction"));
    m_distractBtn->setMinimumHeight(40);
    m_distractBtn->setToolTip(QStringLiteral("Capture distraction thought (Ctrl+Shift+D)"));
    connect(m_distractBtn, &QPushButton::clicked, this, &DashboardPage::openDistractionDialogRequested);

    auto makeDualChip = [](const QString& capText, QLabel*& valLabel) -> QFrame* {
        auto* chip = new QFrame();
        chip->setStyleSheet(QStringLiteral("QFrame { background:#181818; border:1px solid #303030; border-radius:8px; }"));
        auto* lay = new QVBoxLayout(chip);
        lay->setContentsMargins(10, 3, 10, 3);
        lay->setSpacing(0);
        auto* cap = new QLabel(capText);
        cap->setAlignment(Qt::AlignCenter);
        cap->setStyleSheet(QStringLiteral("color:#8E8E8E; font-size:9px; font-weight:700; letter-spacing:0.6px; border:none; background:transparent;"));
        valLabel = new QLabel(QStringLiteral("00:00"));
        valLabel->setAlignment(Qt::AlignCenter);
        valLabel->setStyleSheet(QStringLiteral("color:#F4F4F4; font-size:14px; font-weight:700; border:none; background:transparent;"));
        lay->addWidget(cap);
        lay->addWidget(valLabel);
        return chip;
    };

    m_swStudyChip = makeDualChip(QStringLiteral("STUDY"), m_swStudyClock);
    m_swStudyChip->setToolTip(QStringLiteral("Active study timer (runs during study, pauses when you take a break)"));
    m_swStudyChip->setVisible(false);

    m_swBreakChip = makeDualChip(QStringLiteral("BREAK"), m_swBreakClock);
    m_swBreakChip->setToolTip(QStringLiteral("Break timer (runs automatically while paused; stops on Resume)"));
    m_swBreakChip->setVisible(false);

    actionRow->addWidget(m_swStudyChip);
    actionRow->addWidget(m_primaryCtaBtn);
    actionRow->addWidget(m_swBreakChip);
    actionRow->addWidget(m_secondaryCtaBtn);
    actionRow->addWidget(m_distractBtn);
    actionRow->addStretch();
    heroControls->addLayout(actionRow);

    heroLay->addLayout(heroControls, 1);
    mainCol->addWidget(heroCard);

    // 3. Today's Priority Commitments Card (Compact & Context-Aware)
    auto* commitCard = new QFrame();
    commitCard->setObjectName(QStringLiteral("Card"));
    auto* commitLay = new QVBoxLayout(commitCard);
    commitLay->setContentsMargins(20, 16, 20, 16);
    commitLay->setSpacing(10);

    auto* commitHeader = new QHBoxLayout();
    auto* commitTitle = new QLabel(QStringLiteral("Today's Priority Commitments"));
    commitTitle->setObjectName(QStringLiteral("CardTitle"));
    m_commitHeaderMeta = new QLabel();
    m_commitHeaderMeta->setObjectName(QStringLiteral("MutedText"));

    m_confirmContractBtn = new QPushButton(QStringLiteral("Confirm Contract"));
    m_confirmContractBtn->setObjectName(QStringLiteral("GhostButton"));
    connect(m_confirmContractBtn, &QPushButton::clicked, this, [this]() {
        if (m_app.commitments().confirmContractForDate(timeutil::todayLocalDateStr())) {
            m_app.refreshEvaluations();
        }
    });

    m_dailyReviewBtn = new QPushButton(QStringLiteral("Daily Review"));
    m_dailyReviewBtn->setObjectName(QStringLiteral("GhostButton"));
    connect(m_dailyReviewBtn, &QPushButton::clicked, this, [this]() {
        emit navigateRequested(QStringLiteral("boards"));
    });

    auto* addCommitBtn = new QPushButton(QStringLiteral("+ Add"));
    addCommitBtn->setObjectName(QStringLiteral("GhostButton"));
    connect(addCommitBtn, &QPushButton::clicked, this, &DashboardPage::onQuickAddCommitment);

    auto* boardsBtn = new QPushButton(QStringLiteral("Boards →"));
    boardsBtn->setObjectName(QStringLiteral("GhostButton"));
    connect(boardsBtn, &QPushButton::clicked, this, [this]() {
        emit navigateRequested(QStringLiteral("boards"));
    });

    commitHeader->addWidget(commitTitle);
    commitHeader->addSpacing(8);
    commitHeader->addWidget(m_commitHeaderMeta);
    commitHeader->addStretch();
    commitHeader->addWidget(m_confirmContractBtn);
    commitHeader->addWidget(m_dailyReviewBtn);
    commitHeader->addWidget(addCommitBtn);
    commitHeader->addWidget(boardsBtn);
    commitLay->addLayout(commitHeader);

    m_commitmentsLayout = new QVBoxLayout();
    m_commitmentsLayout->setSpacing(6);
    commitLay->addLayout(m_commitmentsLayout);

    mainCol->addWidget(commitCard);
    mainCol->addStretch();

    // =========================================================================
    // SECONDARY COLUMN (~35%)
    // =========================================================================
    auto* sideCol = new QVBoxLayout();
    sideCol->setSpacing(14);

    // 1. Today's Study Progress Card
    auto* studyCard = new QFrame();
    studyCard->setObjectName(QStringLiteral("Card"));
    auto* sl = new QVBoxLayout(studyCard);
    sl->setContentsMargins(18, 16, 18, 16);
    sl->setSpacing(8);

    auto* stHead = new QHBoxLayout();
    auto* stTitle = new QLabel(QStringLiteral("Today's Study"));
    stTitle->setObjectName(QStringLiteral("CardTitle"));
    m_studyGoalLabel = new QLabel();
    m_studyGoalLabel->setObjectName(QStringLiteral("MutedText"));
    stHead->addWidget(stTitle);
    stHead->addStretch();
    stHead->addWidget(m_studyGoalLabel);

    m_studyTotalLabel = new QLabel(QStringLiteral("0m"));
    m_studyTotalLabel->setObjectName(QStringLiteral("MetricValue"));

    m_studyGoalBar = new QProgressBar();
    m_studyGoalBar->setTextVisible(false);
    m_studyGoalBar->setFixedHeight(8);
    m_studyGoalBar->setRange(0, 100);
    m_studyBarAnim = new QPropertyAnimation(m_studyGoalBar, "value", this);
    m_studyBarAnim->setDuration(350);
    m_studyBarAnim->setEasingCurve(QEasingCurve::OutCubic);

    m_studyMetaLabel = new QLabel();
    m_studyMetaLabel->setObjectName(QStringLiteral("SecondaryText"));

    sl->addLayout(stHead);
    sl->addWidget(m_studyTotalLabel);
    sl->addWidget(m_studyGoalBar);
    sl->addWidget(m_studyMetaLabel);
    sideCol->addWidget(studyCard);

    // 2. Compact Streak & Gamification Card
    auto* streakCard = new QFrame();
    streakCard->setObjectName(QStringLiteral("Card"));
    auto* skl = new QVBoxLayout(streakCard);
    skl->setContentsMargins(18, 16, 18, 16);
    skl->setSpacing(8);

    auto* skHead = new QHBoxLayout();
    m_streakValueLabel = new QLabel(QStringLiteral("0d Streak"));
    m_streakValueLabel->setObjectName(QStringLiteral("CardTitle"));
    m_streakMetaLabel = new QLabel();
    m_streakMetaLabel->setObjectName(QStringLiteral("AccentText"));
    skHead->addWidget(m_streakValueLabel);
    skHead->addStretch();
    skHead->addWidget(m_streakMetaLabel);

    m_qualCommitLabel = new QLabel();
    m_qualStudyLabel = new QLabel();
    m_qualReviewLabel = new QLabel();
    m_qualCommitLabel->setObjectName(QStringLiteral("SecondaryText"));
    m_qualStudyLabel->setObjectName(QStringLiteral("SecondaryText"));
    m_qualReviewLabel->setObjectName(QStringLiteral("SecondaryText"));

    auto* divider = new QFrame();
    divider->setFrameShape(QFrame::HLine);
    divider->setStyleSheet(QStringLiteral("background-color:#262626; max-height:1px; border:none;"));

    m_levelMpFooter = new QLabel();
    m_levelMpFooter->setObjectName(QStringLiteral("SecondaryText"));

    skl->addLayout(skHead);
    skl->addWidget(m_qualCommitLabel);
    skl->addWidget(m_qualStudyLabel);
    skl->addWidget(m_qualReviewLabel);
    skl->addWidget(divider);
    skl->addWidget(m_levelMpFooter);
    sideCol->addWidget(streakCard);

    // 3. North Star & Rotating Personal Reminder Card
    auto* nsCard = new QFrame();
    nsCard->setObjectName(QStringLiteral("NorthStarCard"));
    auto* nsl = new QVBoxLayout(nsCard);
    nsl->setContentsMargins(16, 14, 16, 14);
    nsl->setSpacing(8);

    auto* nsHead = new QHBoxLayout();
    auto* nsTag = new QLabel(QStringLiteral("YOUR NORTH STAR"));
    nsTag->setStyleSheet(QStringLiteral("font-size: 11px; font-weight: 700; letter-spacing: 1px; color: #F49A45;"));
    auto* rotateBtn = new QPushButton();
    rotateBtn->setObjectName(QStringLiteral("IconButton"));
    rotateBtn->setIcon(theme::makeVectorIcon(theme::VectorIconKind::Refresh, theme::textSecondary(), 13));
    rotateBtn->setIconSize(QSize(13, 13));
    rotateBtn->setFixedSize(24, 24);
    rotateBtn->setToolTip(QStringLiteral("Show another reminder"));
    connect(rotateBtn, &QPushButton::clicked, this, &DashboardPage::rotateReminder);

    auto* editNsBtn = new QPushButton(QStringLiteral("Edit"));
    editNsBtn->setObjectName(QStringLiteral("GhostButton"));
    connect(editNsBtn, &QPushButton::clicked, this, &DashboardPage::openNorthStarRequested);

    nsHead->addWidget(nsTag);
    nsHead->addStretch();
    nsHead->addWidget(rotateBtn);
    nsHead->addWidget(editNsBtn);

    m_northStarGoalLabel = new QLabel();
    m_northStarGoalLabel->setWordWrap(true);
    m_northStarGoalLabel->setStyleSheet(QStringLiteral("font-size: 13.5px; font-weight: 600; color: #F4F4F4;"));

    m_rotatingReminderLabel = new QLabel();
    m_rotatingReminderLabel->setObjectName(QStringLiteral("SecondaryText"));
    m_rotatingReminderLabel->setWordWrap(true);

    nsl->addLayout(nsHead);
    nsl->addWidget(m_northStarGoalLabel);
    nsl->addWidget(m_rotatingReminderLabel);
    sideCol->addWidget(nsCard);

    // 4. Compact Daily Quest Summary Card
    auto* questCard = new QFrame();
    questCard->setObjectName(QStringLiteral("SubtleCard"));
    auto* ql = new QVBoxLayout(questCard);
    ql->setContentsMargins(16, 12, 16, 12);
    ql->setSpacing(6);

    auto* qHead = new QHBoxLayout();
    m_questTitleLabel = new QLabel(QStringLiteral("Daily Focus Quest"));
    m_questTitleLabel->setObjectName(QStringLiteral("CardTitle"));
    auto* allQuestsBtn = new QPushButton(QStringLiteral("Rewards →"));
    allQuestsBtn->setObjectName(QStringLiteral("GhostButton"));
    connect(allQuestsBtn, &QPushButton::clicked, this, [this]() {
        emit navigateRequested(QStringLiteral("rewards"));
    });
    qHead->addWidget(m_questTitleLabel);
    qHead->addStretch();
    qHead->addWidget(allQuestsBtn);

    m_questMetaLabel = new QLabel();
    m_questMetaLabel->setObjectName(QStringLiteral("SecondaryText"));
    m_questBar = new QProgressBar();
    m_questBar->setTextVisible(false);
    m_questBar->setFixedHeight(6);

    ql->addLayout(qHead);
    ql->addWidget(m_questMetaLabel);
    ql->addWidget(m_questBar);
    sideCol->addWidget(questCard);

    sideCol->addStretch();

    root->addLayout(mainCol, 0, 0);
    root->addLayout(sideCol, 0, 1);

    scroll->setWidget(canvas);
    outer->addWidget(scroll);

    connect(&m_app, &ApplicationController::dataChanged, this, &DashboardPage::refresh);
    connect(&m_app.timer(), &TimerEngine::ticked, this, &DashboardPage::updateLiveTimer);
    connect(&m_app.timer(), &TimerEngine::stateChanged, this, &DashboardPage::refresh);
    connect(&m_app.timer(), &TimerEngine::focusSessionSaved, this, [this](const FocusSession& fs) {
        if (fs.mode == QLatin1String("focus") && fs.actualSeconds >= 60) {
            m_lastCompletionText = QStringLiteral("✓ %1 focus session saved (%2)")
                .arg(timeutil::formatDurationHuman(fs.actualSeconds),
                     fs.taskTitle.isEmpty() ? QStringLiteral("Free Study") : fs.taskTitle);
            m_showCompletionBanner = true;
            refresh();
        }
    });
    connect(&m_app.timer(), &TimerEngine::studySessionSaved, this, [this](const StudySession& ss) {
        if (ss.actualSeconds >= 60) {
            m_lastCompletionText = QStringLiteral("✓ %1 study session logged (%2)")
                .arg(timeutil::formatDurationHuman(ss.actualSeconds),
                     ss.taskTitle.isEmpty() ? QStringLiteral("Stopwatch") : ss.taskTitle);
            m_showCompletionBanner = true;
            refresh();
        }
    });

    rotateReminder();
    refresh();
}

QString DashboardPage::computeGreeting() const {
    const int hr = QTime::currentTime().hour();
    if (hr < 12) return QStringLiteral("Good morning");
    if (hr < 17) return QStringLiteral("Good afternoon");
    return QStringLiteral("Good evening");
}

QString DashboardPage::computeContextualSubtitle() const {
    const auto st = m_app.timer().runStatus();
    if (st == TimerRunStatus::Running) {
        return QStringLiteral("Focus session in progress — protect your attention on the current step.");
    }
    if (st == TimerRunStatus::Paused) {
        return QStringLiteral("Session paused — resume when ready, or save your active progress.");
    }

    const QString today = timeutil::todayLocalDateStr();
    const auto commits = m_app.commitments().listForDate(today);
    if (!commits.isEmpty()) {
        int done = 0;
        for (const auto& c : commits) {
            if (c.status == QLatin1String("completed")) ++done;
        }
        if (done == commits.size()) {
            return QStringLiteral("All priority commitments complete — wrap up with a calm daily review.");
        }
    }

    // Check if user is returning after a missed day with zero study today yet
    if (m_app.timer().todayStudySeconds() == 0) {
        const auto hist = m_app.streaks().history(5);
        for (const auto& r : hist) {
            if (r.localDate < today && !r.qualified && !r.isRestDay && !r.isEmergencyPause) {
                return QStringLiteral("Welcome back. A missed day does not erase your progress — start with one small step today.");
            }
        }
    }

    if (m_showCompletionBanner) {
        return QStringLiteral("Session logged cleanly. Take a breath or start your next block when ready.");
    }
    return QStringLiteral("Choose what matters most right now and start with a single focused block.");
}

void DashboardPage::rotateReminder() {
    const QString msg = m_app.reminders().selectMessage(ReminderTrigger::SessionStart);
    m_currentReminderText = msg.isEmpty() ? QStringLiteral("You don't need to be perfect. You need to keep showing up.") : msg;
    if (m_rotatingReminderLabel) {
        m_rotatingReminderLabel->setText(m_currentReminderText);
    }
}

void DashboardPage::refresh() {
    m_greetingLabel->setText(computeGreeting());
    m_dateLabel->setText(QDate::currentDate().toString(QStringLiteral("dddd, MMM d")));
    m_contextSubtitle->setText(computeContextualSubtitle());

    // Populate task selector
    const qint64 curTask = m_app.timer().activeTaskId();
    m_taskCombo->blockSignals(true);
    m_taskCombo->clear();
    m_taskCombo->addItem(QStringLiteral("Free Focus (No specific task)"), 0);
    int selIdx = 0;
    const auto activeTasks = m_app.tasks().listActiveTasks();
    for (int i = 0; i < activeTasks.size(); ++i) {
        const auto& t = activeTasks[i];
        const QString prefix = t.isDailyPriority ? QStringLiteral("★ ") : QString();
        m_taskCombo->addItem(prefix + t.title, t.id);
        if (t.id == curTask) selIdx = i + 1;
    }
    m_taskCombo->setCurrentIndex(selIdx);
    m_taskCombo->blockSignals(false);

    // Mode pills & CTA state
    const bool isPomo = (m_app.timer().mode() == TimerMode::Pomodoro);
    const auto st = m_app.timer().runStatus();
    const bool isIdle = (st == TimerRunStatus::Idle);
    const bool isBreak = isPomo && (m_app.timer().pomodoroPhase() != PomodoroPhase::Focus);

    m_pomoPill->setProperty("active", isPomo);
    m_swPill->setProperty("active", !isPomo);
    m_pomoPill->setEnabled(isIdle || isPomo);
    m_swPill->setEnabled(isIdle || !isPomo);
    m_pomoPill->style()->unpolish(m_pomoPill);
    m_pomoPill->style()->polish(m_pomoPill);
    m_swPill->style()->unpolish(m_swPill);
    m_swPill->style()->polish(m_swPill);

    if (st == TimerRunStatus::Running) {
        m_primaryCtaBtn->setText(QStringLiteral("Pause"));
    } else if (st == TimerRunStatus::Paused) {
        m_primaryCtaBtn->setText(QStringLiteral("Resume"));
    } else {
        m_primaryCtaBtn->setText(isPomo
            ? (isBreak ? QStringLiteral("Start Break") : QStringLiteral("Start Focus"))
            : QStringLiteral("Start Stopwatch"));
    }

    m_secondaryCtaBtn->setVisible(!isIdle);
    if (!isPomo) m_secondaryCtaBtn->setText(QStringLiteral("Stop && Save"));
    else if (isBreak) m_secondaryCtaBtn->setText(QStringLiteral("Skip Break"));
    else m_secondaryCtaBtn->setText(QStringLiteral("End Early"));

    m_completionBanner->setVisible(m_showCompletionBanner && isIdle);
    m_completionBannerLabel->setText(m_lastCompletionText);

    // Today's Priority Commitments
    while (QLayoutItem* item = m_commitmentsLayout->takeAt(0)) {
        if (item->widget()) delete item->widget();
        delete item;
    }

    const QString today = timeutil::todayLocalDateStr();
    const auto commits = m_app.commitments().listForDate(today);
    const bool confirmed = m_app.commitments().isContractConfirmedForDate(today);
    const bool reviewDone = m_app.commitments().getDailyReview(today).has_value();

    int doneCommits = 0;
    for (const auto& c : commits) {
        if (c.status == QLatin1String("completed")) ++doneCommits;
    }

    m_commitHeaderMeta->setText(commits.isEmpty()
        ? QStringLiteral("0 of 3")
        : QStringLiteral("%1 / %2 done%3").arg(doneCommits).arg(commits.size()).arg(confirmed ? QStringLiteral(" · Confirmed") : QStringLiteral(" · Draft")));
    m_confirmContractBtn->setVisible(!commits.isEmpty() && !confirmed);
    m_dailyReviewBtn->setVisible(!commits.isEmpty());
    m_dailyReviewBtn->setText(reviewDone ? QStringLiteral("Review Done ✓") : QStringLiteral("Daily Review"));

    if (commits.isEmpty()) {
        auto* emptyRow = new QFrame();
        emptyRow->setObjectName(QStringLiteral("SubtleCard"));
        auto* erl = new QHBoxLayout(emptyRow);
        erl->setContentsMargins(14, 10, 14, 10);
        auto* msg = new QLabel(QStringLiteral("No priority commitments for today yet. Pick 1–3 meaningful targets."));
        msg->setObjectName(QStringLiteral("SecondaryText"));
        msg->setWordWrap(true);
        auto* addNowBtn = new QPushButton(QStringLiteral("+ Add Commitment"));
        addNowBtn->setObjectName(QStringLiteral("PrimaryButton"));
        connect(addNowBtn, &QPushButton::clicked, this, &DashboardPage::onQuickAddCommitment);
        erl->addWidget(msg, 1);
        erl->addWidget(addNowBtn);
        m_commitmentsLayout->addWidget(emptyRow);
    } else {
        for (const auto& c : commits) {
            auto* row = new QFrame();
            row->setObjectName(QStringLiteral("SubtleCard"));
            auto* rl = new QHBoxLayout(row);
            rl->setContentsMargins(12, 9, 12, 9);
            rl->setSpacing(10);

            auto* cb = new QCheckBox(c.title);
            cb->setChecked(c.status == QLatin1String("completed"));
            if (c.status == QLatin1String("completed")) {
                cb->setStyleSheet(QStringLiteral("color: #777777; text-decoration: line-through;"));
            }
            connect(cb, &QCheckBox::toggled, this, [this, id = c.id](bool checked) {
                if (checked) {
                    m_app.completeCommitmentAndEvaluate(id);
                } else {
                    m_app.commitments().setCommitmentStatus(id, QStringLiteral("pending"), QStringLiteral("Reopened"));
                    m_app.refreshEvaluations();
                }
            });

            auto* est = new QLabel(QStringLiteral("%1m").arg(c.estimatedMinutes));
            est->setObjectName(QStringLiteral("MutedText"));

            rl->addWidget(cb, 1);
            rl->addWidget(est);

            if (c.taskId > 0 && c.status != QLatin1String("completed")) {
                auto* focusTaskBtn = new QPushButton(QStringLiteral("Focus"));
                focusTaskBtn->setObjectName(QStringLiteral("GhostButton"));
                connect(focusTaskBtn, &QPushButton::clicked, this, [this, tid = c.taskId]() {
                    m_app.timer().setActiveTask(tid);
                    refresh();
                });
                rl->addWidget(focusTaskBtn);
            }

            m_commitmentsLayout->addWidget(row);
        }

        if (doneCommits == commits.size() && !reviewDone) {
            auto* doneNote = new QLabel(QStringLiteral("All priorities complete! Finish today's Daily Review in Boards to qualify your streak."));
            doneNote->setStyleSheet(QStringLiteral("color:#65B98A; font-size:12px; font-weight:600; padding-top:2px;"));
            m_commitmentsLayout->addWidget(doneNote);
        }
    }

    // Secondary Column: Study Progress
    const int goalMin = qMax(1, m_app.northStarRepo().getIntSetting(QStringLiteral("gamification.streak_min_study_minutes"), 60));
    m_studyGoalLabel->setText(QStringLiteral("%1m daily goal").arg(goalMin));

    const auto sumToday = m_app.analytics().buildSummary(AnalyticsRange::Day);
    const int sessToday = sumToday.pomodoroSessions + sumToday.stopwatchSessions;
    const int nextMs = m_app.timer().nextStudyMilestoneMinutes();
    m_studyMetaLabel->setText(QStringLiteral("%1 %2 today · %3")
        .arg(sessToday)
        .arg(sessToday == 1 ? QStringLiteral("session") : QStringLiteral("sessions"))
        .arg(nextMs > 0 ? QStringLiteral("Next milestone: %1m").arg(nextMs) : QStringLiteral("All milestones hit")));

    // Secondary Column: Streak & Qualification Checklist
    const int curStreak = m_app.streaks().currentStreak();
    const int bestStreak = m_app.streaks().longestStreak();
    const int nextStreakMs = m_app.streaks().nextMilestoneDays();
    m_streakValueLabel->setText(QStringLiteral("%1d Streak").arg(curStreak));
    m_streakMetaLabel->setText(nextStreakMs > 0
        ? QStringLiteral("Best %1d · Next %2d").arg(bestStreak).arg(nextStreakMs)
        : QStringLiteral("Best %1d").arg(bestStreak));

    const int minPct = qBound(1, m_app.northStarRepo().getIntSetting(QStringLiteral("gamification.streak_min_commitment_pct"), 80), 100);
    const int commitPct = commits.isEmpty() ? 0 : qRound((doneCommits * 100.0) / commits.size());
    const bool commitOk = !commits.isEmpty() && confirmed && commitPct >= minPct;
    const qint64 studyMins = m_app.timer().todayStudySeconds() / 60;
    const bool studyOk = studyMins >= goalMin;

    m_qualCommitLabel->setText(QStringLiteral("%1 Commitments: %2% / %3%").arg(commitOk ? QStringLiteral("✓") : QStringLiteral("○")).arg(commitPct).arg(minPct));
    m_qualStudyLabel->setText(QStringLiteral("%1 Active study: %2m / %3m").arg(studyOk ? QStringLiteral("✓") : QStringLiteral("○")).arg(studyMins).arg(goalMin));
    m_qualReviewLabel->setText(QStringLiteral("%1 Daily review: %2").arg(reviewDone ? QStringLiteral("✓") : QStringLiteral("○"), reviewDone ? QStringLiteral("Completed") : QStringLiteral("Pending")));

    const auto prog = m_app.gamification().currentProgression();
    m_levelMpFooter->setText(QStringLiteral("Lv.%1 %2 (%3 XP) · %4 MP")
        .arg(prog.level).arg(prog.levelTitle).arg(prog.totalXp).arg(prog.mpBalance));

    // North Star Anchor & Reminder
    const QString anchor = m_app.reminders().primaryNorthStarAnchor();
    m_northStarGoalLabel->setText(anchor.length() > 140 ? (anchor.left(137) + QStringLiteral("...")) : anchor);
    if (m_currentReminderText.isEmpty()) rotateReminder();
    else m_rotatingReminderLabel->setText(m_currentReminderText);

    // Compact Quest Summary (primary active daily quest)
    const auto quests = m_app.quests().listQuests();
    Quest featured;
    bool hasFeatured = false;
    for (const auto& q : quests) {
        if (!q.isEnabled) continue;
        if (q.scope == QLatin1String("daily") && !q.isCompleted) {
            featured = q;
            hasFeatured = true;
            break;
        }
        if (!hasFeatured) {
            featured = q;
            hasFeatured = true;
        }
    }
    if (hasFeatured) {
        m_questTitleLabel->setText(featured.title);
        m_questMetaLabel->setText(QStringLiteral("%1 / %2 · +%3 MP, +%4 XP")
            .arg(qMin(featured.currentValue, featured.targetValue))
            .arg(featured.targetValue)
            .arg(featured.mpReward)
            .arg(featured.xpReward));
        m_questBar->setRange(0, qMax(1, featured.targetValue));
        m_questBar->setValue(qBound(0, featured.currentValue, featured.targetValue));
    }

    updateLiveTimer();
}

void DashboardPage::updateLiveTimer() {
    const auto& tm = m_app.timer();
    const bool isPomo = (tm.mode() == TimerMode::Pomodoro);
    const bool isRunning = (tm.runStatus() == TimerRunStatus::Running);
    const bool isBreak = isPomo && (tm.pomodoroPhase() != PomodoroPhase::Focus);

    QString clockStr;
    QString phaseStr;
    double progress = 0.0;
    if (isPomo) {
        clockStr = timeutil::formatSecondsClock(tm.remainingSeconds());
        const int planned = qMax(1, tm.plannedSeconds());
        progress = qBound(0.0, static_cast<double>(tm.elapsedSeconds()) / planned, 1.0);
        if (tm.pomodoroPhase() == PomodoroPhase::Focus) phaseStr = QStringLiteral("FOCUS");
        else if (tm.pomodoroPhase() == PomodoroPhase::ShortBreak) phaseStr = QStringLiteral("SHORT BREAK");
        else phaseStr = QStringLiteral("LONG BREAK");
    } else {
        const int elapsed = tm.elapsedSeconds();
        clockStr = timeutil::formatSecondsClock(elapsed);
        phaseStr = QStringLiteral("STOPWATCH");
        progress = static_cast<double>(elapsed % 3600) / 3600.0;
    }

    m_heroDial->setDisplay(clockStr, phaseStr, tm.activeTaskTitle(), progress, isRunning, isBreak);

    m_swStudyChip->setVisible(!isPomo);
    m_swBreakChip->setVisible(!isPomo);
    if (!isPomo) {
        const bool isPaused = (tm.runStatus() == TimerRunStatus::Paused);
        m_swStudyClock->setText(timeutil::formatSecondsClock(tm.elapsedSeconds()));
        m_swBreakClock->setText(timeutil::formatSecondsClock(tm.stopwatchBreakSeconds()));

        m_swStudyChip->setStyleSheet(isRunning
            ? QStringLiteral("QFrame { background:#261C12; border:1px solid #F49A45; border-radius:8px; }")
            : QStringLiteral("QFrame { background:#181818; border:1px solid #303030; border-radius:8px; }"));
        m_swStudyClock->setStyleSheet(isRunning
            ? QStringLiteral("color:#F49A45; font-size:14px; font-weight:700; border:none; background:transparent;")
            : QStringLiteral("color:#B5B5B5; font-size:14px; font-weight:700; border:none; background:transparent;"));

        m_swBreakChip->setStyleSheet(isPaused
            ? QStringLiteral("QFrame { background:#14241C; border:1px solid #65B98A; border-radius:8px; }")
            : QStringLiteral("QFrame { background:#181818; border:1px solid #303030; border-radius:8px; }"));
        m_swBreakClock->setStyleSheet(isPaused
            ? QStringLiteral("color:#65B98A; font-size:14px; font-weight:700; border:none; background:transparent;")
            : QStringLiteral("color:#888888; font-size:14px; font-weight:700; border:none; background:transparent;"));
    }

    const qint64 todaySec = tm.todayStudySeconds();
    m_studyTotalLabel->setText(timeutil::formatDurationHuman(todaySec));
    const int goalMin = qMax(1, m_app.northStarRepo().getIntSetting(QStringLiteral("gamification.streak_min_study_minutes"), 60));
    const int pct = qBound(0, static_cast<int>((todaySec * 100) / (goalMin * 60)), 100);
    if (m_studyGoalBar->value() != pct && m_studyBarAnim->state() != QAbstractAnimation::Running) {
        m_studyBarAnim->setStartValue(m_studyGoalBar->value());
        m_studyBarAnim->setEndValue(pct);
        m_studyBarAnim->start();
    }
}

void DashboardPage::onQuickNewTask() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Quick Add Task"));
    theme::applyDarkTitleBar(&dlg);
    auto* lay = new QFormLayout(&dlg);

    auto* titleEd = new QLineEdit();
    titleEd->setPlaceholderText(QStringLiteral("What are you working on?"));
    auto* estSpin = new QSpinBox();
    estSpin->setRange(5, 360);
    estSpin->setValue(40);
    estSpin->setSuffix(QStringLiteral(" min"));
    auto* prioCb = new QCheckBox(QStringLiteral("Mark as Daily Priority"));

    lay->addRow(QStringLiteral("Task Title:"), titleEd);
    lay->addRow(QStringLiteral("Estimated Time:"), estSpin);
    lay->addRow(QString(), prioCb);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addRow(btns);

    if (dlg.exec() == QDialog::Accepted && !titleEd->text().trimmed().isEmpty()) {
        Task t;
        t.title = titleEd->text();
        t.estimatedMinutes = estSpin->value();
        t.isDailyPriority = prioCb->isChecked();
        QString err;
        const qint64 newId = m_app.tasks().createTask(t, &err);
        if (newId > 0) {
            m_app.timer().setActiveTask(newId);
            emit m_app.dataChanged();
        } else {
            QMessageBox::warning(this, QStringLiteral("Cannot Add Task"), err);
        }
    }
}

void DashboardPage::onQuickAddCommitment() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Add Priority Commitment"));
    theme::applyDarkTitleBar(&dlg);
    auto* lay = new QFormLayout(&dlg);

    auto* titleEd = new QLineEdit();
    titleEd->setPlaceholderText(QStringLiteral("Realistic key commitment for today..."));
    auto* estSpin = new QSpinBox();
    estSpin->setRange(10, 360);
    estSpin->setValue(45);
    estSpin->setSuffix(QStringLiteral(" min"));
    auto* taskBox = new QComboBox();
    taskBox->addItem(QStringLiteral("None"), 0);
    for (const auto& t : m_app.tasks().listActiveTasks()) {
        taskBox->addItem(t.title, t.id);
    }

    lay->addRow(QStringLiteral("Commitment:"), titleEd);
    lay->addRow(QStringLiteral("Estimated Effort:"), estSpin);
    lay->addRow(QStringLiteral("Link Task:"), taskBox);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addRow(btns);

    if (dlg.exec() == QDialog::Accepted && !titleEd->text().trimmed().isEmpty()) {
        DailyCommitment c;
        c.localDate = timeutil::todayLocalDateStr();
        c.title = titleEd->text();
        c.estimatedMinutes = estSpin->value();
        c.taskId = taskBox->currentData().toLongLong();
        QString err;
        if (m_app.commitments().createCommitment(c, &err) > 0) {
            m_app.refreshEvaluations();
        } else {
            QMessageBox::warning(this, QStringLiteral("Commitment Limit"), err);
        }
    }
}

} // namespace momentum
