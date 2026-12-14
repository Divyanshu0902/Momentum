#include "AnalyticsPage.h"
#include "../components/SmoothAreaChartWidget.h"
#include "../components/StreakCalendarWidget.h"
#include "../../utils/TimeUtils.h"

#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStyle>
#include <QTableWidget>
#include <QVBoxLayout>

namespace momentum {

AnalyticsPage::AnalyticsPage(ApplicationController& app, QWidget* parent)
    : QWidget(parent), m_app(app) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(12);

    // Top Header: Section Menu + Range Controls
    auto* header = new QHBoxLayout();
    header->setSpacing(12);

    auto* title = new QLabel(QStringLiteral("Analytics"));
    title->setObjectName(QStringLiteral("SectionTitle"));
    header->addWidget(title);

    // Segmented Sub-Menu for Analytics sections (avoids stacking everything onto 1 screen)
    auto* menuFrame = new QFrame();
    menuFrame->setStyleSheet(QStringLiteral("background:#131313; border:1px solid #2A2A2A; border-radius:10px;"));
    auto* menuLay = new QHBoxLayout(menuFrame);
    menuLay->setContentsMargins(4, 3, 4, 3);
    menuLay->setSpacing(2);

    struct SecDef { const char* key; const char* label; };
    const SecDef sections[] = {
        {"graph", "Overview Graph"},
        {"metrics", "Metrics"},
        {"calendar", "Streak Calendar"},
        {"records", "Personal Records"},
        {"timeline", "Timeline"}
    };
    for (const auto& sec : sections) {
        const QString key = QString::fromUtf8(sec.key);
        auto* btn = new QPushButton(QString::fromUtf8(sec.label));
        btn->setObjectName(QStringLiteral("SegmentPill"));
        connect(btn, &QPushButton::clicked, this, [this, key]() { switchSection(key); });
        m_sectionBtns.insert(key, btn);
        menuLay->addWidget(btn);
    }
    header->addWidget(menuFrame);
    header->addStretch();

    // Range & Metric Toolbar (shown on Graph and Metrics sections)
    m_rangeToolbar = new QWidget();
    auto* rtLay = new QHBoxLayout(m_rangeToolbar);
    rtLay->setContentsMargins(0, 0, 0, 0);
    rtLay->setSpacing(6);

    m_dayBtn = new QPushButton(QStringLiteral("Day"));
    m_weekBtn = new QPushButton(QStringLiteral("Week"));
    m_monthBtn = new QPushButton(QStringLiteral("Month"));
    m_yearBtn = new QPushButton(QStringLiteral("Year"));
    m_lifetimeBtn = new QPushButton(QStringLiteral("Lifetime"));

    auto setRange = [this](AnalyticsRange r) {
        m_range = r;
        refresh();
    };
    connect(m_dayBtn, &QPushButton::clicked, this, [setRange]() { setRange(AnalyticsRange::Day); });
    connect(m_weekBtn, &QPushButton::clicked, this, [setRange]() { setRange(AnalyticsRange::Week); });
    connect(m_monthBtn, &QPushButton::clicked, this, [setRange]() { setRange(AnalyticsRange::Month); });
    connect(m_yearBtn, &QPushButton::clicked, this, [setRange]() { setRange(AnalyticsRange::Year); });
    connect(m_lifetimeBtn, &QPushButton::clicked, this, [setRange]() { setRange(AnalyticsRange::Lifetime); });

    m_metricCombo = new QComboBox();
    m_metricCombo->addItem(QStringLiteral("Hours Studied"), static_cast<int>(AnalyticsMetric::HoursStudied));
    m_metricCombo->addItem(QStringLiteral("Completed Sessions"), static_cast<int>(AnalyticsMetric::CompletedSessions));
    m_metricCombo->addItem(QStringLiteral("Tasks Completed"), static_cast<int>(AnalyticsMetric::TasksCompleted));
    m_metricCombo->addItem(QStringLiteral("Commitment Completion %"), static_cast<int>(AnalyticsMetric::CommitmentCompletionPct));
    connect(m_metricCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
        m_metric = static_cast<AnalyticsMetric>(m_metricCombo->itemData(idx).toInt());
        refresh();
    });

    rtLay->addWidget(m_dayBtn);
    rtLay->addWidget(m_weekBtn);
    rtLay->addWidget(m_monthBtn);
    rtLay->addWidget(m_yearBtn);
    rtLay->addWidget(m_lifetimeBtn);
    rtLay->addWidget(m_metricCombo);
    header->addWidget(m_rangeToolbar);

    root->addLayout(header);

    // Stacked Section Pages
    m_sectionStack = new QStackedWidget(this);

    auto makeMetricCard = [](const QString& label, QLabel*& valOut) {
        auto* card = new QFrame();
        card->setObjectName(QStringLiteral("Card"));
        auto* cl = new QVBoxLayout(card);
        cl->setContentsMargins(16, 14, 16, 14);
        cl->setSpacing(6);
        auto* l = new QLabel(label);
        l->setObjectName(QStringLiteral("MutedText"));
        valOut = new QLabel(QStringLiteral("0"));
        valOut->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: 700; color: #F4F4F4;"));
        cl->addWidget(l);
        cl->addWidget(valOut);
        return card;
    };

    // ==================== SECTION 1: OVERVIEW GRAPH ====================
    auto* graphPage = new QWidget();
    auto* graphLay = new QVBoxLayout(graphPage);
    graphLay->setContentsMargins(0, 0, 0, 0);
    graphLay->setSpacing(14);

    m_chart = new SmoothAreaChartWidget();
    m_chart->setMinimumHeight(320);
    graphLay->addWidget(m_chart, 1);

    auto* ovStrip = new QHBoxLayout();
    ovStrip->setSpacing(12);
    ovStrip->addWidget(makeMetricCard(QStringLiteral("Total Studied"), m_ovTotalTimeLbl));
    ovStrip->addWidget(makeMetricCard(QStringLiteral("Completed Sessions"), m_ovSessionsLbl));
    ovStrip->addWidget(makeMetricCard(QStringLiteral("Tasks Completed"), m_ovTasksLbl));
    ovStrip->addWidget(makeMetricCard(QStringLiteral("Current Streak"), m_ovStreakLbl));
    graphLay->addLayout(ovStrip);
    m_sectionStack->addWidget(graphPage);

    // ==================== SECTION 2: METRICS BREAKDOWN ====================
    auto* metricsPage = new QWidget();
    auto* metricsLay = new QVBoxLayout(metricsPage);
    metricsLay->setContentsMargins(0, 4, 0, 0);
    metricsLay->setSpacing(14);

    auto* mSub = new QLabel(QStringLiteral("Detailed Breakdown for Selected Range"));
    mSub->setObjectName(QStringLiteral("SecondaryText"));
    metricsLay->addWidget(mSub);

    auto* metricsGrid = new QGridLayout();
    metricsGrid->setSpacing(12);
    metricsGrid->addWidget(makeMetricCard(QStringLiteral("Total Focused Time"), m_totalTimeLbl), 0, 0);
    metricsGrid->addWidget(makeMetricCard(QStringLiteral("Pomodoro Sessions"), m_pomoCountLbl), 0, 1);
    metricsGrid->addWidget(makeMetricCard(QStringLiteral("Stopwatch Sessions"), m_swCountLbl), 0, 2);
    metricsGrid->addWidget(makeMetricCard(QStringLiteral("Tasks Completed"), m_tasksDoneLbl), 0, 3);
    metricsGrid->addWidget(makeMetricCard(QStringLiteral("Avg Session Duration"), m_avgSessLbl), 0, 4);
    metricsGrid->addWidget(makeMetricCard(QStringLiteral("Distraction Entries"), m_distractLbl), 1, 0);
    metricsGrid->addWidget(makeMetricCard(QStringLiteral("Commitment Rate"), m_commitRateLbl), 1, 1);
    metricsGrid->addWidget(makeMetricCard(QStringLiteral("Current Streak"), m_streakLbl), 1, 2);
    metricsGrid->addWidget(makeMetricCard(QStringLiteral("MP Earned"), m_mpEarnedLbl), 1, 3);
    metricsGrid->addWidget(makeMetricCard(QStringLiteral("XP Earned"), m_xpEarnedLbl), 1, 4);
    metricsLay->addLayout(metricsGrid);
    metricsLay->addStretch();
    m_sectionStack->addWidget(metricsPage);

    // ==================== SECTION 3: STREAK CALENDAR ====================
    auto* calPage = new QFrame();
    calPage->setObjectName(QStringLiteral("Card"));
    auto* calLay = new QVBoxLayout(calPage);
    calLay->setContentsMargins(18, 16, 18, 16);
    calLay->setSpacing(12);
    auto* calTitle = new QLabel(QStringLiteral("35-Day Consistency Calendar (Local Time)"));
    calTitle->setObjectName(QStringLiteral("CardTitle"));
    auto* calLegend = new QLabel(QStringLiteral("Orange: Qualifying Streak Day  ·  Green: Scheduled Rest / Emergency Pause  ·  Dark Amber: Partial Activity"));
    calLegend->setObjectName(QStringLiteral("SecondaryText"));
    m_calendar = new StreakCalendarWidget();
    m_calendar->setMinimumHeight(260);
    calLay->addWidget(calTitle);
    calLay->addWidget(calLegend);
    calLay->addWidget(m_calendar, 1);
    m_sectionStack->addWidget(calPage);

    // ==================== SECTION 4: PERSONAL RECORDS ====================
    auto* recPage = new QWidget();
    auto* recLay = new QVBoxLayout(recPage);
    recLay->setContentsMargins(0, 0, 0, 0);
    m_recordsTable = new QTableWidget(0, 4);
    m_recordsTable->setHorizontalHeaderLabels({QStringLiteral("Record"), QStringLiteral("Current"), QStringLiteral("Previous"), QStringLiteral("Date Achieved")});
    m_recordsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_recordsTable->verticalHeader()->setVisible(false);
    m_recordsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    recLay->addWidget(m_recordsTable, 1);
    m_sectionStack->addWidget(recPage);

    // ==================== SECTION 5: MOMENTUM TIMELINE ====================
    auto* tlPage = new QWidget();
    auto* tlLay = new QVBoxLayout(tlPage);
    tlLay->setContentsMargins(0, 0, 0, 0);
    tlLay->setSpacing(10);
    auto* tlTop = new QHBoxLayout();
    auto* tlLbl = new QLabel(QStringLiteral("Filter Milestones:"));
    m_timelineFilter = new QComboBox();
    m_timelineFilter->addItems({
        QStringLiteral("All"),
        QStringLiteral("Focus"),
        QStringLiteral("Achievements"),
        QStringLiteral("Streaks"),
        QStringLiteral("Boss battles"),
        QStringLiteral("Personal records")
    });
    connect(m_timelineFilter, &QComboBox::currentTextChanged, this, &AnalyticsPage::refresh);
    tlTop->addWidget(tlLbl);
    tlTop->addWidget(m_timelineFilter);
    tlTop->addStretch();
    tlLay->addLayout(tlTop);

    auto* tlContainer = new QWidget();
    m_timelineLayout = new QVBoxLayout(tlContainer);
    m_timelineLayout->setSpacing(8);
    auto* tlScroll = new QScrollArea();
    tlScroll->setWidgetResizable(true);
    tlScroll->setWidget(tlContainer);
    tlLay->addWidget(tlScroll, 1);
    m_sectionStack->addWidget(tlPage);

    root->addWidget(m_sectionStack, 1);

    connect(&m_app, &ApplicationController::dataChanged, this, &AnalyticsPage::refresh);
    switchSection(QStringLiteral("graph"));
    refresh();
}

void AnalyticsPage::switchSection(const QString& sectionKey) {
    m_activeSection = sectionKey;
    int idx = 0;
    if (sectionKey == QLatin1String("metrics")) idx = 1;
    else if (sectionKey == QLatin1String("calendar")) idx = 2;
    else if (sectionKey == QLatin1String("records")) idx = 3;
    else if (sectionKey == QLatin1String("timeline")) idx = 4;

    m_sectionStack->setCurrentIndex(idx);
    m_rangeToolbar->setVisible(idx == 0 || idx == 1);
    m_metricCombo->setVisible(idx == 0);

    for (auto it = m_sectionBtns.begin(); it != m_sectionBtns.end(); ++it) {
        it.value()->setProperty("active", it.key() == sectionKey);
        it.value()->style()->unpolish(it.value());
        it.value()->style()->polish(it.value());
    }
}

void AnalyticsPage::refresh() {
    auto updateRangeBtn = [](QPushButton* b, bool active) {
        b->setObjectName(active ? QStringLiteral("PrimaryButton") : QString());
        b->style()->unpolish(b);
        b->style()->polish(b);
    };
    updateRangeBtn(m_dayBtn, m_range == AnalyticsRange::Day);
    updateRangeBtn(m_weekBtn, m_range == AnalyticsRange::Week);
    updateRangeBtn(m_monthBtn, m_range == AnalyticsRange::Month);
    updateRangeBtn(m_yearBtn, m_range == AnalyticsRange::Year);
    updateRangeBtn(m_lifetimeBtn, m_range == AnalyticsRange::Lifetime);

    QString unit = QStringLiteral("hrs");
    if (m_metric == AnalyticsMetric::CompletedSessions) unit = QStringLiteral("sessions");
    else if (m_metric == AnalyticsMetric::TasksCompleted) unit = QStringLiteral("tasks");
    else if (m_metric == AnalyticsMetric::CommitmentCompletionPct) unit = QStringLiteral("%");

    m_chart->setData(m_app.analytics().buildSeries(m_range, m_metric), unit);

    const auto sum = m_app.analytics().buildSummary(m_range);
    const QString formattedTotal = timeutil::formatDurationHuman(sum.totalFocusedSeconds);
    const int totalSessions = sum.pomodoroSessions + sum.stopwatchSessions;

    m_ovTotalTimeLbl->setText(formattedTotal);
    m_ovSessionsLbl->setText(QString::number(totalSessions));
    m_ovTasksLbl->setText(QString::number(sum.tasksCompleted));
    m_ovStreakLbl->setText(QStringLiteral("%1d").arg(sum.currentStreak));

    m_totalTimeLbl->setText(formattedTotal);
    m_pomoCountLbl->setText(QString::number(sum.pomodoroSessions));
    m_swCountLbl->setText(QString::number(sum.stopwatchSessions));
    m_tasksDoneLbl->setText(QString::number(sum.tasksCompleted));
    m_avgSessLbl->setText(QStringLiteral("%1m").arg(sum.averageSessionMinutes, 0, 'f', 1));
    m_distractLbl->setText(QString::number(sum.distractionEntries));
    m_commitRateLbl->setText(QStringLiteral("%1%").arg(qRound(sum.commitmentCompletionRate)));
    m_streakLbl->setText(QStringLiteral("%1d (Best %2d)").arg(sum.currentStreak).arg(sum.longestStreak));
    m_mpEarnedLbl->setText(QStringLiteral("+%1 MP").arg(sum.mpEarned));
    m_xpEarnedLbl->setText(QStringLiteral("+%1 XP").arg(sum.xpEarned));

    m_calendar->setRecords(m_app.analytics().buildStreakCalendar(35));

    const auto recs = m_app.records().listRecords();
    m_recordsTable->setRowCount(recs.size());
    for (int i = 0; i < recs.size(); ++i) {
        const auto& r = recs[i];
        const QString title = r.isNew ? (r.title + QStringLiteral(" [NEW]")) : r.title;
        const QString cur = r.recordDate.isEmpty() ? QStringLiteral("—") : QStringLiteral("%1 %2").arg(r.currentValue, 0, 'f', 1).arg(r.unit);
        const QString prev = r.previousValue > 0 ? QStringLiteral("%1 %2").arg(r.previousValue, 0, 'f', 1).arg(r.unit) : QStringLiteral("—");
        m_recordsTable->setItem(i, 0, new QTableWidgetItem(title));
        m_recordsTable->setItem(i, 1, new QTableWidgetItem(cur));
        m_recordsTable->setItem(i, 2, new QTableWidgetItem(prev));
        m_recordsTable->setItem(i, 3, new QTableWidgetItem(r.recordDate.isEmpty() ? QStringLiteral("Not yet set") : r.recordDate));
    }

    while (QLayoutItem* item = m_timelineLayout->takeAt(0)) {
        if (item->widget()) delete item->widget();
        delete item;
    }
    const auto events = m_app.progressionRepo().listTimelineEvents(m_timelineFilter->currentText());
    if (events.isEmpty()) {
        auto* empty = new QLabel(QStringLiteral("No timeline milestones recorded yet. Real milestones appear here as you progress."));
        empty->setObjectName(QStringLiteral("MutedText"));
        m_timelineLayout->addWidget(empty);
    }
    for (const auto& ev : events) {
        auto* card = new QFrame();
        card->setObjectName(QStringLiteral("ElevatedCard"));
        auto* cl = new QHBoxLayout(card);
        cl->setContentsMargins(12, 8, 12, 8);
        auto* badge = new QLabel(QStringLiteral("[%1]").arg(ev.category));
        badge->setObjectName(QStringLiteral("AccentText"));
        auto* txt = new QLabel(QStringLiteral("<b>%1</b> — %2").arg(ev.title.toHtmlEscaped(), ev.description.toHtmlEscaped()));
        txt->setWordWrap(true);
        auto* when = new QLabel(timeutil::utcIsoToLocalDisplay(ev.occurredAtUtc, QStringLiteral("yyyy-MM-dd hh:mm")));
        when->setObjectName(QStringLiteral("MutedText"));
        cl->addWidget(badge);
        cl->addWidget(txt, 1);
        cl->addWidget(when);
        m_timelineLayout->addWidget(card);
    }
    m_timelineLayout->addStretch();
}

} // namespace momentum
