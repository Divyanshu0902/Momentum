#include "NorthStarDialog.h"
#include "../../core/Theme.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QTabWidget>
#include <QTextEdit>
#include <QVBoxLayout>

namespace momentum {

NorthStarDialog::NorthStarDialog(ApplicationController& app, bool isOnboarding, QWidget* parent)
    : QDialog(parent), m_app(app), m_isOnboarding(isOnboarding) {
    setWindowTitle(QStringLiteral("YOUR NORTH STAR — Personal Identity & Constructive Dialogue"));
    resize(780, 640);
    theme::applyDarkTitleBar(this);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 20, 20, 20);
    root->setSpacing(14);

    auto* title = new QLabel(QStringLiteral("YOUR NORTH STAR"));
    title->setObjectName(QStringLiteral("SectionTitle"));
    auto* sub = new QLabel(isOnboarding
        ? QStringLiteral("Optional first-launch reflection. You can skip any question and edit your answers anytime.")
        : QStringLiteral("Reconnect with who you are becoming, curate personal reminders, and replace harsh self-talk with constructive responses."));
    sub->setObjectName(QStringLiteral("SecondaryText"));
    sub->setWordWrap(true);
    root->addWidget(title);
    root->addWidget(sub);

    auto* tabs = new QTabWidget(this);

    // Tab 1: 7 Reflection Questions
    auto* qScroll = new QScrollArea();
    qScroll->setWidgetResizable(true);
    auto* qContainer = new QWidget();
    auto* qLayout = new QVBoxLayout(qContainer);
    qLayout->setSpacing(12);

    const auto questions = m_app.northStarRepo().listNorthStarQuestions();
    for (const auto& q : questions) {
        auto* card = new QFrame();
        card->setObjectName(QStringLiteral("Card"));
        auto* cl = new QVBoxLayout(card);
        auto* ql = new QLabel(QStringLiteral("%1. %2").arg(q.sortOrder).arg(q.questionText));
        ql->setObjectName(QStringLiteral("CardTitle"));
        ql->setWordWrap(true);
        auto* ed = new QTextEdit();
        ed->setPlainText(q.answerText);
        ed->setMaximumHeight(74);
        ed->setPlaceholderText(QStringLiteral("Write an honest, grounded reflection..."));
        cl->addWidget(ql);
        cl->addWidget(ed);
        qLayout->addWidget(card);
        m_questionEditors.append({q.questionKey, ed});
    }
    qLayout->addStretch();
    qScroll->setWidget(qContainer);
    tabs->addTab(qScroll, QStringLiteral("North Star Reflection (7 Questions)"));

    // Tab 2: Personal Reminder Library
    auto* remTab = new QWidget();
    auto* remLay = new QVBoxLayout(remTab);
    auto* remForm = new QHBoxLayout();
    m_remCategory = new QComboBox();
    m_remCategory->addItems({
        QStringLiteral("Career aspirations"),
        QStringLiteral("Personal identity"),
        QStringLiteral("Self-trust"),
        QStringLiteral("Discipline"),
        QStringLiteral("Overcoming procrastination"),
        QStringLiteral("Long-term goals"),
        QStringLiteral("Future self"),
        QStringLiteral("Recovery after setbacks")
    });
    m_remMessage = new QLineEdit();
    m_remMessage->setPlaceholderText(QStringLiteral("Add a personal constructive reminder..."));
    auto* addRemBtn = new QPushButton(QStringLiteral("Add Reminder"));
    addRemBtn->setObjectName(QStringLiteral("PrimaryButton"));
    connect(addRemBtn, &QPushButton::clicked, this, &NorthStarDialog::addPersonalReminder);

    remForm->addWidget(m_remCategory, 1);
    remForm->addWidget(m_remMessage, 2);
    remForm->addWidget(addRemBtn);
    remLay->addLayout(remForm);

    m_remList = new QListWidget();
    remLay->addWidget(m_remList, 1);

    auto* remActions = new QHBoxLayout();
    auto* toggleRemBtn = new QPushButton(QStringLiteral("Enable / Disable"));
    auto* delRemBtn = new QPushButton(QStringLiteral("Delete Selected"));
    delRemBtn->setObjectName(QStringLiteral("DangerButton"));
    connect(toggleRemBtn, &QPushButton::clicked, this, &NorthStarDialog::toggleSelectedReminder);
    connect(delRemBtn, &QPushButton::clicked, this, &NorthStarDialog::deleteSelectedReminder);
    remActions->addStretch();
    remActions->addWidget(toggleRemBtn);
    remActions->addWidget(delRemBtn);
    remLay->addLayout(remActions);
    tabs->addTab(remTab, QStringLiteral("Reminder Library"));

    // Tab 3: Negative Thought -> Constructive Response
    auto* thTab = new QWidget();
    auto* thLay = new QVBoxLayout(thTab);
    auto* thNote = new QLabel(QStringLiteral("User-authored self-reflection pairs (stored 100% locally; no automated AI diagnosis)."));
    thNote->setObjectName(QStringLiteral("SecondaryText"));
    thLay->addWidget(thNote);

    auto* thForm = new QHBoxLayout();
    m_negInput = new QLineEdit();
    m_negInput->setPlaceholderText(QStringLiteral("Recurring negative thought (e.g. \"I'm lazy.\")"));
    m_altInput = new QLineEdit();
    m_altInput->setPlaceholderText(QStringLiteral("Constructive alternative..."));
    auto* addThBtn = new QPushButton(QStringLiteral("Add Reframe"));
    addThBtn->setObjectName(QStringLiteral("PrimaryButton"));
    connect(addThBtn, &QPushButton::clicked, this, &NorthStarDialog::addNegativeThought);
    thForm->addWidget(m_negInput, 1);
    thForm->addWidget(m_altInput, 1);
    thForm->addWidget(addThBtn);
    thLay->addLayout(thForm);

    m_thoughtList = new QListWidget();
    thLay->addWidget(m_thoughtList, 1);

    auto* thActions = new QHBoxLayout();
    auto* delThBtn = new QPushButton(QStringLiteral("Delete Selected"));
    delThBtn->setObjectName(QStringLiteral("DangerButton"));
    connect(delThBtn, &QPushButton::clicked, this, &NorthStarDialog::deleteSelectedThought);
    thActions->addStretch();
    thActions->addWidget(delThBtn);
    thLay->addLayout(thActions);
    tabs->addTab(thTab, QStringLiteral("Constructive Reframes"));

    root->addWidget(tabs, 1);

    auto* footer = new QHBoxLayout();
    if (isOnboarding) {
        auto* skipBtn = new QPushButton(QStringLiteral("Skip for Now"));
        connect(skipBtn, &QPushButton::clicked, this, [this]() {
            m_app.northStarRepo().setSetting(QStringLiteral("onboarding.completed"), QStringLiteral("1"));
            accept();
        });
        footer->addWidget(skipBtn);
    }
    footer->addStretch();
    auto* saveBtn = new QPushButton(QStringLiteral("Save && Continue"));
    saveBtn->setObjectName(QStringLiteral("PrimaryButton"));
    connect(saveBtn, &QPushButton::clicked, this, &NorthStarDialog::saveNorthStarAnswers);
    footer->addWidget(saveBtn);
    root->addLayout(footer);

    reloadReminders();
    reloadThoughts();
}

void NorthStarDialog::saveNorthStarAnswers() {
    for (const auto& pair : m_questionEditors) {
        m_app.northStarRepo().saveNorthStarAnswer(pair.first, pair.second->toPlainText().trimmed());
    }
    m_app.northStarRepo().setSetting(QStringLiteral("onboarding.completed"), QStringLiteral("1"));
    emit m_app.dataChanged();
    accept();
}

void NorthStarDialog::reloadReminders() {
    m_remList->clear();
    const auto list = m_app.northStarRepo().listReminders(false);
    for (const auto& r : list) {
        const QString badge = r.isBuiltin ? QStringLiteral("[Built-in]") : QStringLiteral("[Personal]");
        const QString state = r.isEnabled ? QStringLiteral("ON") : QStringLiteral("OFF");
        auto* item = new QListWidgetItem(QStringLiteral("%1 (%2) [%3] — %4").arg(badge, state, r.category, r.message));
        item->setData(Qt::UserRole, r.id);
        item->setData(Qt::UserRole + 1, r.category);
        item->setData(Qt::UserRole + 2, r.message);
        item->setData(Qt::UserRole + 3, r.isEnabled);
        item->setData(Qt::UserRole + 4, r.isBuiltin);
        m_remList->addItem(item);
    }
}

void NorthStarDialog::addPersonalReminder() {
    const QString msg = m_remMessage->text().trimmed();
    if (msg.isEmpty()) return;
    m_app.northStarRepo().createReminder(m_remCategory->currentText(), msg);
    m_remMessage->clear();
    reloadReminders();
}

void NorthStarDialog::toggleSelectedReminder() {
    auto* item = m_remList->currentItem();
    if (!item) return;
    const qint64 id = item->data(Qt::UserRole).toLongLong();
    const QString cat = item->data(Qt::UserRole + 1).toString();
    const QString msg = item->data(Qt::UserRole + 2).toString();
    const bool enabled = item->data(Qt::UserRole + 3).toBool();
    m_app.northStarRepo().updateReminder(id, cat, msg, !enabled);
    reloadReminders();
}

void NorthStarDialog::deleteSelectedReminder() {
    auto* item = m_remList->currentItem();
    if (!item) return;
    const qint64 id = item->data(Qt::UserRole).toLongLong();
    m_app.northStarRepo().deleteReminder(id);
    reloadReminders();
}

void NorthStarDialog::reloadThoughts() {
    m_thoughtList->clear();
    for (const auto& t : m_app.northStarRepo().listNegativeThoughts()) {
        auto* item = new QListWidgetItem(QStringLiteral("\"%1\"  →  \"%2\"").arg(t.negativeThought, t.constructiveAlternative));
        item->setData(Qt::UserRole, t.id);
        m_thoughtList->addItem(item);
    }
}

void NorthStarDialog::addNegativeThought() {
    const QString neg = m_negInput->text().trimmed();
    const QString alt = m_altInput->text().trimmed();
    if (neg.isEmpty() || alt.isEmpty()) return;
    m_app.northStarRepo().createNegativeThought(neg, alt);
    m_negInput->clear();
    m_altInput->clear();
    reloadThoughts();
}

void NorthStarDialog::deleteSelectedThought() {
    auto* item = m_thoughtList->currentItem();
    if (!item) return;
    m_app.northStarRepo().deleteNegativeThought(item->data(Qt::UserRole).toLongLong());
    reloadThoughts();
}

} // namespace momentum
