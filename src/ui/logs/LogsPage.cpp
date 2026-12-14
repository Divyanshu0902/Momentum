#include "LogsPage.h"
#include "../../core/Theme.h"
#include "../../utils/TimeUtils.h"

#include <QComboBox>
#include <QDate>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>

namespace momentum {

LogsPage::LogsPage(ApplicationController& app, QWidget* parent)
    : QWidget(parent), m_app(app) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(12);

    auto* header = new QHBoxLayout();
    auto* title = new QLabel(QStringLiteral("Logs"));
    title->setObjectName(QStringLiteral("SectionTitle"));
    auto* sub = new QLabel(QStringLiteral("Chronological session history across Pomodoro and Stopwatch timers"));
    sub->setObjectName(QStringLiteral("SecondaryText"));

    auto* manualBtn = new QPushButton(QStringLiteral("+ Log Manual Study"));
    manualBtn->setObjectName(QStringLiteral("PrimaryButton"));
    connect(manualBtn, &QPushButton::clicked, this, &LogsPage::openManualEntryDialog);

    header->addWidget(title);
    header->addSpacing(12);
    header->addWidget(sub, 0, Qt::AlignVCenter);
    header->addStretch();
    header->addWidget(manualBtn);
    root->addLayout(header);

    // Extensible Logs container (currently Session Logs; ready for additional log tabs later)
    auto* tabs = new QTabWidget(this);

    auto* sessionTab = new QWidget();
    auto* sessLay = new QVBoxLayout(sessionTab);
    sessLay->setContentsMargins(12, 12, 12, 12);
    sessLay->setSpacing(10);

    // Filter toolbar
    auto* filterRow = new QHBoxLayout();
    filterRow->setSpacing(10);

    m_typeFilter = new QComboBox();
    m_typeFilter->addItems({
        QStringLiteral("All Sessions"),
        QStringLiteral("Pomodoro Focus"),
        QStringLiteral("Breaks"),
        QStringLiteral("Stopwatch"),
        QStringLiteral("Manual Entries")
    });
    connect(m_typeFilter, &QComboBox::currentTextChanged, this, &LogsPage::refresh);

    m_searchInput = new QLineEdit();
    m_searchInput->setPlaceholderText(QStringLiteral("Search by task or notes..."));
    connect(m_searchInput, &QLineEdit::textChanged, this, &LogsPage::refresh);

    m_summaryLabel = new QLabel();
    m_summaryLabel->setObjectName(QStringLiteral("SecondaryText"));

    filterRow->addWidget(m_typeFilter);
    filterRow->addWidget(m_searchInput, 1);
    filterRow->addWidget(m_summaryLabel);
    sessLay->addLayout(filterRow);

    m_sessionsTable = new QTableWidget(0, 7);
    m_sessionsTable->setHorizontalHeaderLabels({
        QStringLiteral("Date"),
        QStringLiteral("Time"),
        QStringLiteral("Study"),
        QStringLiteral("Break"),
        QStringLiteral("Timer Type"),
        QStringLiteral("Task"),
        QStringLiteral("Status / Notes")
    });
    m_sessionsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_sessionsTable->horizontalHeader()->setStretchLastSection(true);
    m_sessionsTable->setColumnWidth(0, 96);
    m_sessionsTable->setColumnWidth(1, 235);
    m_sessionsTable->setColumnWidth(2, 82);
    m_sessionsTable->setColumnWidth(3, 82);
    m_sessionsTable->setColumnWidth(4, 125);
    m_sessionsTable->setColumnWidth(5, 200);
    m_sessionsTable->verticalHeader()->setVisible(false);
    m_sessionsTable->setAlternatingRowColors(true);
    m_sessionsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_sessionsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    sessLay->addWidget(m_sessionsTable, 1);

    tabs->addTab(sessionTab, QStringLiteral("Session Logs"));
    root->addWidget(tabs, 1);

    connect(&m_app, &ApplicationController::dataChanged, this, &LogsPage::refresh);
    refresh();
}

void LogsPage::refresh() {
    auto formatLogDate = [](const QString& isoDate) -> QString {
        const QDate d = QDate::fromString(isoDate, Qt::ISODate);
        if (!d.isValid()) return isoDate;
        return QLocale::c().toString(d, QStringLiteral("d MMM ''yy"));
    };

    auto formatSpanParen = [](qint64 spanSec) -> QString {
        if (spanSec < 0) spanSec = 0;
        if (spanSec < 60) {
            return QStringLiteral("%1s").arg(spanSec);
        }
        const qint64 totalMins = qMax<qint64>(1, qRound(static_cast<double>(spanSec) / 60.0));
        if (totalMins < 60) {
            return QStringLiteral("%1 %2").arg(totalMins).arg(totalMins == 1 ? QStringLiteral("min") : QStringLiteral("mins"));
        }
        const qint64 hrs = totalMins / 60;
        const qint64 remMins = totalMins % 60;
        const QString hrUnit = (hrs == 1) ? QStringLiteral("hr") : QStringLiteral("hrs");
        if (remMins == 0) {
            return QStringLiteral("%1 %2").arg(hrs).arg(hrUnit);
        }
        return QStringLiteral("%1 %2 %3 %4")
            .arg(hrs).arg(hrUnit)
            .arg(remMins).arg(remMins == 1 ? QStringLiteral("min") : QStringLiteral("mins"));
    };

    auto formatTimeRange = [&](const QString& startUtc, const QString& endUtc, int fallbackSec) -> QString {
        const QDateTime startDt = timeutil::fromUtcIso(startUtc).toLocalTime();
        const QDateTime endDt = timeutil::fromUtcIso(endUtc).toLocalTime();
        const QString sStr = startDt.isValid() ? QLocale::c().toString(startDt.time(), QStringLiteral("hh:mm AP")) : QStringLiteral("--");
        const QString eStr = endDt.isValid() ? QLocale::c().toString(endDt.time(), QStringLiteral("hh:mm AP")) : QStringLiteral("--");
        qint64 spanSec = static_cast<qint64>(fallbackSec);
        if (startDt.isValid() && endDt.isValid() && endDt >= startDt) {
            spanSec = startDt.secsTo(endDt);
            if (spanSec >= 60) {
                const qint64 endpointMins = startDt.date().daysTo(endDt.date()) * 1440
                    + ((endDt.time().hour() * 60 + endDt.time().minute()) - (startDt.time().hour() * 60 + startDt.time().minute()));
                if (endpointMins >= 1) {
                    spanSec = endpointMins * 60;
                }
            }
        }
        return QStringLiteral("%1 - %2 (%3)").arg(sStr, eStr, formatSpanParen(spanSec));
    };

    struct LogRow {
        QString rawDate;
        QString displayDate;
        QString timeRange;
        QString timerType;
        QString categoryKey;
        QString taskName;
        int studySeconds;
        int breakSeconds;
        QString statusNotes;
        QString sortUtc;
        bool isBreak;
    };

    QList<LogRow> rows;
    const auto focusList = m_app.sessions().listRecentFocusSessions(500);
    for (const auto& f : focusList) {
        LogRow r;
        r.rawDate = f.localDate;
        r.displayDate = formatLogDate(f.localDate);
        r.isBreak = (f.mode != QLatin1String("focus"));
        r.studySeconds = r.isBreak ? 0 : f.actualSeconds;
        r.breakSeconds = r.isBreak ? f.actualSeconds : 0;
        r.timeRange = formatTimeRange(f.startedAtUtc, f.endedAtUtc, f.actualSeconds);
        if (f.mode == QLatin1String("focus")) {
            r.timerType = QStringLiteral("Pomodoro Focus");
            r.categoryKey = QStringLiteral("Pomodoro Focus");
        } else if (f.mode == QLatin1String("short_break")) {
            r.timerType = QStringLiteral("Short Break");
            r.categoryKey = QStringLiteral("Breaks");
        } else {
            r.timerType = QStringLiteral("Long Break");
            r.categoryKey = QStringLiteral("Breaks");
        }
        r.taskName = r.isBreak ? QStringLiteral("—") : (f.taskTitle.isEmpty() ? QStringLiteral("Free Study") : f.taskTitle);

        QString stText = QStringLiteral("Completed");
        if (f.status == QLatin1String("task_switched")) stText = QStringLiteral("Task Switched");
        else if (f.status == QLatin1String("terminated_early")) stText = QStringLiteral("Ended Early");
        else if (f.status == QLatin1String("emergency_override")) stText = QStringLiteral("Emergency Override");
        r.statusNotes = f.notes.trimmed().isEmpty() ? stText : QStringLiteral("%1 — %2").arg(stText, f.notes.trimmed());
        r.sortUtc = f.endedAtUtc;
        rows.append(r);
    }

    const auto studyList = m_app.sessions().listRecentStudySessions(500);
    for (const auto& s : studyList) {
        LogRow r;
        r.rawDate = s.localDate;
        r.displayDate = formatLogDate(s.localDate);
        r.isBreak = false;
        r.studySeconds = s.actualSeconds;
        r.breakSeconds = s.breakSeconds;
        r.timeRange = formatTimeRange(s.startedAtUtc, s.endedAtUtc, s.actualSeconds + s.breakSeconds);
        r.timerType = s.isManual ? QStringLiteral("Manual Entry") : QStringLiteral("Stopwatch");
        r.categoryKey = s.isManual ? QStringLiteral("Manual Entries") : QStringLiteral("Stopwatch");
        r.taskName = s.taskTitle.isEmpty() ? QStringLiteral("Free Study") : s.taskTitle;
        r.statusNotes = s.description.trimmed().isEmpty() ? QStringLiteral("Recorded") : s.description.trimmed();
        r.sortUtc = s.endedAtUtc;
        rows.append(r);
    }

    std::sort(rows.begin(), rows.end(), [](const LogRow& a, const LogRow& b) {
        return a.sortUtc > b.sortUtc;
    });

    const QString filterType = m_typeFilter->currentText();
    const QString search = m_searchInput->text().trimmed();

    QList<LogRow> filtered;
    qint64 totalStudySec = 0;
    qint64 totalBreakSec = 0;
    for (const auto& r : rows) {
        if (filterType != QLatin1String("All Sessions") && r.categoryKey != filterType) {
            continue;
        }
        if (!search.isEmpty()) {
            const bool match = r.taskName.contains(search, Qt::CaseInsensitive)
                || r.statusNotes.contains(search, Qt::CaseInsensitive)
                || r.timerType.contains(search, Qt::CaseInsensitive)
                || r.displayDate.contains(search, Qt::CaseInsensitive)
                || r.rawDate.contains(search, Qt::CaseInsensitive);
            if (!match) continue;
        }
        filtered.append(r);
        totalStudySec += r.studySeconds;
        totalBreakSec += r.breakSeconds;
    }

    m_summaryLabel->setText(QStringLiteral("%1 %2 · %3 study · %4 break")
        .arg(filtered.size())
        .arg(filtered.size() == 1 ? QStringLiteral("session") : QStringLiteral("sessions"))
        .arg(timeutil::formatDurationHuman(totalStudySec))
        .arg(timeutil::formatDurationHuman(totalBreakSec)));

    auto fmtColSec = [](int sec) -> QString {
        return sec > 0 ? timeutil::formatDurationHuman(sec) : QStringLiteral("0m");
    };

    m_sessionsTable->setRowCount(filtered.size());
    for (int i = 0; i < filtered.size(); ++i) {
        const auto& r = filtered[i];
        m_sessionsTable->setItem(i, 0, new QTableWidgetItem(r.displayDate));
        m_sessionsTable->setItem(i, 1, new QTableWidgetItem(r.timeRange));
        m_sessionsTable->setItem(i, 2, new QTableWidgetItem(fmtColSec(r.studySeconds)));
        m_sessionsTable->setItem(i, 3, new QTableWidgetItem(fmtColSec(r.breakSeconds)));
        m_sessionsTable->setItem(i, 4, new QTableWidgetItem(r.timerType));
        m_sessionsTable->setItem(i, 5, new QTableWidgetItem(r.taskName));
        m_sessionsTable->setItem(i, 6, new QTableWidgetItem(r.statusNotes));
    }
}

void LogsPage::openManualEntryDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Log Manual Study Session"));
    theme::applyDarkTitleBar(&dlg);
    auto* lay = new QFormLayout(&dlg);

    auto* taskBox = new QComboBox();
    taskBox->addItem(QStringLiteral("No Task Linked"), 0);
    for (const auto& t : m_app.tasks().listActiveTasks()) {
        taskBox->addItem(t.title, t.id);
    }

    auto* minSpin = new QSpinBox();
    minSpin->setRange(1, 600);
    minSpin->setValue(30);
    minSpin->setSuffix(QStringLiteral(" min"));

    auto* descEdit = new QLineEdit();
    descEdit->setPlaceholderText(QStringLiteral("What did you study? (Marked as manual entry)"));

    lay->addRow(QStringLiteral("Task:"), taskBox);
    lay->addRow(QStringLiteral("Duration:"), minSpin);
    lay->addRow(QStringLiteral("Description:"), descEdit);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addRow(btns);

    if (dlg.exec() == QDialog::Accepted) {
        m_app.timer().recordManualStudySession(taskBox->currentData().toLongLong(),
                                               minSpin->value(),
                                               descEdit->text());
        refresh();
    }
}

} // namespace momentum
