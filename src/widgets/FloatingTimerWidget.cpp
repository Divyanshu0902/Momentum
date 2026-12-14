#include "FloatingTimerWidget.h"
#include "../core/Theme.h"
#include "../utils/TimeUtils.h"

#include <QApplication>
#include <QCloseEvent>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>

namespace momentum {

FloatingTimerWidget::FloatingTimerWidget(ApplicationController& app, QWidget* parent)
    : QWidget(parent),
      m_app(app),
      m_iconPixmap(QStringLiteral(":/icons/momentum.png")) {
    setWindowTitle(QStringLiteral("Momentum Mini Timer"));
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    setAttribute(Qt::WA_TranslucentBackground, true);

    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->setSpacing(0);

    // ==================== STATE 0: FULL WIDGET WINDOW ====================
    m_fullContainer = new QWidget(this);
    auto* fullRoot = new QVBoxLayout(m_fullContainer);
    fullRoot->setContentsMargins(14, 12, 14, 12);
    fullRoot->setSpacing(8);

    auto* topRow = new QHBoxLayout();
    topRow->setSpacing(8);

    m_modeLabel = new QLabel(QStringLiteral("FOCUS"));
    m_modeLabel->setStyleSheet(QStringLiteral("color: #F49A45; font-weight: 700; font-size: 11px; background: transparent;"));

    m_clockLabel = new QLabel(QStringLiteral("40:00"));
    m_clockLabel->setStyleSheet(QStringLiteral("color: #F4F4F4; font-weight: 700; font-size: 22px; background: transparent;"));

    m_settingsToggleBtn = new QPushButton();
    m_settingsToggleBtn->setObjectName(QStringLiteral("IconButton"));
    m_settingsToggleBtn->setIcon(theme::makeVectorIcon(theme::VectorIconKind::Settings, theme::textSecondary(), 14));
    m_settingsToggleBtn->setIconSize(QSize(14, 14));
    m_settingsToggleBtn->setFixedSize(26, 26);
    m_settingsToggleBtn->setToolTip(QStringLiteral("Pomodoro Timer Settings"));
    connect(m_settingsToggleBtn, &QPushButton::clicked, this, [this]() {
        setSettingsExpanded(!isSettingsExpanded());
    });

    auto* minToCompactBtn = new QPushButton();
    minToCompactBtn->setObjectName(QStringLiteral("IconButton"));
    minToCompactBtn->setIcon(theme::makeVectorIcon(theme::VectorIconKind::MinimizeBar, theme::textPrimary(), 14));
    minToCompactBtn->setIconSize(QSize(14, 14));
    minToCompactBtn->setFixedSize(26, 26);
    minToCompactBtn->setToolTip(QStringLiteral("Minimize to Compact Timer Bar"));
    connect(minToCompactBtn, &QPushButton::clicked, this, [this]() {
        setWidgetState(FloatingWidgetState::Compact);
    });

    auto* minToIconDirectBtn = new QPushButton();
    minToIconDirectBtn->setObjectName(QStringLiteral("IconButton"));
    minToIconDirectBtn->setIcon(theme::makeVectorIcon(theme::VectorIconKind::CollapseToIcon, theme::textSecondary(), 14));
    minToIconDirectBtn->setIconSize(QSize(14, 14));
    minToIconDirectBtn->setFixedSize(26, 26);
    minToIconDirectBtn->setToolTip(QStringLiteral("Collapse to Icon"));
    connect(minToIconDirectBtn, &QPushButton::clicked, this, [this]() {
        setWidgetState(FloatingWidgetState::Icon);
    });

    auto* openMainBtn = new QPushButton();
    openMainBtn->setObjectName(QStringLiteral("IconButton"));
    openMainBtn->setIcon(theme::makeVectorIcon(theme::VectorIconKind::ExpandWindow, theme::textPrimary(), 14));
    openMainBtn->setIconSize(QSize(14, 14));
    openMainBtn->setFixedSize(26, 26);
    openMainBtn->setToolTip(QStringLiteral("Open Main Window"));
    connect(openMainBtn, &QPushButton::clicked, this, &FloatingTimerWidget::openMainWindowRequested);

    topRow->addWidget(m_modeLabel);
    topRow->addWidget(m_clockLabel);
    topRow->addStretch();
    topRow->addWidget(m_settingsToggleBtn);
    topRow->addWidget(minToCompactBtn);
    topRow->addWidget(minToIconDirectBtn);
    topRow->addWidget(openMainBtn);
    fullRoot->addLayout(topRow);

    m_ctrlRow = new QHBoxLayout();
    m_ctrlRow->setSpacing(6);

    auto makeTimerChip = [](const QString& title, QLabel*& clockOut) -> QFrame* {
        auto* chip = new QFrame();
        chip->setStyleSheet(QStringLiteral(
            "QFrame { background-color: #1F1F1F; border: 1px solid #303030; border-radius: 7px; }"));
        auto* lay = new QVBoxLayout(chip);
        lay->setContentsMargins(7, 3, 7, 3);
        lay->setSpacing(0);
        auto* cap = new QLabel(title);
        cap->setAlignment(Qt::AlignCenter);
        cap->setStyleSheet(QStringLiteral("color: #8E8E8E; font-size: 9px; font-weight: 700; letter-spacing: 0.6px; border: none; background: transparent;"));
        clockOut = new QLabel(QStringLiteral("00:00"));
        clockOut->setAlignment(Qt::AlignCenter);
        clockOut->setStyleSheet(QStringLiteral("color: #F4F4F4; font-size: 13px; font-weight: 700; border: none; background: transparent;"));
        lay->addWidget(cap);
        lay->addWidget(clockOut);
        return chip;
    };

    m_fullSwStudyChip = makeTimerChip(QStringLiteral("STUDY"), m_fullSwStudyClock);
    m_fullSwStudyChip->setVisible(false);

    m_startPauseBtn = new QPushButton(QStringLiteral("Start"));
    m_startPauseBtn->setObjectName(QStringLiteral("PrimaryButton"));
    m_startPauseBtn->setMinimumHeight(30);
    auto toggleRunPause = [this]() {
        const auto st = m_app.timer().runStatus();
        if (st == TimerRunStatus::Running) m_app.timer().pause();
        else if (st == TimerRunStatus::Paused) m_app.timer().resume();
        else m_app.timer().start();
    };
    connect(m_startPauseBtn, &QPushButton::clicked, this, toggleRunPause);

    m_fullSwBreakChip = makeTimerChip(QStringLiteral("BREAK"), m_fullSwBreakClock);
    m_fullSwBreakChip->setVisible(false);

    m_stopResetBtn = new QPushButton(QStringLiteral("Reset"));
    m_stopResetBtn->setMinimumHeight(30);
    connect(m_stopResetBtn, &QPushButton::clicked, this, [this]() {
        const auto& tm = m_app.timer();
        if (tm.mode() == TimerMode::Stopwatch && tm.runStatus() != TimerRunStatus::Idle) {
            m_app.timer().stopStopwatchAndSave();
        } else if (tm.mode() == TimerMode::Pomodoro && tm.runStatus() != TimerRunStatus::Idle && tm.pomodoroPhase() == PomodoroPhase::Focus) {
            m_app.timer().terminatePomodoroEarly(false);
        } else {
            m_app.timer().reset();
        }
    });

    m_modeToggleBtn = new QPushButton(QStringLiteral("Stopwatch"));
    m_modeToggleBtn->setMinimumHeight(30);
    connect(m_modeToggleBtn, &QPushButton::clicked, this, [this]() {
        auto next = (m_app.timer().mode() == TimerMode::Pomodoro) ? TimerMode::Stopwatch : TimerMode::Pomodoro;
        m_app.timer().setMode(next);
    });

    m_ctrlRow->addWidget(m_fullSwStudyChip);
    m_ctrlRow->addWidget(m_startPauseBtn, 1);
    m_ctrlRow->addWidget(m_fullSwBreakChip);
    m_ctrlRow->addWidget(m_stopResetBtn);
    m_ctrlRow->addWidget(m_modeToggleBtn);
    fullRoot->addLayout(m_ctrlRow);

    m_swSecondaryContainer = new QWidget();
    m_swSecondaryRow = new QHBoxLayout(m_swSecondaryContainer);
    m_swSecondaryRow->setContentsMargins(0, 0, 0, 0);
    m_swSecondaryRow->setSpacing(6);
    m_swSecondaryContainer->setVisible(false);
    fullRoot->addWidget(m_swSecondaryContainer);

    auto* taskRow = new QHBoxLayout();
    taskRow->setSpacing(6);
    m_taskLabel = new QLabel(QStringLiteral("Task: Free Study"));
    m_taskLabel->setObjectName(QStringLiteral("SecondaryText"));
    m_taskLabel->setWordWrap(true);

    m_taskDropdownBtn = new QPushButton();
    m_taskDropdownBtn->setObjectName(QStringLiteral("IconButton"));
    m_taskDropdownBtn->setIcon(theme::makeVectorIcon(theme::VectorIconKind::ChevronDown, theme::textSecondary(), 12));
    m_taskDropdownBtn->setIconSize(QSize(12, 12));
    m_taskDropdownBtn->setFixedSize(24, 22);
    m_taskDropdownBtn->setToolTip(QStringLiteral("Select or Add Task"));
    connect(m_taskDropdownBtn, &QPushButton::clicked, this, [this]() {
        setTaskDrawerExpanded(!isTaskDrawerExpanded());
    });
    taskRow->addWidget(m_taskLabel, 1);
    taskRow->addWidget(m_taskDropdownBtn);

    // Collapsible Task Selection & Quick Add Drawer
    auto* taskBox = new QFrame();
    taskBox->setObjectName(QStringLiteral("WidgetDrawer"));
    auto* taskBoxLay = new QVBoxLayout(taskBox);
    taskBoxLay->setContentsMargins(8, 8, 8, 8);
    taskBoxLay->setSpacing(6);

    auto* taskScroll = new QScrollArea();
    taskScroll->setWidgetResizable(true);
    taskScroll->setFrameShape(QFrame::NoFrame);
    taskScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    taskScroll->setMinimumHeight(76);
    taskScroll->setMaximumHeight(132);
    taskScroll->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
    auto* taskListWidget = new QWidget();
    taskListWidget->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
    m_taskListLayout = new QVBoxLayout(taskListWidget);
    m_taskListLayout->setContentsMargins(0, 0, 0, 0);
    m_taskListLayout->setSpacing(3);
    taskScroll->setWidget(taskListWidget);
    taskBoxLay->addWidget(taskScroll);

    auto* addTaskRow = new QHBoxLayout();
    addTaskRow->setSpacing(4);
    m_newTaskInput = new QLineEdit();
    m_newTaskInput->setPlaceholderText(QStringLiteral("New task title..."));
    m_newTaskInput->setFixedHeight(28);
    m_newTaskInput->setStyleSheet(QStringLiteral("padding: 2px 8px; font-size: 12px;"));
    connect(m_newTaskInput, &QLineEdit::returnPressed, this, &FloatingTimerWidget::addQuickTaskFromWidget);
    auto* addTaskBtn = new QPushButton(QStringLiteral("+ Add"));
    addTaskBtn->setObjectName(QStringLiteral("PrimaryButton"));
    addTaskBtn->setFixedHeight(26);
    addTaskBtn->setStyleSheet(QStringLiteral("padding: 0 10px; font-size: 11.5px; border-radius: 7px;"));
    connect(addTaskBtn, &QPushButton::clicked, this, &FloatingTimerWidget::addQuickTaskFromWidget);
    addTaskRow->addWidget(m_newTaskInput, 1);
    addTaskRow->addWidget(addTaskBtn);
    taskBoxLay->addLayout(addTaskRow);

    m_taskDrawer = taskBox;
    m_taskDrawer->setVisible(false);

    m_statsLabel = new QLabel(QStringLiteral("Today: 0m | Streak: 0d"));
    m_statsLabel->setObjectName(QStringLiteral("SecondaryText"));

    m_milestoneLabel = new QLabel(QStringLiteral("Next milestone: 30m"));
    m_milestoneLabel->setObjectName(QStringLiteral("AccentText"));

    auto* distBtn = new QPushButton(QStringLiteral("Capture Distraction"));
    distBtn->setMinimumHeight(30);
    connect(distBtn, &QPushButton::clicked, this, &FloatingTimerWidget::captureDistractionRequested);

    // Collapsible Pomodoro duration settings drawer inside Expanded widget
    auto* settingsBox = new QFrame();
    settingsBox->setObjectName(QStringLiteral("WidgetDrawer"));
    auto* drawerLay = new QVBoxLayout(settingsBox);
    drawerLay->setContentsMargins(10, 10, 10, 10);
    drawerLay->setSpacing(8);

    auto* drawerTitle = new QLabel(QStringLiteral("Pomodoro Durations"));
    drawerTitle->setStyleSheet(QStringLiteral("font-size:12px; font-weight:700; color:#F49A45;"));
    drawerLay->addWidget(drawerTitle);

    auto* form = new QFormLayout();
    form->setSpacing(6);
    const QString spinStyle = QStringLiteral(
        "QSpinBox { background-color:#111111; color:#F4F4F4; border:1px solid #303030; border-radius:7px; padding:2px 8px; font-size:12.5px; }"
        "QSpinBox:focus { border-color:#F49A45; }");
    auto makeSpin = [&](int minV, int maxV) {
        auto* sp = new QSpinBox();
        sp->setRange(minV, maxV);
        sp->setSuffix(QStringLiteral(" min"));
        sp->setMinimumHeight(28);
        sp->setMinimumWidth(118);
        sp->setStyleSheet(spinStyle);
        return sp;
    };
    m_focusSpin = makeSpin(1, 180);
    m_shortBreakSpin = makeSpin(1, 60);
    m_longBreakSpin = makeSpin(1, 90);
    form->addRow(QStringLiteral("Study Session:"), m_focusSpin);
    form->addRow(QStringLiteral("Short Break:"), m_shortBreakSpin);
    form->addRow(QStringLiteral("Long Break:"), m_longBreakSpin);
    drawerLay->addLayout(form);

    auto* drawerBtns = new QHBoxLayout();
    drawerBtns->setSpacing(6);
    auto* cancelSetBtn = new QPushButton(QStringLiteral("Close"));
    cancelSetBtn->setObjectName(QStringLiteral("GhostButton"));
    cancelSetBtn->setMinimumHeight(28);
    connect(cancelSetBtn, &QPushButton::clicked, this, [this]() {
        setSettingsExpanded(false);
    });
    auto* applySetBtn = new QPushButton(QStringLiteral("Apply"));
    applySetBtn->setObjectName(QStringLiteral("PrimaryButton"));
    applySetBtn->setMinimumHeight(28);
    connect(applySetBtn, &QPushButton::clicked, this, [this]() {
        auto& s = m_app.northStarRepo();
        s.setSetting(QStringLiteral("timer.focus_minutes"), QString::number(m_focusSpin->value()));
        s.setSetting(QStringLiteral("timer.short_break_minutes"), QString::number(m_shortBreakSpin->value()));
        s.setSetting(QStringLiteral("timer.long_break_minutes"), QString::number(m_longBreakSpin->value()));
        m_app.timer().reloadConfig();
        emit m_app.dataChanged();
        setSettingsExpanded(false);
    });
    drawerBtns->addStretch();
    drawerBtns->addWidget(cancelSetBtn);
    drawerBtns->addWidget(applySetBtn);
    drawerLay->addLayout(drawerBtns);

    m_settingsDrawer = settingsBox;
    m_settingsDrawer->setVisible(false);

    fullRoot->addLayout(taskRow);
    fullRoot->addWidget(m_taskDrawer);
    fullRoot->addWidget(m_statsLabel);
    fullRoot->addWidget(m_milestoneLabel);
    fullRoot->addWidget(distBtn);
    fullRoot->addWidget(m_settingsDrawer);
    outerLayout->addWidget(m_fullContainer);

    // ==================== STATE 1: COMPACT BAR (FIRST MINIMIZATION, ~2/3 SCALE) ====================
    // Live timer + Play/Pause button + Distraction logger button + button to collapse to mere icon
    m_compactContainer = new QWidget(this);
    auto* compactRow = new QHBoxLayout(m_compactContainer);
    compactRow->setContentsMargins(9, 5, 7, 5);
    compactRow->setSpacing(4);

    m_compactClockLabel = new QLabel(QStringLiteral("40:00"));
    m_compactClockLabel->setStyleSheet(QStringLiteral("color: #F4F4F4; font-weight: 700; font-size: 12px; background: transparent;"));
    m_compactClockLabel->setToolTip(QStringLiteral("Study / Focus Timer"));

    const QString compactPrimaryStyle = QStringLiteral(
        "QPushButton { background-color: #F49A45; border: none; border-radius: 6px; padding: 0px; }"
        "QPushButton:hover { background-color: #FFAE62; }");
    const QString compactBtnStyle = QStringLiteral(
        "QPushButton { background-color: #222222; border: 1px solid #303030; border-radius: 6px; padding: 0px; }"
        "QPushButton:hover { background-color: #2C2C2C; border-color: #F49A45; }");

    m_compactPlayPauseBtn = new QPushButton();
    m_compactPlayPauseBtn->setStyleSheet(compactPrimaryStyle);
    m_compactPlayPauseBtn->setIcon(theme::makeVectorIcon(theme::VectorIconKind::Play, theme::mainBackground(), 10));
    m_compactPlayPauseBtn->setIconSize(QSize(10, 10));
    m_compactPlayPauseBtn->setFixedSize(20, 20);
    m_compactPlayPauseBtn->setToolTip(QStringLiteral("Start / Pause Timer"));
    connect(m_compactPlayPauseBtn, &QPushButton::clicked, this, toggleRunPause);

    m_compactBreakClockLabel = new QLabel(QStringLiteral("00:00"));
    m_compactBreakClockLabel->setObjectName(QStringLiteral("CompactBreakClock"));
    m_compactBreakClockLabel->setStyleSheet(QStringLiteral("color: #A5A5A5; font-weight: 700; font-size: 12px; background: transparent;"));
    m_compactBreakClockLabel->setToolTip(QStringLiteral("Break Timer (runs automatically while paused)"));
    m_compactBreakClockLabel->setVisible(false);

    m_compactDistractionBtn = new QPushButton();
    m_compactDistractionBtn->setStyleSheet(compactBtnStyle);
    m_compactDistractionBtn->setIcon(theme::makeVectorIcon(theme::VectorIconKind::Distraction, theme::accent(), 11));
    m_compactDistractionBtn->setIconSize(QSize(11, 11));
    m_compactDistractionBtn->setFixedSize(20, 20);
    m_compactDistractionBtn->setToolTip(QStringLiteral("Log Distraction"));
    connect(m_compactDistractionBtn, &QPushButton::clicked, this, &FloatingTimerWidget::captureDistractionRequested);

    m_compactToFullBtn = new QPushButton();
    m_compactToFullBtn->setObjectName(QStringLiteral("CompactToFullBtn"));
    m_compactToFullBtn->setStyleSheet(compactBtnStyle);
    m_compactToFullBtn->setIcon(theme::makeVectorIcon(theme::VectorIconKind::ExpandWindow, theme::textPrimary(), 10));
    m_compactToFullBtn->setIconSize(QSize(10, 10));
    m_compactToFullBtn->setFixedSize(20, 20);
    m_compactToFullBtn->setToolTip(QStringLiteral("Expand to Full Widget"));
    connect(m_compactToFullBtn, &QPushButton::clicked, this, [this]() {
        setWidgetState(FloatingWidgetState::Full);
    });

    m_compactToIconBtn = new QPushButton();
    m_compactToIconBtn->setStyleSheet(compactBtnStyle);
    m_compactToIconBtn->setIcon(theme::makeVectorIcon(theme::VectorIconKind::CollapseToIcon, theme::textSecondary(), 10));
    m_compactToIconBtn->setIconSize(QSize(10, 10));
    m_compactToIconBtn->setFixedSize(20, 20);
    m_compactToIconBtn->setToolTip(QStringLiteral("Minimize to Icon"));
    connect(m_compactToIconBtn, &QPushButton::clicked, this, [this]() {
        setWidgetState(FloatingWidgetState::Icon);
    });

    compactRow->addWidget(m_compactClockLabel);
    compactRow->addWidget(m_compactPlayPauseBtn);
    compactRow->addWidget(m_compactBreakClockLabel);
    compactRow->addWidget(m_compactDistractionBtn);
    compactRow->addWidget(m_compactToFullBtn);
    compactRow->addWidget(m_compactToIconBtn);
    outerLayout->addWidget(m_compactContainer);

    connect(&m_app.timer(), &TimerEngine::ticked, this, &FloatingTimerWidget::syncFromEngine);
    connect(&m_app.timer(), &TimerEngine::stateChanged, this, &FloatingTimerWidget::syncFromEngine);
    connect(&m_app, &ApplicationController::dataChanged, this, &FloatingTimerWidget::syncFromEngine);

    applySavedPreferences();
    syncFromEngine();
}

void FloatingTimerWidget::applySavedPreferences() {
    auto& s = m_app.northStarRepo();
    setAlwaysOnTop(s.getBoolSetting(QStringLiteral("widget.always_on_top"), true));

    const int opacityPct = qBound(30, s.getIntSetting(QStringLiteral("widget.opacity"), 100), 100);
    setWindowOpacity(static_cast<qreal>(opacityPct) / 100.0);

    const QString savedState = s.getSetting(QStringLiteral("widget.state"));
    if (savedState == QLatin1String("icon")) {
        setWidgetState(FloatingWidgetState::Icon);
    } else if (savedState == QLatin1String("compact") ||
               (savedState.isEmpty() && s.getBoolSetting(QStringLiteral("widget.compact"), false))) {
        setWidgetState(FloatingWidgetState::Compact);
    } else {
        setWidgetState(FloatingWidgetState::Full);
    }

    const int x = s.getIntSetting(QStringLiteral("widget.x"), -1);
    const int y = s.getIntSetting(QStringLiteral("widget.y"), -1);
    if (x >= 0 && y >= 0) {
        move(x, y);
    }
}

void FloatingTimerWidget::resizeToFitContent() {
    if (m_state == FloatingWidgetState::Icon) {
        setFixedSize(36, 36);
        setCursor(Qt::PointingHandCursor);
        return;
    }
    setCursor(Qt::ArrowCursor);
    setMinimumSize(0, 0);
    setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);

    if (m_state == FloatingWidgetState::Compact) {
        if (m_compactContainer->layout()) m_compactContainer->layout()->activate();
        const QSize sz = m_compactContainer->sizeHint();
        setFixedSize(sz);
    } else {
        m_fullContainer->setMinimumWidth(305);
        m_fullContainer->setMaximumWidth(305);
        if (m_fullContainer->layout()) m_fullContainer->layout()->activate();
        if (layout()) layout()->activate();
        const int h = m_fullContainer->sizeHint().height();
        setFixedSize(305, h);
    }
}

void FloatingTimerWidget::setWidgetState(FloatingWidgetState state) {
    m_state = state;
    if (state != FloatingWidgetState::Full) {
        if (m_settingsDrawer) m_settingsDrawer->setVisible(false);
        if (m_taskDrawer) m_taskDrawer->setVisible(false);
        if (m_taskDropdownBtn) {
            m_taskDropdownBtn->setIcon(theme::makeVectorIcon(theme::VectorIconKind::ChevronDown, theme::textSecondary(), 12));
        }
    }

    m_fullContainer->setVisible(state == FloatingWidgetState::Full);
    m_compactContainer->setVisible(state == FloatingWidgetState::Compact);

    QString stateStr = QStringLiteral("full");
    if (state == FloatingWidgetState::Compact) stateStr = QStringLiteral("compact");
    else if (state == FloatingWidgetState::Icon) stateStr = QStringLiteral("icon");

    m_app.northStarRepo().setSetting(QStringLiteral("widget.state"), stateStr);
    m_app.northStarRepo().setSetting(QStringLiteral("widget.compact"),
                                     state == FloatingWidgetState::Compact ? QStringLiteral("1") : QStringLiteral("0"));

    resizeToFitContent();
    syncFromEngine();
    update();
}

void FloatingTimerWidget::setCompactMode(bool compact) {
    setWidgetState(compact ? FloatingWidgetState::Compact : FloatingWidgetState::Full);
}

bool FloatingTimerWidget::isSettingsExpanded() const {
    return m_settingsDrawer && !m_settingsDrawer->isHidden();
}

void FloatingTimerWidget::setSettingsExpanded(bool expanded) {
    if (!m_settingsDrawer) return;
    if (expanded) {
        if (m_state != FloatingWidgetState::Full) {
            setWidgetState(FloatingWidgetState::Full);
        }
        if (m_taskDrawer && !m_taskDrawer->isHidden()) {
            m_taskDrawer->setVisible(false);
            m_taskDropdownBtn->setIcon(theme::makeVectorIcon(theme::VectorIconKind::ChevronDown, theme::textSecondary(), 12));
        }
        const auto& s = m_app.northStarRepo();
        m_focusSpin->setValue(s.getIntSetting(QStringLiteral("timer.focus_minutes"), 40));
        m_shortBreakSpin->setValue(s.getIntSetting(QStringLiteral("timer.short_break_minutes"), 10));
        m_longBreakSpin->setValue(s.getIntSetting(QStringLiteral("timer.long_break_minutes"), 20));
    }
    m_settingsDrawer->setVisible(expanded);
    resizeToFitContent();
}

bool FloatingTimerWidget::isTaskDrawerExpanded() const {
    return m_taskDrawer && !m_taskDrawer->isHidden();
}

void FloatingTimerWidget::setTaskDrawerExpanded(bool expanded) {
    if (!m_taskDrawer) return;
    if (expanded) {
        if (m_state != FloatingWidgetState::Full) {
            setWidgetState(FloatingWidgetState::Full);
        }
        if (m_settingsDrawer && !m_settingsDrawer->isHidden()) {
            m_settingsDrawer->setVisible(false);
        }
        rebuildTaskMenu();
    }
    m_taskDrawer->setVisible(expanded);
    m_taskDropdownBtn->setIcon(theme::makeVectorIcon(
        expanded ? theme::VectorIconKind::ChevronUp : theme::VectorIconKind::ChevronDown,
        theme::textSecondary(), 12));
    resizeToFitContent();
}

void FloatingTimerWidget::rebuildTaskMenu() {
    if (!m_taskListLayout) return;
    while (QLayoutItem* item = m_taskListLayout->takeAt(0)) {
        if (item->widget()) delete item->widget();
        delete item;
    }

    const qint64 curTaskId = m_app.timer().activeTaskId();
    auto addOption = [&](qint64 id, const QString& label, bool isInProgress) {
        auto* btn = new QPushButton(label);
        const bool selected = (id == curTaskId);
        btn->setStyleSheet(selected
            ? QStringLiteral("QPushButton { text-align:left; background:#2A2118; color:#F49A45; border:1px solid #F49A45; border-radius:6px; padding:4px 8px; font-size:12px; font-weight:700; }")
            : QStringLiteral("QPushButton { text-align:left; background:#222222; color:%1; border:1px solid #2E2E2E; border-radius:6px; padding:4px 8px; font-size:12px; } QPushButton:hover { border-color:#F49A45; }")
                  .arg(isInProgress ? QStringLiteral("#F4F4F4") : QStringLiteral("#B8B8B8")));
        connect(btn, &QPushButton::clicked, this, [this, id]() {
            m_app.timer().setActiveTask(id);
            setTaskDrawerExpanded(false);
        });
        m_taskListLayout->addWidget(btn);
    };

    addOption(0, QStringLiteral("Free Study (No task linked)"), false);
    for (const auto& t : m_app.tasks().listActiveTasks()) {
        QString prefix;
        if (t.status == TaskStatus::InProgress) prefix = QStringLiteral("● ");
        else if (t.isDailyPriority) prefix = QStringLiteral("★ ");
        addOption(t.id, prefix + t.title, t.status == TaskStatus::InProgress);
    }
}

void FloatingTimerWidget::addQuickTaskFromWidget() {
    const QString title = m_newTaskInput->text().trimmed();
    if (title.isEmpty()) return;
    Task t;
    t.title = title;
    t.status = TaskStatus::InProgress;
    t.estimatedMinutes = m_app.northStarRepo().getIntSetting(QStringLiteral("timer.focus_minutes"), 40);
    const qint64 newId = m_app.tasks().createTask(t);
    if (newId > 0) {
        m_newTaskInput->clear();
        m_app.timer().setActiveTask(newId);
        setTaskDrawerExpanded(false);
    }
}

void FloatingTimerWidget::setAlwaysOnTop(bool onTop) {
    m_alwaysOnTop = onTop;
    const bool wasVisible = isVisible();
    Qt::WindowFlags flags = Qt::Window | Qt::FramelessWindowHint | Qt::Tool;
    if (onTop) flags |= Qt::WindowStaysOnTopHint;
    setWindowFlags(flags);
    if (wasVisible) show();
}

void FloatingTimerWidget::syncFromEngine() {
    const auto& tm = m_app.timer();
    const bool isPomo = (tm.mode() == TimerMode::Pomodoro);
    const auto st = tm.runStatus();

    QString clockStr;
    if (isPomo) {
        clockStr = timeutil::formatSecondsClock(tm.remainingSeconds());
        if (tm.pomodoroPhase() == PomodoroPhase::Focus) m_modeLabel->setText(QStringLiteral("POMO"));
        else if (tm.pomodoroPhase() == PomodoroPhase::ShortBreak) m_modeLabel->setText(QStringLiteral("BREAK"));
        else m_modeLabel->setText(QStringLiteral("LONG BRK"));
    } else {
        clockStr = timeutil::formatSecondsClock(tm.elapsedSeconds());
        m_modeLabel->setText(QStringLiteral("STUDY"));
    }

    m_clockLabel->setText(clockStr);
    m_compactClockLabel->setText(clockStr);
    m_compactClockLabel->updateGeometry();

    const bool modeSwitched = (isPomo != m_ctrlIsPomo);
    if (modeSwitched) {
        if (!isPomo) {
            m_ctrlRow->removeWidget(m_stopResetBtn);
            m_ctrlRow->removeWidget(m_modeToggleBtn);
            m_swSecondaryRow->addWidget(m_stopResetBtn, 1);
            m_swSecondaryRow->addWidget(m_modeToggleBtn, 1);
            m_swSecondaryContainer->setVisible(true);
            m_fullSwStudyChip->setVisible(true);
            m_fullSwBreakChip->setVisible(true);
            m_compactBreakClockLabel->setVisible(true);
        } else {
            m_swSecondaryRow->removeWidget(m_stopResetBtn);
            m_swSecondaryRow->removeWidget(m_modeToggleBtn);
            m_ctrlRow->addWidget(m_stopResetBtn);
            m_ctrlRow->addWidget(m_modeToggleBtn);
            m_swSecondaryContainer->setVisible(false);
            m_fullSwStudyChip->setVisible(false);
            m_fullSwBreakChip->setVisible(false);
            m_compactBreakClockLabel->setVisible(false);
        }
        m_ctrlIsPomo = isPomo;
        if (m_state != FloatingWidgetState::Icon) {
            resizeToFitContent();
        }
    }

    if (!isPomo) {
        const QString breakStr = timeutil::formatSecondsClock(tm.stopwatchBreakSeconds());
        m_fullSwStudyClock->setText(clockStr);
        m_fullSwBreakClock->setText(breakStr);
        m_compactBreakClockLabel->setText(breakStr);
        m_compactBreakClockLabel->updateGeometry();

        const bool studyActive = (st == TimerRunStatus::Running);
        const bool breakActive = (st == TimerRunStatus::Paused);
        m_fullSwStudyChip->setStyleSheet(studyActive
            ? QStringLiteral("QFrame { background-color: #261C12; border: 1px solid #F49A45; border-radius: 7px; }")
            : QStringLiteral("QFrame { background-color: #1F1F1F; border: 1px solid #303030; border-radius: 7px; }"));
        m_fullSwStudyClock->setStyleSheet(studyActive
            ? QStringLiteral("color: #F4F4F4; font-size: 13px; font-weight: 700; border: none; background: transparent;")
            : QStringLiteral("color: #B0B0B0; font-size: 13px; font-weight: 700; border: none; background: transparent;"));

        m_fullSwBreakChip->setStyleSheet(breakActive
            ? QStringLiteral("QFrame { background-color: #252525; border: 1px solid #7A7A7A; border-radius: 7px; }")
            : QStringLiteral("QFrame { background-color: #1F1F1F; border: 1px solid #303030; border-radius: 7px; }"));
        m_fullSwBreakClock->setStyleSheet(breakActive
            ? QStringLiteral("color: #F4F4F4; font-size: 13px; font-weight: 700; border: none; background: transparent;")
            : QStringLiteral("color: #888888; font-size: 13px; font-weight: 700; border: none; background: transparent;"));

        m_compactClockLabel->setStyleSheet(studyActive
            ? QStringLiteral("color: #F4F4F4; font-weight: 700; font-size: 12px; background: transparent;")
            : QStringLiteral("color: #A5A5A5; font-weight: 700; font-size: 12px; background: transparent;"));
        m_compactBreakClockLabel->setStyleSheet(breakActive
            ? QStringLiteral("color: #F4F4F4; font-weight: 700; font-size: 12px; background: transparent;")
            : QStringLiteral("color: #888888; font-weight: 700; font-size: 12px; background: transparent;"));
    } else {
        m_compactClockLabel->setStyleSheet(QStringLiteral("color: #F4F4F4; font-weight: 700; font-size: 12px; background: transparent;"));
    }

    if (st == TimerRunStatus::Running) {
        m_startPauseBtn->setText(QStringLiteral("Pause"));
        m_compactPlayPauseBtn->setIcon(theme::makeVectorIcon(theme::VectorIconKind::Pause, theme::mainBackground(), 10));
        m_compactPlayPauseBtn->setToolTip(QStringLiteral("Pause Timer"));
    } else if (st == TimerRunStatus::Paused) {
        m_startPauseBtn->setText(QStringLiteral("Resume"));
        m_compactPlayPauseBtn->setIcon(theme::makeVectorIcon(theme::VectorIconKind::Play, theme::mainBackground(), 10));
        m_compactPlayPauseBtn->setToolTip(QStringLiteral("Resume Timer"));
    } else {
        m_startPauseBtn->setText(QStringLiteral("Start"));
        m_compactPlayPauseBtn->setIcon(theme::makeVectorIcon(theme::VectorIconKind::Play, theme::mainBackground(), 10));
        m_compactPlayPauseBtn->setToolTip(QStringLiteral("Start Timer"));
    }

    if (!isPomo && st != TimerRunStatus::Idle) {
        m_stopResetBtn->setText(QStringLiteral("Stop"));
    } else if (isPomo && st != TimerRunStatus::Idle && tm.pomodoroPhase() == PomodoroPhase::Focus) {
        m_stopResetBtn->setText(QStringLiteral("End Early"));
    } else {
        m_stopResetBtn->setText(QStringLiteral("Reset"));
    }
    m_modeToggleBtn->setText(isPomo ? QStringLiteral("Stopwatch") : QStringLiteral("Pomodoro"));
    m_modeToggleBtn->setEnabled(st == TimerRunStatus::Idle);

    // Dynamically expand or shrink Compact / Full widget whenever text width crosses MM:SS <-> HH:MM:SS
    if (m_state == FloatingWidgetState::Compact) {
        if (m_compactContainer->layout()) m_compactContainer->layout()->activate();
        if (m_compactContainer->sizeHint() != size()) {
            resizeToFitContent();
        }
    } else if (m_state == FloatingWidgetState::Full) {
        if (m_fullContainer->layout()) m_fullContainer->layout()->activate();
        const int desiredH = m_fullContainer->sizeHint().height();
        if (desiredH != height()) {
            resizeToFitContent();
        }
    }

    const QString taskTitle = tm.activeTaskTitle();
    m_taskLabel->setText(QStringLiteral("Task: %1").arg(taskTitle.isEmpty() ? QStringLiteral("Free Study") : taskTitle));
    if (isTaskDrawerExpanded()) {
        rebuildTaskMenu();
    }
    m_statsLabel->setText(QStringLiteral("Today: %1 | Streak: %2d")
        .arg(timeutil::formatDurationHuman(tm.todayStudySeconds()))
        .arg(m_app.streaks().currentStreak()));

    const int nextM = tm.nextStudyMilestoneMinutes();
    m_milestoneLabel->setText(nextM > 0
        ? QStringLiteral("Next milestone: %1m").arg(nextM)
        : QStringLiteral("All daily milestones reached!"));

    if (m_state == FloatingWidgetState::Icon) {
        setToolTip(QStringLiteral("%1 — %2\nClick to open full widget")
            .arg(m_modeLabel->text(), clockStr));
        update();
    } else {
        setToolTip(QString());
    }
}

void FloatingTimerWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        m_pressing = true;
        m_dragMoved = false;
        m_pressGlobalPos = event->globalPosition().toPoint();
        m_dragOffset = m_pressGlobalPos - frameGeometry().topLeft();
        event->accept();
    }
}

void FloatingTimerWidget::mouseMoveEvent(QMouseEvent* event) {
    if (m_pressing && (event->buttons() & Qt::LeftButton)) {
        const QPoint gp = event->globalPosition().toPoint();
        if (!m_dragMoved && (gp - m_pressGlobalPos).manhattanLength() >= QApplication::startDragDistance()) {
            m_dragMoved = true;
        }
        if (m_dragMoved) {
            move(gp - m_dragOffset);
        }
        event->accept();
    }
}

void FloatingTimerWidget::mouseReleaseEvent(QMouseEvent* event) {
    if (m_pressing && event->button() == Qt::LeftButton) {
        m_pressing = false;
        if (m_dragMoved) {
            m_app.northStarRepo().setSetting(QStringLiteral("widget.x"), QString::number(x()));
            m_app.northStarRepo().setSetting(QStringLiteral("widget.y"), QString::number(y()));
        } else if (m_state == FloatingWidgetState::Icon) {
            // Clicking the mere icon opens the full widget window
            setWidgetState(FloatingWidgetState::Full);
        }
        m_dragMoved = false;
        event->accept();
    }
}

void FloatingTimerWidget::closeEvent(QCloseEvent* event) {
    // Hiding the widget must NEVER pause or terminate a running timer session.
    hide();
    m_app.northStarRepo().setSetting(QStringLiteral("widget.visible"), QStringLiteral("0"));
    event->ignore();
}

void FloatingTimerWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    if (m_state == FloatingWidgetState::Icon) {
        // Mere Momentum icon (~2/3 scale: 36x36) with no buttons or outer frame box around it
        const QRectF iconRect = QRectF(rect()).adjusted(3.0, 3.0, -3.0, -3.0);
        const bool running = (m_app.timer().runStatus() == TimerRunStatus::Running);

        p.setPen(QPen(running ? theme::accentHover() : theme::border(), running ? 1.5 : 1.0));
        p.setBrush(QColor("#0E0E0E"));
        p.drawRoundedRect(iconRect, 8.0, 8.0);

        const QPointF c = iconRect.center();
        const qreal r = iconRect.width() * 0.31;
        const QRectF arcRect(c.x() - r, c.y() - r, r * 2.0, r * 2.0);
        p.setPen(QPen(QColor("#2A221A"), 2.8, Qt::SolidLine, Qt::RoundCap));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(arcRect);

        p.setPen(QPen(running ? theme::accentHover() : theme::accent(), 2.8, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(arcRect, 90 * 16, -295 * 16);

        p.setPen(Qt::NoPen);
        p.setBrush(theme::accentHover());
        p.drawEllipse(c, iconRect.width() * 0.11, iconRect.width() * 0.11);
        return;
    }

    const qreal corner = (m_state == FloatingWidgetState::Compact) ? 9.0 : 12.0;
    p.setPen(QPen(m_app.timer().runStatus() == TimerRunStatus::Running ? theme::accent() : theme::border(), 1.5));
    p.setBrush(QColor("#141414"));
    p.drawRoundedRect(QRectF(rect()).adjusted(1.0, 1.0, -1.0, -1.0), corner, corner);
}

} // namespace momentum
