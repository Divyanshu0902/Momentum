#include "BoardsPage.h"
#include "../../core/Theme.h"
#include "../../utils/TimeUtils.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QTabWidget>
#include <QTextEdit>
#include <QVBoxLayout>

namespace momentum {

BoardsPage::BoardsPage(ApplicationController& app, QWidget* parent)
    : QWidget(parent), m_app(app) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(10);

    m_tabs = new QTabWidget(this);

    // ==================== TAB 1: TASK BOARD ====================
    auto* taskTab = new QWidget();
    auto* taskRoot = new QVBoxLayout(taskTab);
    taskRoot->setContentsMargins(12, 12, 12, 12);
    taskRoot->setSpacing(10);

    auto* taskTop = new QHBoxLayout();
    auto* taskTitle = new QLabel(QStringLiteral("Task Board & Backlog"));
    taskTitle->setObjectName(QStringLiteral("SectionTitle"));
    m_dailyPriorityCountLabel = new QLabel();
    m_dailyPriorityCountLabel->setObjectName(QStringLiteral("AccentText"));
    auto* newTaskBtn = new QPushButton(QStringLiteral("+ New Task"));
    newTaskBtn->setObjectName(QStringLiteral("PrimaryButton"));
    connect(newTaskBtn, &QPushButton::clicked, this, &BoardsPage::openNewTaskDialog);
    taskTop->addWidget(taskTitle);
    taskTop->addSpacing(12);
    taskTop->addWidget(m_dailyPriorityCountLabel);
    taskTop->addStretch();
    taskTop->addWidget(newTaskBtn);
    taskRoot->addLayout(taskTop);

    auto* colsRow = new QHBoxLayout();
    colsRow->setSpacing(12);
    auto makeColumn = [&](const QString& colTitle, QVBoxLayout*& targetLayout) {
        auto* card = new QFrame();
        card->setObjectName(QStringLiteral("Card"));
        auto* cl = new QVBoxLayout(card);
        cl->setContentsMargins(12, 12, 12, 12);
        auto* lbl = new QLabel(colTitle);
        lbl->setObjectName(QStringLiteral("CardTitle"));
        cl->addWidget(lbl);

        auto* scroll = new QScrollArea();
        scroll->setWidgetResizable(true);
        auto* inner = new QWidget();
        targetLayout = new QVBoxLayout(inner);
        targetLayout->setSpacing(8);
        targetLayout->setContentsMargins(0, 4, 0, 4);
        scroll->setWidget(inner);
        cl->addWidget(scroll, 1);
        colsRow->addWidget(card, 1);
    };
    makeColumn(QStringLiteral("To Do (Priority & Backlog)"), m_todoLayout);
    makeColumn(QStringLiteral("In Progress"), m_inProgressLayout);
    makeColumn(QStringLiteral("Completed"), m_completedLayout);
    taskRoot->addLayout(colsRow, 1);
    m_tabs->addTab(taskTab, QStringLiteral("Tasks"));

    // ==================== TAB 2: DAILY COMMITMENTS & REVIEWS ====================
    auto* commitTab = new QWidget();
    auto* commitRoot = new QVBoxLayout(commitTab);
    commitRoot->setContentsMargins(14, 14, 14, 14);
    commitRoot->setSpacing(12);

    auto* commitTop = new QHBoxLayout();
    auto* cTitle = new QLabel(QStringLiteral("Daily Commitment Contract (Max 3)"));
    cTitle->setObjectName(QStringLiteral("SectionTitle"));
    m_contractStatusLabel = new QLabel();
    m_contractStatusLabel->setObjectName(QStringLiteral("AccentText"));
    m_restDayStatusLabel = new QLabel();
    m_restDayStatusLabel->setObjectName(QStringLiteral("SecondaryText"));

    auto* addCommitBtn = new QPushButton(QStringLiteral("+ Add Commitment"));
    addCommitBtn->setObjectName(QStringLiteral("PrimaryButton"));
    auto* confirmBtn = new QPushButton(QStringLiteral("Confirm Contract"));
    auto* dailyRevBtn = new QPushButton(QStringLiteral("Daily Review"));
    auto* weeklyRevBtn = new QPushButton(QStringLiteral("Weekly Review"));
    auto* restBtn = new QPushButton(QStringLiteral("Rest / Pause Day"));

    connect(addCommitBtn, &QPushButton::clicked, this, &BoardsPage::openAddCommitmentDialog);
    connect(confirmBtn, &QPushButton::clicked, this, [this]() {
        if (m_app.commitments().confirmContractForDate(timeutil::todayLocalDateStr())) {
            m_app.refreshEvaluations();
            refresh();
        } else {
            QMessageBox::information(this, QStringLiteral("Daily Contract"), QStringLiteral("Add at least 1 commitment before confirming."));
        }
    });
    connect(dailyRevBtn, &QPushButton::clicked, this, &BoardsPage::openDailyReviewDialog);
    connect(weeklyRevBtn, &QPushButton::clicked, this, &BoardsPage::openWeeklyReviewDialog);
    connect(restBtn, &QPushButton::clicked, this, &BoardsPage::openScheduleRestDayDialog);

    commitTop->addWidget(cTitle);
    commitTop->addSpacing(10);
    commitTop->addWidget(m_contractStatusLabel);
    commitTop->addStretch();
    commitTop->addWidget(restBtn);
    commitTop->addWidget(weeklyRevBtn);
    commitTop->addWidget(dailyRevBtn);
    commitTop->addWidget(confirmBtn);
    commitTop->addWidget(addCommitBtn);
    commitRoot->addLayout(commitTop);
    commitRoot->addWidget(m_restDayStatusLabel);

    auto* commitScroll = new QScrollArea();
    commitScroll->setWidgetResizable(true);
    auto* commitInner = new QWidget();
    m_commitListLayout = new QVBoxLayout(commitInner);
    m_commitListLayout->setSpacing(10);
    commitScroll->setWidget(commitInner);
    commitRoot->addWidget(commitScroll, 1);
    m_tabs->addTab(commitTab, QStringLiteral("Daily Commitments & Reviews"));

    // ==================== TAB 3: BOSS BATTLES ====================
    auto* bossTab = new QWidget();
    auto* bossRoot = new QVBoxLayout(bossTab);
    bossRoot->setContentsMargins(14, 14, 14, 14);
    bossRoot->setSpacing(12);

    auto* bossTop = new QHBoxLayout();
    auto* bTitle = new QLabel(QStringLiteral("Boss Battles — Conquer Hard Projects"));
    bTitle->setObjectName(QStringLiteral("SectionTitle"));
    auto* createBossBtn = new QPushButton(QStringLiteral("+ Create Boss Battle"));
    createBossBtn->setObjectName(QStringLiteral("PrimaryButton"));
    connect(createBossBtn, &QPushButton::clicked, this, &BoardsPage::openCreateBossDialog);
    bossTop->addWidget(bTitle);
    bossTop->addStretch();
    bossTop->addWidget(createBossBtn);
    bossRoot->addLayout(bossTop);

    auto* bossScroll = new QScrollArea();
    bossScroll->setWidgetResizable(true);
    auto* bossInner = new QWidget();
    m_bossListLayout = new QVBoxLayout(bossInner);
    m_bossListLayout->setSpacing(12);
    bossScroll->setWidget(bossInner);
    bossRoot->addWidget(bossScroll, 1);
    m_tabs->addTab(bossTab, QStringLiteral("Boss Battles"));

    // ==================== TAB 4: DISTRACTION INBOX ====================
    auto* distTab = new QWidget();
    auto* distRoot = new QVBoxLayout(distTab);
    distRoot->setContentsMargins(14, 14, 14, 14);
    distRoot->setSpacing(12);

    auto* dInfo = new QLabel(QStringLiteral("Distraction Inbox (Tracking-only): Capture stray thoughts during focus without acting on them."));
    dInfo->setObjectName(QStringLiteral("SecondaryText"));
    distRoot->addWidget(dInfo);

    auto* dForm = new QHBoxLayout();
    m_distCatCombo = new QComboBox();
    m_distCatCombo->addItems({
        QStringLiteral("Social media"),
        QStringLiteral("YouTube/video"),
        QStringLiteral("Unrelated research"),
        QStringLiteral("Random thought"),
        QStringLiteral("Personal errand"),
        QStringLiteral("Other")
    });
    m_distInput = new QLineEdit();
    m_distInput->setPlaceholderText(QStringLiteral("Capture distraction or urge to review later..."));
    auto* dBtn = new QPushButton(QStringLiteral("Capture"));
    dBtn->setObjectName(QStringLiteral("PrimaryButton"));
    connect(dBtn, &QPushButton::clicked, this, &BoardsPage::quickCaptureDistraction);
    connect(m_distInput, &QLineEdit::returnPressed, this, &BoardsPage::quickCaptureDistraction);
    dForm->addWidget(m_distCatCombo, 1);
    dForm->addWidget(m_distInput, 3);
    dForm->addWidget(dBtn);
    distRoot->addLayout(dForm);

    auto* distScroll = new QScrollArea();
    distScroll->setWidgetResizable(true);
    auto* distInner = new QWidget();
    m_distListLayout = new QVBoxLayout(distInner);
    m_distListLayout->setSpacing(8);
    distScroll->setWidget(distInner);
    distRoot->addWidget(distScroll, 1);
    m_tabs->addTab(distTab, QStringLiteral("Distraction Inbox"));

    root->addWidget(m_tabs, 1);

    connect(&m_app, &ApplicationController::dataChanged, this, &BoardsPage::refresh);
    refresh();
}

void BoardsPage::refresh() {
    refreshTasks();
    refreshCommitments();
    refreshBosses();
    refreshDistractions();
}

static void clearLayout(QVBoxLayout* lay) {
    while (QLayoutItem* item = lay->takeAt(0)) {
        if (item->widget()) delete item->widget();
        delete item;
    }
}

void BoardsPage::refreshTasks() {
    clearLayout(m_todoLayout);
    clearLayout(m_inProgressLayout);
    clearLayout(m_completedLayout);

    const int dpCount = m_app.tasks().countDailyPriorityTasks();
    m_dailyPriorityCountLabel->setText(QStringLiteral("Daily Priority Slots: %1 / 3").arg(dpCount));

    const auto tasks = m_app.tasks().listAll();
    for (const auto& t : tasks) {
        auto* card = new QFrame();
        card->setObjectName(QStringLiteral("ElevatedCard"));
        auto* cl = new QVBoxLayout(card);
        cl->setContentsMargins(12, 10, 12, 10);
        cl->setSpacing(6);

        auto* top = new QHBoxLayout();
        QString badge;
        if (t.isDailyPriority) badge = QStringLiteral("[PRIORITY] ");
        else if (t.priority == 1) badge = QStringLiteral("[High] ");
        auto* title = new QLabel(badge + t.title);
        title->setWordWrap(true);
        title->setStyleSheet(t.isDailyPriority ? QStringLiteral("font-weight: 700; color: #F49A45;") : QStringLiteral("font-weight: 600;"));
        top->addWidget(title, 1);
        cl->addLayout(top);

        if (!t.description.trimmed().isEmpty()) {
            auto* desc = new QLabel(t.description);
            desc->setObjectName(QStringLiteral("SecondaryText"));
            desc->setWordWrap(true);
            cl->addWidget(desc);
        }

        auto* meta = new QLabel(QStringLiteral("Est: %1m | Focused: %2")
            .arg(t.estimatedMinutes)
            .arg(timeutil::formatDurationHuman(t.actualSeconds)));
        meta->setObjectName(QStringLiteral("MutedText"));
        cl->addWidget(meta);

        auto* btns = new QHBoxLayout();
        btns->setSpacing(6);

        if (t.status == TaskStatus::Todo) {
            auto* startBtn = new QPushButton(QStringLiteral("Start"));
            connect(startBtn, &QPushButton::clicked, this, [this, id = t.id]() {
                m_app.tasks().setStatus(id, TaskStatus::InProgress);
                m_app.timer().setActiveTask(id);
                refresh();
            });
            btns->addWidget(startBtn);
        }
        if (t.status != TaskStatus::Completed) {
            auto* doneBtn = new QPushButton(QStringLiteral("Complete"));
            doneBtn->setObjectName(QStringLiteral("SuccessButton"));
            connect(doneBtn, &QPushButton::clicked, this, [this, id = t.id]() {
                m_app.completeTaskAndReward(id);
            });
            btns->addWidget(doneBtn);
        } else {
            auto* reopenBtn = new QPushButton(QStringLiteral("Reopen"));
            connect(reopenBtn, &QPushButton::clicked, this, [this, id = t.id]() {
                m_app.reopenTask(id);
            });
            btns->addWidget(reopenBtn);
        }

        auto* editBtn = new QPushButton(QStringLiteral("Edit"));
        connect(editBtn, &QPushButton::clicked, this, [this, id = t.id]() { openEditTaskDialog(id); });
        auto* delBtn = new QPushButton(QStringLiteral("Delete"));
        delBtn->setObjectName(QStringLiteral("DangerButton"));
        connect(delBtn, &QPushButton::clicked, this, [this, id = t.id]() {
            if (QMessageBox::question(this, QStringLiteral("Delete Task"),
                QStringLiteral("Delete this task? Historical focus & study sessions will be preserved.")) == QMessageBox::Yes) {
                m_app.tasks().deleteTask(id);
                emit m_app.dataChanged();
            }
        });

        btns->addStretch();
        btns->addWidget(editBtn);
        btns->addWidget(delBtn);
        cl->addLayout(btns);

        if (t.status == TaskStatus::Todo) m_todoLayout->addWidget(card);
        else if (t.status == TaskStatus::InProgress) m_inProgressLayout->addWidget(card);
        else m_completedLayout->addWidget(card);
    }

    m_todoLayout->addStretch();
    m_inProgressLayout->addStretch();
    m_completedLayout->addStretch();
}

void BoardsPage::openNewTaskDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Create Task"));
    theme::applyDarkTitleBar(&dlg);
    auto* lay = new QFormLayout(&dlg);

    auto* titleEd = new QLineEdit();
    auto* descEd = new QTextEdit();
    descEd->setMaximumHeight(70);
    auto* prioBox = new QComboBox();
    prioBox->addItem(QStringLiteral("High"), 1);
    prioBox->addItem(QStringLiteral("Medium"), 2);
    prioBox->addItem(QStringLiteral("Low"), 3);
    prioBox->setCurrentIndex(1);

    auto* estSpin = new QSpinBox();
    estSpin->setRange(5, 600);
    estSpin->setValue(40);
    estSpin->setSuffix(QStringLiteral(" min"));

    auto* dailyCb = new QCheckBox(QStringLiteral("Mark as Daily Priority (max 3 active)"));

    lay->addRow(QStringLiteral("Title:"), titleEd);
    lay->addRow(QStringLiteral("Description:"), descEd);
    lay->addRow(QStringLiteral("Priority:"), prioBox);
    lay->addRow(QStringLiteral("Estimated Duration:"), estSpin);
    lay->addRow(QString(), dailyCb);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addRow(btns);

    if (dlg.exec() == QDialog::Accepted) {
        Task t;
        t.title = titleEd->text();
        t.description = descEd->toPlainText();
        t.priority = prioBox->currentData().toInt();
        t.estimatedMinutes = estSpin->value();
        t.isDailyPriority = dailyCb->isChecked();
        QString err;
        if (m_app.tasks().createTask(t, &err) <= 0) {
            QMessageBox::warning(this, QStringLiteral("Cannot Create Task"), err);
        } else {
            emit m_app.dataChanged();
        }
    }
}

void BoardsPage::openEditTaskDialog(qint64 taskId) {
    auto opt = m_app.tasks().findById(taskId);
    if (!opt) return;
    const TaskStatus prevStatus = opt->status;
    Task t = *opt;

    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Edit Task"));
    theme::applyDarkTitleBar(&dlg);
    auto* lay = new QFormLayout(&dlg);

    auto* titleEd = new QLineEdit(t.title);
    auto* descEd = new QTextEdit(t.description);
    descEd->setMaximumHeight(70);
    auto* statusBox = new QComboBox();
    statusBox->addItem(QStringLiteral("To Do"), static_cast<int>(TaskStatus::Todo));
    statusBox->addItem(QStringLiteral("In Progress"), static_cast<int>(TaskStatus::InProgress));
    statusBox->addItem(QStringLiteral("Completed"), static_cast<int>(TaskStatus::Completed));
    statusBox->setCurrentIndex(static_cast<int>(t.status));

    auto* prioBox = new QComboBox();
    prioBox->addItem(QStringLiteral("High"), 1);
    prioBox->addItem(QStringLiteral("Medium"), 2);
    prioBox->addItem(QStringLiteral("Low"), 3);
    prioBox->setCurrentIndex(qBound(0, t.priority - 1, 2));

    auto* estSpin = new QSpinBox();
    estSpin->setRange(5, 600);
    estSpin->setValue(t.estimatedMinutes);

    auto* dailyCb = new QCheckBox(QStringLiteral("Daily Priority (max 3)"));
    dailyCb->setChecked(t.isDailyPriority);

    lay->addRow(QStringLiteral("Title:"), titleEd);
    lay->addRow(QStringLiteral("Description:"), descEd);
    lay->addRow(QStringLiteral("Status:"), statusBox);
    lay->addRow(QStringLiteral("Priority:"), prioBox);
    lay->addRow(QStringLiteral("Est. Minutes:"), estSpin);
    lay->addRow(QString(), dailyCb);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addRow(btns);

    if (dlg.exec() == QDialog::Accepted) {
        t.title = titleEd->text();
        t.description = descEd->toPlainText();
        t.status = static_cast<TaskStatus>(statusBox->currentData().toInt());
        t.priority = prioBox->currentData().toInt();
        t.estimatedMinutes = estSpin->value();
        t.isDailyPriority = dailyCb->isChecked();
        QString err;
        if (!m_app.tasks().updateTask(t, &err)) {
            QMessageBox::warning(this, QStringLiteral("Cannot Update Task"), err);
        } else {
            if (t.status == TaskStatus::Completed && prevStatus != TaskStatus::Completed) {
                m_app.completeTaskAndReward(t.id);
            } else {
                emit m_app.dataChanged();
            }
        }
    }
}

void BoardsPage::refreshCommitments() {
    clearLayout(m_commitListLayout);
    const QString today = timeutil::todayLocalDateStr();
    const auto list = m_app.commitments().listForDate(today);
    const bool confirmed = m_app.commitments().isContractConfirmedForDate(today);
    const auto todayStreak = m_app.gamificationRepo().getStreakRecord(today);
    const auto restOpt = m_app.gamificationRepo().getRestDay(today);

    m_contractStatusLabel->setText(confirmed ? QStringLiteral("Confirmed") : QStringLiteral("Draft"));
    if (restOpt) {
        m_restDayStatusLabel->setText(QStringLiteral("Today is marked as %1 (%2). Streak is safely preserved.")
            .arg(restOpt->kind == QLatin1String("rest_day") ? QStringLiteral("Scheduled Rest Day") : QStringLiteral("Emergency Pause"), restOpt->reason));
    } else if (todayStreak) {
        m_restDayStatusLabel->setText(QStringLiteral("Today's Streak Qualification: %1 | Commitments: %2% | Study: %3m | Daily Review: %4")
            .arg(todayStreak->qualified ? QStringLiteral("QUALIFIED") : QStringLiteral("In Progress"))
            .arg(qRound(todayStreak->commitmentPct))
            .arg(todayStreak->studySeconds / 60)
            .arg(todayStreak->reviewCompleted ? QStringLiteral("Done") : QStringLiteral("Pending")));
    } else {
        m_restDayStatusLabel->setText(QStringLiteral("Confirm 1–3 realistic commitments, complete >= 80%, meet your study goal, and finish Daily Review to qualify today."));
    }

    if (list.isEmpty()) {
        auto* lbl = new QLabel(QStringLiteral("No priority commitments created for today (%1). Click '+ Add Commitment' to set up to 3 realistic commitments.").arg(today));
        lbl->setObjectName(QStringLiteral("MutedText"));
        lbl->setWordWrap(true);
        m_commitListLayout->addWidget(lbl);
    }

    for (const auto& c : list) {
        auto* card = new QFrame();
        card->setObjectName(QStringLiteral("Card"));
        auto* cl = new QVBoxLayout(card);
        cl->setContentsMargins(14, 12, 14, 12);

        auto* row = new QHBoxLayout();
        auto* cb = new QCheckBox(QStringLiteral("#%1 %2").arg(c.slotIndex).arg(c.title));
        cb->setChecked(c.status == QLatin1String("completed"));
        connect(cb, &QCheckBox::toggled, this, [this, id = c.id](bool checked) {
            if (checked) m_app.completeCommitmentAndEvaluate(id);
            else {
                m_app.commitments().setCommitmentStatus(id, QStringLiteral("pending"), QStringLiteral("Unchecked"));
                m_app.refreshEvaluations();
            }
        });
        auto* est = new QLabel(QStringLiteral("%1m | %2").arg(c.estimatedMinutes).arg(c.status));
        est->setObjectName(QStringLiteral("SecondaryText"));

        auto* delBtn = new QPushButton(QStringLiteral("Remove"));
        delBtn->setObjectName(QStringLiteral("DangerButton"));
        connect(delBtn, &QPushButton::clicked, this, [this, id = c.id]() {
            m_app.commitments().deleteCommitment(id);
            m_app.refreshEvaluations();
        });
        row->addWidget(cb, 1);
        row->addWidget(est);
        row->addWidget(delBtn);
        cl->addLayout(row);

        if (!c.completionCriteria.isEmpty()) {
            auto* crit = new QLabel(QStringLiteral("Criteria: %1").arg(c.completionCriteria));
            crit->setObjectName(QStringLiteral("MutedText"));
            cl->addWidget(crit);
        }
        m_commitListLayout->addWidget(card);
    }
    m_commitListLayout->addStretch();
}

void BoardsPage::openAddCommitmentDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Add Daily Priority Commitment"));
    theme::applyDarkTitleBar(&dlg);
    auto* lay = new QFormLayout(&dlg);

    auto* titleEd = new QLineEdit();
    auto* descEd = new QLineEdit();
    auto* critEd = new QLineEdit();
    critEd->setPlaceholderText(QStringLiteral("What defines 'done'?"));
    auto* estSpin = new QSpinBox();
    estSpin->setRange(10, 480);
    estSpin->setValue(45);
    auto* taskBox = new QComboBox();
    taskBox->addItem(QStringLiteral("None"), 0);
    for (const auto& t : m_app.tasks().listActiveTasks()) {
        taskBox->addItem(t.title, t.id);
    }

    lay->addRow(QStringLiteral("Title:"), titleEd);
    lay->addRow(QStringLiteral("Description:"), descEd);
    lay->addRow(QStringLiteral("Completion Criteria:"), critEd);
    lay->addRow(QStringLiteral("Estimated Effort (min):"), estSpin);
    lay->addRow(QStringLiteral("Linked Task:"), taskBox);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addRow(btns);

    if (dlg.exec() == QDialog::Accepted) {
        DailyCommitment c;
        c.localDate = timeutil::todayLocalDateStr();
        c.title = titleEd->text();
        c.description = descEd->text();
        c.completionCriteria = critEd->text();
        c.estimatedMinutes = estSpin->value();
        c.taskId = taskBox->currentData().toLongLong();
        QString err;
        if (m_app.commitments().createCommitment(c, &err) <= 0) {
            QMessageBox::warning(this, QStringLiteral("Commitment Limit"), err);
        } else {
            m_app.refreshEvaluations();
        }
    }
}

void BoardsPage::openDailyReviewDialog() {
    const QString today = timeutil::todayLocalDateStr();
    const auto commits = m_app.commitments().listForDate(today);
    int done = 0;
    QStringList doneNames, missedNames;
    for (const auto& c : commits) {
        if (c.status == QLatin1String("completed")) { ++done; doneNames << c.title; }
        else missedNames << c.title;
    }

    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Daily Review — Consistency Over Perfection"));
    theme::applyDarkTitleBar(&dlg);
    dlg.resize(520, 440);
    auto* lay = new QFormLayout(&dlg);

    auto* compEd = new QTextEdit(doneNames.join(QStringLiteral(", ")));
    compEd->setMaximumHeight(65);
    auto* missEd = new QTextEdit(missedNames.join(QStringLiteral(", ")));
    missEd->setMaximumHeight(65);
    auto* blockEd = new QTextEdit();
    blockEd->setPlaceholderText(QStringLiteral("What prevented completion? (No self-blame — observe patterns)"));
    blockEd->setMaximumHeight(65);
    auto* impEd = new QTextEdit();
    impEd->setPlaceholderText(QStringLiteral("What one small adjustment helps tomorrow?"));
    impEd->setMaximumHeight(65);

    if (auto prev = m_app.commitments().getDailyReview(today)) {
        compEd->setPlainText(prev->completedSummary);
        missEd->setPlainText(prev->missedSummary);
        blockEd->setPlainText(prev->blockers);
        impEd->setPlainText(prev->improvementPlan);
    }

    lay->addRow(QStringLiteral("Commitments Completed:"), compEd);
    lay->addRow(QStringLiteral("Not Completed:"), missEd);
    lay->addRow(QStringLiteral("What Prevented Completion:"), blockEd);
    lay->addRow(QStringLiteral("Tomorrow's Improvement:"), impEd);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addRow(btns);

    if (dlg.exec() == QDialog::Accepted) {
        DailyReview r;
        r.localDate = today;
        r.completedSummary = compEd->toPlainText();
        r.missedSummary = missEd->toPlainText();
        r.blockers = blockEd->toPlainText();
        r.improvementPlan = impEd->toPlainText();
        r.completedCount = done;
        r.totalCount = commits.size();
        m_app.submitDailyReview(r);
    }
}

void BoardsPage::openWeeklyReviewDialog() {
    const QString wk = timeutil::weekStartLocalDateStr();
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Weekly Review (Week of %1)").arg(wk));
    theme::applyDarkTitleBar(&dlg);
    dlg.resize(500, 380);
    auto* lay = new QFormLayout(&dlg);

    auto* sumEd = new QTextEdit();
    sumEd->setMaximumHeight(75);
    auto* winEd = new QTextEdit();
    winEd->setMaximumHeight(75);
    auto* adjEd = new QTextEdit();
    adjEd->setMaximumHeight(75);
    if (auto prev = m_app.commitments().getWeeklyReview(wk)) {
        sumEd->setPlainText(prev->summary);
        winEd->setPlainText(prev->wins);
        adjEd->setPlainText(prev->adjustments);
    }

    lay->addRow(QStringLiteral("Week Summary:"), sumEd);
    lay->addRow(QStringLiteral("Key Wins & Consistency:"), winEd);
    lay->addRow(QStringLiteral("Next Week Adjustments:"), adjEd);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addRow(btns);

    if (dlg.exec() == QDialog::Accepted) {
        WeeklyReview r;
        r.weekStartDate = wk;
        r.summary = sumEd->toPlainText();
        r.wins = winEd->toPlainText();
        r.adjustments = adjEd->toPlainText();
        m_app.submitWeeklyReview(r);
    }
}

void BoardsPage::openScheduleRestDayDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Schedule Rest Day or Emergency Pause"));
    theme::applyDarkTitleBar(&dlg);
    auto* lay = new QFormLayout(&dlg);

    auto* dateEd = new QDateEdit(QDate::currentDate());
    dateEd->setCalendarPopup(true);
    auto* kindBox = new QComboBox();
    kindBox->addItem(QStringLiteral("Scheduled Rest Day"), QStringLiteral("rest_day"));
    kindBox->addItem(QStringLiteral("Emergency Pause (Illness / Recovery)"), QStringLiteral("emergency_pause"));
    auto* reasonEd = new QLineEdit();
    reasonEd->setPlaceholderText(QStringLiteral("Optional note (sleep, recovery, family, health)..."));

    lay->addRow(QStringLiteral("Date:"), dateEd);
    lay->addRow(QStringLiteral("Type:"), kindBox);
    lay->addRow(QStringLiteral("Reason:"), reasonEd);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addRow(btns);

    if (dlg.exec() == QDialog::Accepted) {
        m_app.streaks().scheduleRestDay(dateEd->date(), kindBox->currentData().toString(), reasonEd->text());
        m_app.refreshEvaluations();
    }
}

void BoardsPage::refreshBosses() {
    clearLayout(m_bossListLayout);
    const auto bosses = m_app.bosses().listBosses();
    if (bosses.isEmpty()) {
        auto* empty = new QLabel(QStringLiteral("No Boss Battles yet. Turn a daunting project or exam mountain into structured measurable objectives!"));
        empty->setObjectName(QStringLiteral("MutedText"));
        empty->setWordWrap(true);
        m_bossListLayout->addWidget(empty);
    }

    for (const auto& b : bosses) {
        auto* card = new QFrame();
        card->setObjectName(QStringLiteral("Card"));
        auto* cl = new QVBoxLayout(card);
        cl->setContentsMargins(16, 14, 16, 14);
        cl->setSpacing(8);

        auto* top = new QHBoxLayout();
        auto* nameLbl = new QLabel(QStringLiteral("%1  [%2 | %3]").arg(b.name, b.difficulty, b.status.toUpper()));
        nameLbl->setObjectName(QStringLiteral("CardTitle"));
        auto* rewardLbl = new QLabel(QStringLiteral("+%1 MP / +%2 XP").arg(b.mpReward).arg(b.xpReward));
        rewardLbl->setObjectName(QStringLiteral("AccentText"));
        top->addWidget(nameLbl, 1);
        top->addWidget(rewardLbl);
        cl->addLayout(top);

        if (!b.description.isEmpty()) {
            auto* desc = new QLabel(b.description);
            desc->setObjectName(QStringLiteral("SecondaryText"));
            desc->setWordWrap(true);
            cl->addWidget(desc);
        }

        auto* bar = new QProgressBar();
        bar->setRange(0, 100);
        bar->setValue(b.progressPercent());
        cl->addWidget(bar);

        for (const auto& obj : b.objectives) {
            auto* cb = new QCheckBox(obj.title);
            cb->setChecked(obj.isCompleted);
            cb->setEnabled(b.status == QLatin1String("active"));
            connect(cb, &QCheckBox::toggled, this, [this, bossId = b.id, objId = obj.id](bool chk) {
                m_app.bosses().toggleObjective(bossId, objId, chk);
            });
            cl->addWidget(cb);
        }

        auto* btns = new QHBoxLayout();
        if (b.status == QLatin1String("active")) {
            auto* addObjBtn = new QPushButton(QStringLiteral("+ Objective"));
            connect(addObjBtn, &QPushButton::clicked, this, [this, bossId = b.id]() {
                bool ok = false;
                QString txt = QInputDialog::getText(this, QStringLiteral("Add Objective"), QStringLiteral("Measurable deliverable:"), QLineEdit::Normal, QString(), &ok);
                if (ok && !txt.trimmed().isEmpty()) {
                    m_app.bosses().addObjective(bossId, txt);
                }
            });
            auto* pauseBtn = new QPushButton(QStringLiteral("Pause"));
            connect(pauseBtn, &QPushButton::clicked, this, [this, bossId = b.id]() { m_app.bosses().pauseBoss(bossId); });
            auto* abBtn = new QPushButton(QStringLiteral("Abandon"));
            abBtn->setObjectName(QStringLiteral("DangerButton"));
            connect(abBtn, &QPushButton::clicked, this, [this, bossId = b.id]() { m_app.bosses().abandonBoss(bossId); });
            auto* defeatBtn = new QPushButton(QStringLiteral("Complete Boss Battle"));
            defeatBtn->setObjectName(QStringLiteral("PrimaryButton"));
            connect(defeatBtn, &QPushButton::clicked, this, [this, bossId = b.id]() {
                QString err;
                if (!m_app.bosses().completeBoss(bossId, &err)) {
                    QMessageBox::warning(this, QStringLiteral("Objectives Incomplete"), err);
                } else {
                    m_app.refreshEvaluations();
                }
            });
            btns->addWidget(addObjBtn);
            btns->addWidget(pauseBtn);
            btns->addWidget(abBtn);
            btns->addStretch();
            btns->addWidget(defeatBtn);
        } else if (b.status == QLatin1String("paused") || b.status == QLatin1String("abandoned")) {
            auto* resumeBtn = new QPushButton(b.wasAbandoned ? QStringLiteral("Resume Comeback Battle") : QStringLiteral("Resume Battle"));
            resumeBtn->setObjectName(QStringLiteral("PrimaryButton"));
            connect(resumeBtn, &QPushButton::clicked, this, [this, bossId = b.id]() { m_app.bosses().resumeBoss(bossId); });
            btns->addWidget(resumeBtn);
            btns->addStretch();
        }
        cl->addLayout(btns);
        m_bossListLayout->addWidget(card);
    }
    m_bossListLayout->addStretch();
}

void BoardsPage::openCreateBossDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Create Boss Battle"));
    theme::applyDarkTitleBar(&dlg);
    dlg.resize(460, 380);
    auto* lay = new QFormLayout(&dlg);

    auto* nameEd = new QLineEdit();
    nameEd->setPlaceholderText(QStringLiteral("e.g., The Mathematics Mountain"));
    auto* descEd = new QLineEdit();
    auto* diffBox = new QComboBox();
    diffBox->addItems({QStringLiteral("Easy"), QStringLiteral("Medium"), QStringLiteral("Hard"), QStringLiteral("Expert")});
    diffBox->setCurrentText(QStringLiteral("Medium"));
    auto* objsEd = new QTextEdit();
    objsEd->setPlaceholderText(QStringLiteral("Enter one measurable objective per line..."));
    objsEd->setMaximumHeight(110);

    lay->addRow(QStringLiteral("Boss Name:"), nameEd);
    lay->addRow(QStringLiteral("Description:"), descEd);
    lay->addRow(QStringLiteral("Difficulty:"), diffBox);
    lay->addRow(QStringLiteral("Objectives (1 per line):"), objsEd);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addRow(btns);

    if (dlg.exec() == QDialog::Accepted) {
        BossBattle b;
        b.name = nameEd->text();
        b.description = descEd->text();
        b.difficulty = diffBox->currentText();
        const QStringList lines = objsEd->toPlainText().split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        for (const QString& line : lines) {
            if (!line.trimmed().isEmpty()) {
                BossObjective o;
                o.title = line.trimmed();
                b.objectives.append(o);
            }
        }
        QString err;
        if (m_app.bosses().createBoss(b, &err) <= 0) {
            QMessageBox::warning(this, QStringLiteral("Cannot Create Boss"), err);
        }
    }
}

void BoardsPage::quickCaptureDistraction() {
    const QString text = m_distInput->text().trimmed();
    if (text.isEmpty()) return;
    m_app.timer().captureDistraction(m_distCatCombo->currentText(), text);
    m_distInput->clear();
    refreshDistractions();
}

void BoardsPage::refreshDistractions() {
    clearLayout(m_distListLayout);
    const auto items = m_app.sessions().listDistractions(false);
    if (items.isEmpty()) {
        auto* empty = new QLabel(QStringLiteral("Distraction inbox is clear."));
        empty->setObjectName(QStringLiteral("MutedText"));
        m_distListLayout->addWidget(empty);
    }
    for (const auto& d : items) {
        auto* row = new QFrame();
        row->setObjectName(QStringLiteral("ElevatedCard"));
        auto* rl = new QHBoxLayout(row);
        rl->setContentsMargins(12, 8, 12, 8);
        auto* txt = new QLabel(QStringLiteral("[%1] %2").arg(d.category, d.description));
        txt->setWordWrap(true);
        auto* meta = new QLabel(timeutil::utcIsoToLocalDisplay(d.createdAtUtc, QStringLiteral("MM-dd hh:mm")));
        meta->setObjectName(QStringLiteral("MutedText"));

        auto* revBtn = new QPushButton(d.isReviewed ? QStringLiteral("Reviewed") : QStringLiteral("Mark Reviewed"));
        revBtn->setEnabled(!d.isReviewed);
        connect(revBtn, &QPushButton::clicked, this, [this, id = d.id]() {
            m_app.sessions().markDistractionReviewed(id);
            m_app.refreshEvaluations();
        });
        auto* disBtn = new QPushButton(QStringLiteral("Dismiss"));
        connect(disBtn, &QPushButton::clicked, this, [this, id = d.id]() {
            m_app.sessions().dismissDistraction(id);
            m_app.refreshEvaluations();
        });
        rl->addWidget(txt, 1);
        rl->addWidget(meta);
        rl->addWidget(revBtn);
        rl->addWidget(disBtn);
        m_distListLayout->addWidget(row);
    }
    m_distListLayout->addStretch();
}

} // namespace momentum
