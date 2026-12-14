#include "RewardsPage.h"
#include "../../core/Theme.h"
#include "../../utils/TimeUtils.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

namespace momentum {

static void clearBox(QVBoxLayout* lay) {
    while (QLayoutItem* item = lay->takeAt(0)) {
        if (item->widget()) delete item->widget();
        delete item;
    }
}

RewardsPage::RewardsPage(ApplicationController& app, QWidget* parent)
    : QWidget(parent), m_app(app) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(12);

    // Header bar
    auto* headCard = new QFrame();
    headCard->setObjectName(QStringLiteral("Card"));
    auto* hl = new QHBoxLayout(headCard);
    hl->setContentsMargins(18, 12, 18, 12);
    m_mpHeaderLabel = new QLabel();
    m_mpHeaderLabel->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: 700; color: #F49A45;"));
    m_xpHeaderLabel = new QLabel();
    m_xpHeaderLabel->setStyleSheet(QStringLiteral("font-size: 15px; font-weight: 600; color: #F4F4F4;"));
    hl->addWidget(m_mpHeaderLabel);
    hl->addSpacing(20);
    hl->addWidget(m_xpHeaderLabel);
    hl->addStretch();
    root->addWidget(headCard);

    auto* tabs = new QTabWidget();

    // ==================== TAB 1: REWARD SHOP ====================
    auto* shopTab = new QWidget();
    auto* shopRoot = new QHBoxLayout(shopTab);
    shopRoot->setContentsMargins(12, 12, 12, 12);
    shopRoot->setSpacing(14);

    auto* leftShop = new QVBoxLayout();
    auto* shopTop = new QHBoxLayout();
    auto* sTitle = new QLabel(QStringLiteral("Self-Managed Reward Shop"));
    sTitle->setObjectName(QStringLiteral("CardTitle"));
    auto* addRewBtn = new QPushButton(QStringLiteral("+ Custom Reward"));
    addRewBtn->setObjectName(QStringLiteral("PrimaryButton"));
    connect(addRewBtn, &QPushButton::clicked, this, &RewardsPage::openCreateRewardDialog);
    shopTop->addWidget(sTitle);
    shopTop->addStretch();
    shopTop->addWidget(addRewBtn);
    leftShop->addLayout(shopTop);

    auto* shopScroll = new QScrollArea();
    shopScroll->setWidgetResizable(true);
    auto* shopInner = new QWidget();
    m_shopLayout = new QVBoxLayout(shopInner);
    m_shopLayout->setSpacing(8);
    shopScroll->setWidget(shopInner);
    leftShop->addWidget(shopScroll, 1);

    auto* rightVouch = new QVBoxLayout();
    auto* vTitle = new QLabel(QStringLiteral("Redeemed Vouchers"));
    vTitle->setObjectName(QStringLiteral("CardTitle"));
    rightVouch->addWidget(vTitle);
    auto* vScroll = new QScrollArea();
    vScroll->setWidgetResizable(true);
    auto* vInner = new QWidget();
    m_vouchersLayout = new QVBoxLayout(vInner);
    m_vouchersLayout->setSpacing(8);
    vScroll->setWidget(vInner);
    rightVouch->addWidget(vScroll, 1);

    shopRoot->addLayout(leftShop, 3);
    shopRoot->addLayout(rightVouch, 2);
    tabs->addTab(shopTab, QStringLiteral("Reward Shop"));

    // ==================== TAB 2: ACHIEVEMENTS & QUESTS ====================
    auto* aqTab = new QWidget();
    auto* aqRoot = new QHBoxLayout(aqTab);
    aqRoot->setContentsMargins(12, 12, 12, 12);
    aqRoot->setSpacing(14);

    auto* achCol = new QVBoxLayout();
    auto* achTop = new QHBoxLayout();
    auto* achTitle = new QLabel(QStringLiteral("Permanent Achievements"));
    achTitle->setObjectName(QStringLiteral("CardTitle"));
    m_achCatCombo = new QComboBox();
    m_achCatCombo->addItems({
        QStringLiteral("All"), QStringLiteral("Focus"), QStringLiteral("Consistency"),
        QStringLiteral("Streaks"), QStringLiteral("Tasks"), QStringLiteral("Comebacks"),
        QStringLiteral("Boss battles"), QStringLiteral("Personal records"), QStringLiteral("Long-term progression")
    });
    connect(m_achCatCombo, &QComboBox::currentTextChanged, this, &RewardsPage::refreshAchievementsAndQuests);
    achTop->addWidget(achTitle);
    achTop->addStretch();
    achTop->addWidget(m_achCatCombo);
    achCol->addLayout(achTop);

    auto* achScroll = new QScrollArea();
    achScroll->setWidgetResizable(true);
    auto* achInner = new QWidget();
    m_achLayout = new QVBoxLayout(achInner);
    m_achLayout->setSpacing(8);
    achScroll->setWidget(achInner);
    achCol->addWidget(achScroll, 1);

    auto* qCol = new QVBoxLayout();
    auto* qTitle = new QLabel(QStringLiteral("Daily & Weekly Quests"));
    qTitle->setObjectName(QStringLiteral("CardTitle"));
    qCol->addWidget(qTitle);
    auto* qScroll = new QScrollArea();
    qScroll->setWidgetResizable(true);
    auto* qInner = new QWidget();
    m_questLayout = new QVBoxLayout(qInner);
    m_questLayout->setSpacing(8);
    qScroll->setWidget(qInner);
    qCol->addWidget(qScroll, 1);

    aqRoot->addLayout(achCol, 3);
    aqRoot->addLayout(qCol, 2);
    tabs->addTab(aqTab, QStringLiteral("Achievements & Quests"));

    // ==================== TAB 3: ACCOUNTABILITY & DIGITAL DETOX ====================
    auto* accTab = new QWidget();
    auto* accScroll = new QScrollArea();
    accScroll->setWidgetResizable(true);
    auto* accInner = new QWidget();
    auto* accLay = new QVBoxLayout(accInner);
    accLay->setContentsMargins(12, 12, 12, 12);
    accLay->setSpacing(12);

    auto* conCard = new QFrame();
    conCard->setObjectName(QStringLiteral("Card"));
    auto* cl = new QVBoxLayout(conCard);
    auto* cTop = new QHBoxLayout();
    auto* cTitle = new QLabel(QStringLiteral("Adaptive Accountability (Bounded Level 0–3, User-Confirmed)"));
    cTitle->setObjectName(QStringLiteral("CardTitle"));
    auto* logConBtn = new QPushButton(QStringLiteral("Record Accountability Event"));
    logConBtn->setObjectName(QStringLiteral("PrimaryButton"));
    connect(logConBtn, &QPushButton::clicked, this, &RewardsPage::openLogConsequenceDialog);
    cTop->addWidget(cTitle);
    cTop->addStretch();
    cTop->addWidget(logConBtn);
    m_escalationSummary = new QLabel();
    m_escalationSummary->setObjectName(QStringLiteral("SecondaryText"));
    m_escalationSummary->setWordWrap(true);
    m_conseqTable = new QTableWidget(0, 5);
    m_conseqTable->setHorizontalHeaderLabels({QStringLiteral("Date"), QStringLiteral("Code"), QStringLiteral("Level"), QStringLiteral("MP"), QStringLiteral("Corrective Action / Reason")});
    m_conseqTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_conseqTable->verticalHeader()->setVisible(false);
    m_conseqTable->setMinimumHeight(140);
    cl->addLayout(cTop);
    cl->addWidget(m_escalationSummary);
    cl->addWidget(m_conseqTable);
    accLay->addWidget(conCard);

    // Detox Contracts
    auto* detoxCard = new QFrame();
    detoxCard->setObjectName(QStringLiteral("Card"));
    auto* dl = new QVBoxLayout(detoxCard);
    auto* dTop = new QHBoxLayout();
    auto* dTitle = new QLabel(QStringLiteral("Digital Detox Commitments (Voluntary, Tracking-Only — No Hidden Blocking)"));
    dTitle->setObjectName(QStringLiteral("CardTitle"));
    auto* addDetoxBtn = new QPushButton(QStringLiteral("+ Start Detox Contract"));
    addDetoxBtn->setObjectName(QStringLiteral("PrimaryButton"));
    connect(addDetoxBtn, &QPushButton::clicked, this, &RewardsPage::openCreateDetoxDialog);
    dTop->addWidget(dTitle);
    dTop->addStretch();
    dTop->addWidget(addDetoxBtn);
    m_detoxLayout = new QVBoxLayout();
    dl->addLayout(dTop);
    dl->addLayout(m_detoxLayout);
    accLay->addWidget(detoxCard);

    // Optional Physical Challenges
    auto* physCard = new QFrame();
    physCard->setObjectName(QStringLiteral("Card"));
    auto* pl = new QVBoxLayout(physCard);
    auto* pTop = new QHBoxLayout();
    auto* pTitle = new QLabel(QStringLiteral("Optional Physical Movement Challenges (Safe Limits Only — Skip if Fatigued or Injured)"));
    pTitle->setObjectName(QStringLiteral("CardTitle"));
    auto* addPhysBtn = new QPushButton(QStringLiteral("+ Add Safe Challenge"));
    connect(addPhysBtn, &QPushButton::clicked, this, &RewardsPage::openAddPhysicalChallengeDialog);
    pTop->addWidget(pTitle);
    pTop->addStretch();
    pTop->addWidget(addPhysBtn);
    m_physLayout = new QVBoxLayout();
    pl->addLayout(pTop);
    pl->addLayout(m_physLayout);
    accLay->addWidget(physCard);

    accScroll->setWidget(accInner);
    auto* accTabLay = new QVBoxLayout(accTab);
    accTabLay->setContentsMargins(0, 0, 0, 0);
    accTabLay->addWidget(accScroll);
    tabs->addTab(accTab, QStringLiteral("Accountability & Detox"));

    // ==================== TAB 4: MP & XP LEDGER ====================
    auto* ledTab = new QWidget();
    auto* ledLay = new QHBoxLayout(ledTab);
    ledLay->setContentsMargins(12, 12, 12, 12);
    ledLay->setSpacing(12);

    auto* mpBox = new QVBoxLayout();
    auto* mpLbl = new QLabel(QStringLiteral("Momentum Points (MP) Transaction History"));
    mpLbl->setObjectName(QStringLiteral("CardTitle"));
    m_mpLedger = new QTableWidget(0, 4);
    m_mpLedger->setHorizontalHeaderLabels({QStringLiteral("Amount"), QStringLiteral("Balance"), QStringLiteral("Description"), QStringLiteral("When")});
    m_mpLedger->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_mpLedger->verticalHeader()->setVisible(false);
    mpBox->addWidget(mpLbl);
    mpBox->addWidget(m_mpLedger, 1);

    auto* xpBox = new QVBoxLayout();
    auto* xpLbl = new QLabel(QStringLiteral("Permanent XP History"));
    xpLbl->setObjectName(QStringLiteral("CardTitle"));
    m_xpLedger = new QTableWidget(0, 4);
    m_xpLedger->setHorizontalHeaderLabels({QStringLiteral("+XP"), QStringLiteral("Total XP"), QStringLiteral("Description"), QStringLiteral("When")});
    m_xpLedger->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_xpLedger->verticalHeader()->setVisible(false);
    xpBox->addWidget(xpLbl);
    xpBox->addWidget(m_xpLedger, 1);

    ledLay->addLayout(mpBox, 1);
    ledLay->addLayout(xpBox, 1);
    tabs->addTab(ledTab, QStringLiteral("MP & XP Ledger"));

    root->addWidget(tabs, 1);

    connect(&m_app, &ApplicationController::dataChanged, this, &RewardsPage::refresh);
    refresh();
}

void RewardsPage::refresh() {
    const auto prog = m_app.gamification().currentProgression();
    m_mpHeaderLabel->setText(QStringLiteral("%1 MP Available").arg(prog.mpBalance));
    m_xpHeaderLabel->setText(QStringLiteral("Level %1 (%2) — %3 Permanent XP").arg(prog.level).arg(prog.levelTitle).arg(prog.totalXp));

    refreshShop();
    refreshAchievementsAndQuests();
    refreshAccountabilityAndDetox();
    refreshLedger();
}

void RewardsPage::refreshShop() {
    clearBox(m_shopLayout);
    clearBox(m_vouchersLayout);

    const int bal = m_app.gamification().mpBalance();
    for (const auto& item : m_app.rewards().listRewards(true)) {
        auto* card = new QFrame();
        card->setObjectName(QStringLiteral("Card"));
        auto* cl = new QHBoxLayout(card);
        cl->setContentsMargins(14, 12, 14, 12);

        auto* info = new QVBoxLayout();
        auto* title = new QLabel(QStringLiteral("[%1] %2").arg(item.category, item.title));
        title->setObjectName(QStringLiteral("CardTitle"));
        auto* desc = new QLabel(item.description);
        desc->setObjectName(QStringLiteral("SecondaryText"));
        desc->setWordWrap(true);
        info->addWidget(title);
        info->addWidget(desc);

        auto* redeemBtn = new QPushButton(QStringLiteral("Redeem (%1 MP)").arg(item.costMp));
        redeemBtn->setObjectName(QStringLiteral("PrimaryButton"));
        redeemBtn->setEnabled(bal >= item.costMp);
        connect(redeemBtn, &QPushButton::clicked, this, [this, item]() {
            if (QMessageBox::question(this, QStringLiteral("Confirm Reward Redemption"),
                QStringLiteral("Redeem \"%1\" for %2 MP?").arg(item.title).arg(item.costMp)) == QMessageBox::Yes) {
                QString err;
                auto voucher = m_app.rewards().redeemReward(item.id, QString(), &err);
                if (!voucher) {
                    QMessageBox::warning(this, QStringLiteral("Redemption Failed"), err);
                } else {
                    QMessageBox::information(this, QStringLiteral("Voucher Issued"),
                        QStringLiteral("Enjoy your reward!\nVoucher Code: %1").arg(voucher->voucherCode));
                }
            }
        });

        auto* delBtn = new QPushButton(QStringLiteral("Delete"));
        delBtn->setObjectName(QStringLiteral("DangerButton"));
        connect(delBtn, &QPushButton::clicked, this, [this, id = item.id]() {
            m_app.rewards().deleteReward(id);
            refresh();
        });

        cl->addLayout(info, 1);
        cl->addWidget(redeemBtn);
        cl->addWidget(delBtn);
        m_shopLayout->addWidget(card);
    }
    m_shopLayout->addStretch();

    for (const auto& v : m_app.rewards().listRedemptions()) {
        auto* card = new QFrame();
        card->setObjectName(QStringLiteral("ElevatedCard"));
        auto* cl = new QHBoxLayout(card);
        cl->setContentsMargins(12, 8, 12, 8);
        auto* lbl = new QLabel(QStringLiteral("<b>%1</b> (%2 MP)<br><span style='color:#A5A5A5'>%3 • %4</span>")
            .arg(v.rewardTitle.toHtmlEscaped())
            .arg(v.costMp)
            .arg(v.voucherCode, timeutil::utcIsoToLocalDisplay(v.redeemedAtUtc, QStringLiteral("MM-dd hh:mm"))));
        auto* useBtn = new QPushButton(v.status == QLatin1String("used") ? QStringLiteral("Used") : QStringLiteral("Mark Used"));
        useBtn->setEnabled(v.status != QLatin1String("used"));
        connect(useBtn, &QPushButton::clicked, this, [this, id = v.id]() {
            m_app.rewards().markVoucherUsed(id);
            refresh();
        });
        cl->addWidget(lbl, 1);
        cl->addWidget(useBtn);
        m_vouchersLayout->addWidget(card);
    }
    m_vouchersLayout->addStretch();
}

void RewardsPage::refreshAchievementsAndQuests() {
    clearBox(m_achLayout);
    clearBox(m_questLayout);

    const QString filter = m_achCatCombo->currentText();
    for (const auto& a : m_app.achievements().allAchievements()) {
        if (filter != QLatin1String("All") && a.category != filter) continue;
        auto* card = new QFrame();
        card->setObjectName(a.unlocked ? QStringLiteral("Card") : QStringLiteral("ElevatedCard"));
        auto* cl = new QHBoxLayout(card);
        cl->setContentsMargins(12, 10, 12, 10);
        auto* statusLbl = new QLabel(a.unlocked ? QStringLiteral("★") : QStringLiteral("○"));
        statusLbl->setStyleSheet(a.unlocked
            ? QStringLiteral("font-size: 18px; color: #F49A45;")
            : QStringLiteral("font-size: 18px; color: #555555;"));
        auto* info = new QVBoxLayout();
        auto* t = new QLabel(QStringLiteral("%1  [%2]").arg(a.name, a.category));
        t->setStyleSheet(a.unlocked ? QStringLiteral("font-weight: 700; color: #F4F4F4;") : QStringLiteral("font-weight: 600; color: #A5A5A5;"));
        auto* d = new QLabel(a.description + QStringLiteral(" (") + a.criteriaText + QStringLiteral(")"));
        d->setObjectName(QStringLiteral("MutedText"));
        d->setWordWrap(true);
        info->addWidget(t);
        info->addWidget(d);
        auto* rew = new QLabel(QStringLiteral("+%1 MP / +%2 XP").arg(a.mpReward).arg(a.xpReward));
        rew->setObjectName(a.unlocked ? QStringLiteral("AccentText") : QStringLiteral("MutedText"));

        cl->addWidget(statusLbl);
        cl->addLayout(info, 1);
        cl->addWidget(rew);
        m_achLayout->addWidget(card);
    }
    m_achLayout->addStretch();

    for (const auto& q : m_app.quests().listQuests()) {
        auto* card = new QFrame();
        card->setObjectName(QStringLiteral("Card"));
        auto* cl = new QVBoxLayout(card);
        cl->setContentsMargins(12, 10, 12, 10);
        auto* top = new QHBoxLayout();
        auto* lbl = new QLabel(QStringLiteral("[%1] %2").arg(q.scope.toUpper(), q.title));
        lbl->setObjectName(QStringLiteral("CardTitle"));
        auto* rew = new QLabel(QStringLiteral("+%1 MP / +%2 XP").arg(q.mpReward).arg(q.xpReward));
        rew->setObjectName(QStringLiteral("AccentText"));
        top->addWidget(lbl, 1);
        top->addWidget(rew);
        auto* desc = new QLabel(QStringLiteral("%1 (%2 / %3)").arg(q.description).arg(q.currentValue).arg(q.targetValue));
        desc->setObjectName(QStringLiteral("SecondaryText"));
        desc->setWordWrap(true);
        auto* bar = new QProgressBar();
        bar->setRange(0, qMax(1, q.targetValue));
        bar->setValue(qBound(0, q.currentValue, q.targetValue));
        cl->addLayout(top);
        cl->addWidget(desc);
        cl->addWidget(bar);
        m_questLayout->addWidget(card);
    }
    m_questLayout->addStretch();
}

void RewardsPage::refreshAccountabilityAndDetox() {
    const auto assess = m_app.consequences().assessEscalation(false, false);
    m_escalationSummary->setText(QStringLiteral("Current Unexplained Escalation Assessment: %1").arg(assess.summary));

    const auto hist = m_app.consequences().listHistory(25);
    m_conseqTable->setRowCount(hist.size());
    for (int i = 0; i < hist.size(); ++i) {
        const auto& c = hist[i];
        m_conseqTable->setItem(i, 0, new QTableWidgetItem(c.localDate));
        m_conseqTable->setItem(i, 1, new QTableWidgetItem(c.consequenceCode));
        m_conseqTable->setItem(i, 2, new QTableWidgetItem(QStringLiteral("Lv.%1").arg(c.escalationLevel)));
        m_conseqTable->setItem(i, 3, new QTableWidgetItem(QStringLiteral("-%1 MP").arg(c.mpDeducted)));
        m_conseqTable->setItem(i, 4, new QTableWidgetItem(c.correctiveAction + QStringLiteral(" | ") + c.reason));
    }

    clearBox(m_detoxLayout);
    for (const auto& d : m_app.consequences().listDetoxContracts()) {
        auto* row = new QFrame();
        row->setObjectName(QStringLiteral("ElevatedCard"));
        auto* rl = new QHBoxLayout(row);
        rl->setContentsMargins(10, 8, 10, 8);
        auto* lbl = new QLabel(QStringLiteral("<b>%1</b> — Platforms: %2 | %3d | Status: %4 | Overrides: %5")
            .arg(d.title.toHtmlEscaped(), d.platforms.toHtmlEscaped())
            .arg(d.durationDays)
            .arg(d.status, QString::number(d.overrideCount)));
        lbl->setWordWrap(true);
        rl->addWidget(lbl, 1);
        if (d.status == QLatin1String("active")) {
            auto* ovBtn = new QPushButton(QStringLiteral("Emergency Override"));
            ovBtn->setObjectName(QStringLiteral("DangerButton"));
            connect(ovBtn, &QPushButton::clicked, this, [this, id = d.id]() {
                bool ok = false;
                QString reason = QInputDialog::getText(this, QStringLiteral("Emergency Override"),
                    QStringLiteral("Record reason transparently:"), QLineEdit::Normal, QString(), &ok);
                if (ok) {
                    m_app.consequences().emergencyOverrideDetox(id, reason);
                    refresh();
                }
            });
            auto* compBtn = new QPushButton(QStringLiteral("Complete"));
            compBtn->setObjectName(QStringLiteral("SuccessButton"));
            connect(compBtn, &QPushButton::clicked, this, [this, id = d.id]() {
                m_app.consequences().completeDetoxContract(id);
                refresh();
            });
            rl->addWidget(ovBtn);
            rl->addWidget(compBtn);
        }
        m_detoxLayout->addWidget(row);
    }

    clearBox(m_physLayout);
    for (const auto& p : m_app.consequences().listPhysicalChallenges()) {
        auto* row = new QFrame();
        row->setObjectName(QStringLiteral("ElevatedCard"));
        auto* rl = new QHBoxLayout(row);
        rl->setContentsMargins(10, 8, 10, 8);
        auto* lbl = new QLabel(QStringLiteral("<b>%1</b> (Safe limit: %2) — Completed %3x<br><span style='color:#A5A5A5'>%4</span>")
            .arg(p.title.toHtmlEscaped(), p.safeLimit.toHtmlEscaped())
            .arg(p.completedCount)
            .arg(p.notes.toHtmlEscaped()));
        lbl->setWordWrap(true);
        auto* doneBtn = new QPushButton(QStringLiteral("Log Voluntary Movement"));
        connect(doneBtn, &QPushButton::clicked, this, [this, id = p.id]() {
            if (QMessageBox::question(this, QStringLiteral("Safety Check"),
                QStringLiteral("Are you feeling well, rested, and free of pain or injury?")) == QMessageBox::Yes) {
                m_app.consequences().completePhysicalChallenge(id, false);
                refresh();
            }
        });
        rl->addWidget(lbl, 1);
        rl->addWidget(doneBtn);
        m_physLayout->addWidget(row);
    }
}

void RewardsPage::refreshLedger() {
    const auto mps = m_app.gamificationRepo().listPointsTransactions(100);
    m_mpLedger->setRowCount(mps.size());
    for (int i = 0; i < mps.size(); ++i) {
        const auto& t = mps[i];
        m_mpLedger->setItem(i, 0, new QTableWidgetItem(t.amount >= 0 ? QStringLiteral("+%1").arg(t.amount) : QString::number(t.amount)));
        m_mpLedger->setItem(i, 1, new QTableWidgetItem(QString::number(t.balanceAfter)));
        m_mpLedger->setItem(i, 2, new QTableWidgetItem(t.description));
        m_mpLedger->setItem(i, 3, new QTableWidgetItem(timeutil::utcIsoToLocalDisplay(t.createdAtUtc, QStringLiteral("MM-dd hh:mm"))));
    }

    const auto xps = m_app.gamificationRepo().listXpTransactions(100);
    m_xpLedger->setRowCount(xps.size());
    for (int i = 0; i < xps.size(); ++i) {
        const auto& t = xps[i];
        m_xpLedger->setItem(i, 0, new QTableWidgetItem(QStringLiteral("+%1").arg(t.amount)));
        m_xpLedger->setItem(i, 1, new QTableWidgetItem(QString::number(t.totalXpAfter)));
        m_xpLedger->setItem(i, 2, new QTableWidgetItem(t.description));
        m_xpLedger->setItem(i, 3, new QTableWidgetItem(timeutil::utcIsoToLocalDisplay(t.createdAtUtc, QStringLiteral("MM-dd hh:mm"))));
    }
}

void RewardsPage::openCreateRewardDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Create Custom Reward"));
    theme::applyDarkTitleBar(&dlg);
    auto* lay = new QFormLayout(&dlg);
    auto* titleEd = new QLineEdit();
    auto* descEd = new QLineEdit();
    auto* catBox = new QComboBox();
    catBox->addItems({QStringLiteral("Music"), QStringLiteral("Movies"), QStringLiteral("Web series"),
                      QStringLiteral("Gaming"), QStringLiteral("Hobbies"), QStringLiteral("Custom personal rewards")});
    auto* costSpin = new QSpinBox();
    costSpin->setRange(5, 5000);
    costSpin->setValue(60);
    costSpin->setSuffix(QStringLiteral(" MP"));

    lay->addRow(QStringLiteral("Reward Title:"), titleEd);
    lay->addRow(QStringLiteral("Description:"), descEd);
    lay->addRow(QStringLiteral("Category:"), catBox);
    lay->addRow(QStringLiteral("Cost (MP):"), costSpin);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addRow(btns);

    if (dlg.exec() == QDialog::Accepted && !titleEd->text().trimmed().isEmpty()) {
        RewardItem item;
        item.title = titleEd->text();
        item.description = descEd->text();
        item.category = catBox->currentText();
        item.costMp = costSpin->value();
        m_app.rewards().createReward(item);
        refresh();
    }
}

void RewardsPage::openLogConsequenceDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Confirmed Accountability Check-in"));
    theme::applyDarkTitleBar(&dlg);
    dlg.resize(460, 320);
    auto* lay = new QFormLayout(&dlg);

    auto* ruleBox = new QComboBox();
    for (const auto& r : m_app.consequences().listRules()) {
        ruleBox->addItem(QStringLiteral("%1 (-%2 MP)").arg(r.title).arg(r.mpDeduction), r.code);
    }
    auto* reasonEd = new QLineEdit();
    auto* validCb = new QCheckBox(QStringLiteral("I had a valid / unavoidable reason (health, emergency)"));
    auto* unrealCb = new QCheckBox(QStringLiteral("The target workload was unrealistic"));
    auto* actionBox = new QComboBox();
    actionBox->addItems(m_app.consequences().assessEscalation(false, false).suggestedCorrectiveActions);

    lay->addRow(QStringLiteral("Behaviour:"), ruleBox);
    lay->addRow(QStringLiteral("What happened:"), reasonEd);
    lay->addRow(QString(), validCb);
    lay->addRow(QString(), unrealCb);
    lay->addRow(QStringLiteral("Corrective Action:"), actionBox);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addRow(btns);

    if (dlg.exec() == QDialog::Accepted) {
        m_app.consequences().applyConsequence(ruleBox->currentData().toString(),
                                              reasonEd->text(),
                                              actionBox->currentText(),
                                              validCb->isChecked(),
                                              unrealCb->isChecked(),
                                              true);
        refresh();
    }
}

void RewardsPage::openCreateDetoxDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Start Voluntary Digital Detox Contract"));
    theme::applyDarkTitleBar(&dlg);
    auto* lay = new QFormLayout(&dlg);

    auto* titleEd = new QLineEdit(QStringLiteral("Social Media Reset"));
    auto* platEd = new QLineEdit(QStringLiteral("YouTube Shorts, Instagram, Reddit"));
    auto* daysSpin = new QSpinBox();
    daysSpin->setRange(1, 30);
    daysSpin->setValue(1);
    daysSpin->setSuffix(QStringLiteral(" days"));

    lay->addRow(QStringLiteral("Contract Title:"), titleEd);
    lay->addRow(QStringLiteral("Platforms to Avoid:"), platEd);
    lay->addRow(QStringLiteral("Duration:"), daysSpin);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addRow(btns);

    if (dlg.exec() == QDialog::Accepted) {
        m_app.consequences().createDetoxContract(titleEd->text(), platEd->text(), daysSpin->value());
        refresh();
    }
}

void RewardsPage::openAddPhysicalChallengeDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Add Optional Safe Movement Challenge"));
    theme::applyDarkTitleBar(&dlg);
    auto* lay = new QFormLayout(&dlg);

    auto* titleEd = new QLineEdit();
    auto* limitEd = new QLineEdit(QStringLiteral("10 reps / 5 min"));
    auto* notesEd = new QLineEdit(QStringLiteral("Stop if tired or sore"));

    lay->addRow(QStringLiteral("Challenge:"), titleEd);
    lay->addRow(QStringLiteral("Safe Limit:"), limitEd);
    lay->addRow(QStringLiteral("Safety Notes:"), notesEd);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addRow(btns);

    if (dlg.exec() == QDialog::Accepted && !titleEd->text().trimmed().isEmpty()) {
        m_app.consequences().addPhysicalChallenge(titleEd->text(), limitEd->text(), notesEd->text());
        refresh();
    }
}

} // namespace momentum
