#include "MainWindow.h"
#include "../analytics/AnalyticsPage.h"
#include "../boards/BoardsPage.h"
#include "../dashboard/DashboardPage.h"
#include "../logs/LogsPage.h"
#include "../onboarding/NorthStarDialog.h"
#include "../pomodoro/PomodoroPage.h"
#include "../rewards/RewardsPage.h"
#include "../settings/SettingsPage.h"
#include "../../core/Theme.h"
#include "../../utils/SoundPlayer.h"
#include "../../widgets/FloatingTimerWidget.h"
#include "../../widgets/TrayController.h"

#include <QApplication>
#include <QCloseEvent>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QShortcut>
#include <QStackedWidget>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

namespace momentum {

MainWindow::MainWindow(ApplicationController& app, QWidget* parent)
    : QMainWindow(parent), m_app(app) {
    setWindowTitle(QStringLiteral("Momentum — Build trust through action."));
    setWindowIcon(QIcon(QStringLiteral(":/icons/momentum.png")));
    setMinimumSize(1020, 680);
    resize(1240, 800);
    theme::applyDarkTitleBar(this);

    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(16, 12, 16, 12);
    root->setSpacing(12);

    // Top Navigation & HUD Strip
    auto* topBar = new QHBoxLayout();
    topBar->setSpacing(12);

    // Brand / Dashboard home pill
    auto* brandBtn = new QPushButton(QStringLiteral("MOMENTUM"));
    brandBtn->setObjectName(QStringLiteral("NavPill"));
    brandBtn->setStyleSheet(QStringLiteral("font-weight: 800; letter-spacing: 1.5px;"));
    connect(brandBtn, &QPushButton::clicked, this, [this]() { navigateTo(QStringLiteral("dashboard")); });
    m_navButtons.insert(QStringLiteral("dashboard"), brandBtn);
    topBar->addWidget(brandBtn);

    // Rounded Segmented Navigation Bar (5 Primary Destinations)
    auto* navFrame = new QFrame();
    navFrame->setObjectName(QStringLiteral("NavContainer"));
    auto* navLay = new QHBoxLayout(navFrame);
    navLay->setContentsMargins(6, 4, 6, 4);
    navLay->setSpacing(4);

    struct NavDef { const char* key; const char* label; };
    const NavDef navs[] = {
        {"boards", "Boards"},
        {"pomodoro", "Pomodoro"},
        {"analytics", "Analytics"},
        {"logs", "Logs"},
        {"rewards", "Rewards"},
        {"settings", "Settings"}
    };
    for (const auto& n : navs) {
        const QString key = QString::fromUtf8(n.key);
        auto* btn = new QPushButton(QString::fromUtf8(n.label));
        btn->setObjectName(QStringLiteral("NavPill"));
        connect(btn, &QPushButton::clicked, this, [this, key]() { navigateTo(key); });
        m_navButtons.insert(key, btn);
        navLay->addWidget(btn);
    }
    topBar->addWidget(navFrame);
    topBar->addStretch();

    // Right compact HUD + subtle controls
    m_hudSummaryLabel = new QLabel();
    m_hudSummaryLabel->setStyleSheet(QStringLiteral("color:#A5A5A5; font-size:12.5px; font-weight:600; padding:0 6px;"));

    auto* nsBtn = new QPushButton(QStringLiteral("North Star"));
    nsBtn->setObjectName(QStringLiteral("GhostButton"));
    connect(nsBtn, &QPushButton::clicked, this, [this]() { openNorthStarDialog(false); });

    auto* floatBtn = new QPushButton(QStringLiteral("Mini Timer"));
    connect(floatBtn, &QPushButton::clicked, this, &MainWindow::toggleFloatingWidget);

    auto* exitBtn = new QPushButton(QStringLiteral("Exit"));
    exitBtn->setObjectName(QStringLiteral("GhostButton"));
    exitBtn->setToolTip(QStringLiteral("Quit Momentum completely"));
    connect(exitBtn, &QPushButton::clicked, this, &MainWindow::forceExit);

    topBar->addWidget(m_hudSummaryLabel);
    topBar->addWidget(nsBtn);
    topBar->addWidget(floatBtn);
    topBar->addWidget(exitBtn);
    root->addLayout(topBar);

    // Inline positive notification toast (hidden unless triggered)
    m_toastLabel = new QLabel();
    m_toastLabel->setObjectName(QStringLiteral("ElevatedCard"));
    m_toastLabel->setStyleSheet(QStringLiteral("background:#1E1710; border:1px solid #F49A45; border-radius:10px; padding:10px 14px; color:#F4F4F4; font-weight:600;"));
    m_toastLabel->setWordWrap(true);
    m_toastLabel->setVisible(false);
    root->addWidget(m_toastLabel);

    // Stacked pages
    m_stack = new QStackedWidget(this);
    m_dashboardPage = new DashboardPage(m_app);
    m_boardsPage = new BoardsPage(m_app);
    m_pomodoroPage = new PomodoroPage(m_app);
    m_analyticsPage = new AnalyticsPage(m_app);
    m_logsPage = new LogsPage(m_app);
    m_rewardsPage = new RewardsPage(m_app);
    m_settingsPage = new SettingsPage(m_app);

    m_stack->addWidget(m_dashboardPage);
    m_stack->addWidget(m_boardsPage);
    m_stack->addWidget(m_pomodoroPage);
    m_stack->addWidget(m_analyticsPage);
    m_stack->addWidget(m_logsPage);
    m_stack->addWidget(m_rewardsPage);
    m_stack->addWidget(m_settingsPage);
    root->addWidget(m_stack, 1);

    setCentralWidget(central);

    // Floating Always-on-top Widget & System Tray
    m_floatingWidget = new FloatingTimerWidget(m_app);
    m_tray = new TrayController(m_app, this);

    connect(m_dashboardPage, &DashboardPage::navigateRequested, this, &MainWindow::navigateTo);
    connect(m_dashboardPage, &DashboardPage::openNorthStarRequested, this, [this]() { openNorthStarDialog(false); });
    connect(m_dashboardPage, &DashboardPage::openDistractionDialogRequested, this, &MainWindow::openDistractionCaptureDialog);
    connect(m_dashboardPage, &DashboardPage::toggleFloatingWidgetRequested, this, &MainWindow::toggleFloatingWidget);
    connect(m_pomodoroPage, &PomodoroPage::openDistractionDialogRequested, this, &MainWindow::openDistractionCaptureDialog);
    connect(m_settingsPage, &SettingsPage::openNorthStarRequested, this, [this]() { openNorthStarDialog(false); });
    connect(m_settingsPage, &SettingsPage::floatingSettingsChanged, m_floatingWidget, &FloatingTimerWidget::applySavedPreferences);

    connect(m_floatingWidget, &FloatingTimerWidget::openMainWindowRequested, this, [this]() {
        showNormal();
        raise();
        activateWindow();
    });
    connect(m_floatingWidget, &FloatingTimerWidget::captureDistractionRequested, this, &MainWindow::openDistractionCaptureDialog);

    connect(m_tray, &TrayController::showMainWindowRequested, this, [this]() {
        showNormal();
        raise();
        activateWindow();
    });
    connect(m_tray, &TrayController::toggleFloatingWidgetRequested, this, &MainWindow::toggleFloatingWidget);
    connect(m_tray, &TrayController::captureDistractionRequested, this, &MainWindow::openDistractionCaptureDialog);
    connect(m_tray, &TrayController::exitRequested, this, &MainWindow::forceExit);

    connect(&m_app, &ApplicationController::dataChanged, this, &MainWindow::updateHud);
    connect(&m_app, &ApplicationController::reminderTriggered, this, &MainWindow::showReminderToast);
    connect(&m_app.timer(), &TimerEngine::phaseCompleted, this, [this](PomodoroPhase completedPhase) {
        if (completedPhase == PomodoroPhase::Focus &&
            m_app.northStarRepo().getBoolSetting(QStringLiteral("timer.completion_sound"), true)) {
            sound::playPomodoroComplete();
        }
    });

    // Shortcut Ctrl+Shift+D for distraction capture
    auto* distShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+D")), this);
    connect(distShortcut, &QShortcut::activated, this, &MainWindow::openDistractionCaptureDialog);

    navigateTo(QStringLiteral("dashboard"));
    updateHud();

    if (m_app.northStarRepo().getBoolSetting(QStringLiteral("widget.visible"), false)) {
        m_floatingWidget->show();
    }

    // First-launch North Star onboarding (non-blocking after window appears)
    if (!m_app.northStarRepo().getBoolSetting(QStringLiteral("onboarding.completed"), false)) {
        QTimer::singleShot(300, this, [this]() {
            openNorthStarDialog(true);
        });
    }
}

MainWindow::~MainWindow() {
    delete m_floatingWidget;
}

void MainWindow::navigateTo(const QString& destination) {
    QWidget* target = m_dashboardPage;
    if (destination == QLatin1String("boards")) target = m_boardsPage;
    else if (destination == QLatin1String("pomodoro")) target = m_pomodoroPage;
    else if (destination == QLatin1String("analytics")) target = m_analyticsPage;
    else if (destination == QLatin1String("logs")) target = m_logsPage;
    else if (destination == QLatin1String("rewards")) target = m_rewardsPage;
    else if (destination == QLatin1String("settings")) target = m_settingsPage;

    m_stack->setCurrentWidget(target);

    for (auto it = m_navButtons.begin(); it != m_navButtons.end(); ++it) {
        it.value()->setProperty("active", it.key() == destination);
        it.value()->style()->unpolish(it.value());
        it.value()->style()->polish(it.value());
    }

    if (target == m_dashboardPage) m_dashboardPage->refresh();
    else if (target == m_boardsPage) m_boardsPage->refresh();
    else if (target == m_pomodoroPage) m_pomodoroPage->refresh();
    else if (target == m_analyticsPage) m_analyticsPage->refresh();
    else if (target == m_logsPage) m_logsPage->refresh();
    else if (target == m_rewardsPage) m_rewardsPage->refresh();
    else if (target == m_settingsPage) m_settingsPage->loadFromConfig();
}

void MainWindow::toggleFloatingWidget() {
    if (m_floatingWidget->isVisible()) {
        m_floatingWidget->hide();
        m_app.northStarRepo().setSetting(QStringLiteral("widget.visible"), QStringLiteral("0"));
    } else {
        m_floatingWidget->syncFromEngine();
        m_floatingWidget->show();
        m_floatingWidget->raise();
        m_app.northStarRepo().setSetting(QStringLiteral("widget.visible"), QStringLiteral("1"));
    }
}

void MainWindow::openDistractionCaptureDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Capture Distraction Thought"));
    theme::applyDarkTitleBar(&dlg);
    dlg.resize(440, 180);
    auto* lay = new QFormLayout(&dlg);

    auto* catBox = new QComboBox();
    catBox->addItems({
        QStringLiteral("Social media"),
        QStringLiteral("YouTube/video"),
        QStringLiteral("Unrelated research"),
        QStringLiteral("Random thought"),
        QStringLiteral("Personal errand"),
        QStringLiteral("Other")
    });
    auto* descEd = new QLineEdit();
    descEd->setPlaceholderText(QStringLiteral("Note it here and return immediately to focus..."));

    lay->addRow(QStringLiteral("Category:"), catBox);
    lay->addRow(QStringLiteral("Thought / Trigger:"), descEd);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addRow(btns);

    if (dlg.exec() == QDialog::Accepted && !descEd->text().trimmed().isEmpty()) {
        m_app.timer().captureDistraction(catBox->currentText(), descEd->text());
    }
}

void MainWindow::openNorthStarDialog(bool isOnboarding) {
    NorthStarDialog dlg(m_app, isOnboarding, this);
    dlg.exec();
    m_dashboardPage->refresh();
}

void MainWindow::forceExit() {
    m_forceExit = true;
    m_app.timer().forcePersistState();
    QApplication::quit();
}

void MainWindow::closeEvent(QCloseEvent* event) {
    m_app.timer().forcePersistState();
    const bool minToTray = m_app.northStarRepo().getBoolSetting(QStringLiteral("widget.minimize_to_tray"), true);
    if (!m_forceExit && minToTray && m_tray && m_tray->isAvailable()) {
        hide();
        m_tray->showMessage(QStringLiteral("Momentum"), QStringLiteral("Momentum is running in the system tray. Timer state remains active."));
        event->ignore();
        return;
    }
    event->accept();
}

void MainWindow::updateHud() {
    const auto prog = m_app.gamification().currentProgression();
    m_hudSummaryLabel->setText(QStringLiteral("%1d streak  ·  %2 MP")
        .arg(m_app.streaks().currentStreak())
        .arg(prog.mpBalance));
}

void MainWindow::showReminderToast(const QString& title, const QString& message) {
    m_toastLabel->setText(QStringLiteral("★ %1 — %2").arg(title, message));
    m_toastLabel->setVisible(true);
    if (m_tray && m_tray->isAvailable()) {
        m_tray->showMessage(title, message);
    }
    QTimer::singleShot(9000, m_toastLabel, [lbl = m_toastLabel]() {
        lbl->setVisible(false);
    });
}

} // namespace momentum
