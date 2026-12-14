#include "DatabaseManager.h"
#include "../utils/TimeUtils.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QStandardPaths>
#include <QTextStream>

namespace momentum {

DatabaseTransaction::DatabaseTransaction(QSqlDatabase db)
    : m_db(db) {
    if (m_db.isOpen()) {
        m_active = m_db.transaction();
    }
}

DatabaseTransaction::~DatabaseTransaction() {
    if (m_active && !m_committed) {
        m_db.rollback();
    }
}

bool DatabaseTransaction::commit() {
    if (!m_active || m_committed) return false;
    m_committed = m_db.commit();
    m_active = false;
    return m_committed;
}

void DatabaseTransaction::rollback() {
    if (m_active && !m_committed) {
        m_db.rollback();
        m_active = false;
    }
}

DatabaseManager::DatabaseManager(const QString& dbPath, const QString& connectionName)
    : m_dbPath(dbPath.isEmpty() ? defaultDatabasePath() : dbPath),
      m_connectionName(connectionName) {
}

DatabaseManager::~DatabaseManager() {
    close();
}

QString DatabaseManager::defaultDatabasePath() {
    QString baseDir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (baseDir.isEmpty()) {
        baseDir = QDir::homePath() + QStringLiteral("/AppData/Local/Momentum");
    }
    return QDir(baseDir).filePath(QStringLiteral("momentum.db"));
}

bool DatabaseManager::initialize(QString* errorOut) {
    if (m_initialized) return true;

    if (m_dbPath != QLatin1String(":memory:")) {
        QFileInfo fi(m_dbPath);
        QDir dir = fi.absoluteDir();
        if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
            if (errorOut) *errorOut = QStringLiteral("Failed to create database directory: ") + dir.absolutePath();
            return false;
        }
    }

    if (!openConnection(errorOut)) return false;
    if (!configurePragmas(errorOut)) return false;
    if (!runMigrations(errorOut)) return false;
    if (!seedInitialData(errorOut)) return false;

    m_initialized = true;
    return true;
}

void DatabaseManager::close() {
    if (QSqlDatabase::contains(m_connectionName)) {
        {
            QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
            if (db.isOpen()) {
                db.close();
            }
        }
        QSqlDatabase::removeDatabase(m_connectionName);
    }
    m_initialized = false;
}

QSqlDatabase DatabaseManager::database() const {
    return QSqlDatabase::database(m_connectionName, false);
}

int DatabaseManager::schemaVersion() const {
    QSqlDatabase db = database();
    if (!db.isOpen()) return 0;
    QSqlQuery q(db);
    if (!q.exec(QStringLiteral("SELECT COALESCE(MAX(version), 0) FROM schema_migrations"))) {
        return 0;
    }
    if (q.next()) {
        return q.value(0).toInt();
    }
    return 0;
}

bool DatabaseManager::openConnection(QString* errorOut) {
    QSqlDatabase db;
    if (QSqlDatabase::contains(m_connectionName)) {
        db = QSqlDatabase::database(m_connectionName, false);
    } else {
        db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    }
    db.setDatabaseName(m_dbPath);
    if (!db.open()) {
        if (errorOut) *errorOut = db.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::configurePragmas(QString* errorOut) {
    QSqlDatabase db = database();
    QSqlQuery q(db);
    if (!q.exec(QStringLiteral("PRAGMA foreign_keys = ON;"))) {
        if (errorOut) *errorOut = q.lastError().text();
        return false;
    }
    q.exec(QStringLiteral("PRAGMA busy_timeout = 5000;"));
    if (m_dbPath != QLatin1String(":memory:")) {
        q.exec(QStringLiteral("PRAGMA journal_mode = WAL;"));
        q.exec(QStringLiteral("PRAGMA synchronous = NORMAL;"));
    }
    return true;
}

bool DatabaseManager::runMigrations(QString* errorOut) {
    QSqlDatabase db = database();
    QSqlQuery q(db);
    if (!q.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS schema_migrations (version INTEGER PRIMARY KEY, applied_at TEXT NOT NULL);"))) {
        if (errorOut) *errorOut = q.lastError().text();
        return false;
    }

    int ver = schemaVersion();
    if (ver < 1) {
        if (!applyMigrationV1(errorOut)) return false;
    }
    if (ver < 2) {
        if (!applyMigrationV2(errorOut)) return false;
    }
    return true;
}

bool DatabaseManager::applyMigrationV2(QString* errorOut) {
    QSqlDatabase db = database();
    DatabaseTransaction tx(db);
    QSqlQuery q(db);

    const QStringList stmts = {
        QStringLiteral("ALTER TABLE timer_state ADD COLUMN accumulated_break_ms INTEGER NOT NULL DEFAULT 0"),
        QStringLiteral("ALTER TABLE study_sessions ADD COLUMN break_seconds INTEGER NOT NULL DEFAULT 0")
    };
    for (const QString& sql : stmts) {
        if (!q.exec(sql)) {
            if (errorOut) *errorOut = QStringLiteral("Migration v2 failed: ") + q.lastError().text();
            return false;
        }
    }
    q.prepare(QStringLiteral("INSERT OR REPLACE INTO schema_migrations (version, applied_at) VALUES (2, ?)"));
    q.addBindValue(timeutil::nowUtcIso());
    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return false;
    }
    return tx.commit();
}

bool DatabaseManager::applyMigrationV1(QString* errorOut) {
    QSqlDatabase db = database();
    DatabaseTransaction tx(db);

    const QStringList statements = {
        QStringLiteral("CREATE TABLE IF NOT EXISTS application_settings ("
                       "key TEXT PRIMARY KEY, "
                       "value TEXT NOT NULL, "
                       "updated_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS tasks ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "title TEXT NOT NULL, "
                       "description TEXT NOT NULL DEFAULT '', "
                       "status TEXT NOT NULL DEFAULT 'todo', "
                       "priority INTEGER NOT NULL DEFAULT 2, "
                       "is_daily_priority INTEGER NOT NULL DEFAULT 0, "
                       "estimated_minutes INTEGER NOT NULL DEFAULT 30, "
                       "actual_seconds INTEGER NOT NULL DEFAULT 0, "
                       "created_at TEXT NOT NULL, "
                       "completed_at TEXT, "
                       "updated_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS focus_sessions ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "task_id INTEGER REFERENCES tasks(id) ON DELETE SET NULL, "
                       "mode TEXT NOT NULL, "
                       "planned_seconds INTEGER NOT NULL, "
                       "actual_seconds INTEGER NOT NULL, "
                       "status TEXT NOT NULL, "
                       "notes TEXT NOT NULL DEFAULT '', "
                       "started_at TEXT NOT NULL, "
                       "ended_at TEXT NOT NULL, "
                       "local_date TEXT NOT NULL, "
                       "is_emergency_override INTEGER NOT NULL DEFAULT 0)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS study_sessions ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "task_id INTEGER REFERENCES tasks(id) ON DELETE SET NULL, "
                       "actual_seconds INTEGER NOT NULL, "
                       "description TEXT NOT NULL DEFAULT '', "
                       "is_manual INTEGER NOT NULL DEFAULT 0, "
                       "started_at TEXT NOT NULL, "
                       "ended_at TEXT NOT NULL, "
                       "local_date TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS study_milestone_awards ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "local_date TEXT NOT NULL, "
                       "block_key TEXT NOT NULL, "
                       "milestone_minutes INTEGER NOT NULL, "
                       "awarded_at TEXT NOT NULL, "
                       "UNIQUE(block_key, milestone_minutes))"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS distractions ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "session_type TEXT NOT NULL DEFAULT 'general', "
                       "session_id INTEGER DEFAULT 0, "
                       "category TEXT NOT NULL, "
                       "description TEXT NOT NULL, "
                       "is_reviewed INTEGER NOT NULL DEFAULT 0, "
                       "is_dismissed INTEGER NOT NULL DEFAULT 0, "
                       "created_at TEXT NOT NULL, "
                       "local_date TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS daily_commitments ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "local_date TEXT NOT NULL, "
                       "slot_index INTEGER NOT NULL, "
                       "title TEXT NOT NULL, "
                       "description TEXT NOT NULL DEFAULT '', "
                       "estimated_minutes INTEGER NOT NULL DEFAULT 45, "
                       "task_id INTEGER REFERENCES tasks(id) ON DELETE SET NULL, "
                       "completion_criteria TEXT NOT NULL DEFAULT '', "
                       "status TEXT NOT NULL DEFAULT 'pending', "
                       "confirmed_at TEXT, "
                       "completed_at TEXT, "
                       "updated_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS daily_commitment_logs ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "commitment_id INTEGER NOT NULL REFERENCES daily_commitments(id) ON DELETE CASCADE, "
                       "action TEXT NOT NULL, "
                       "details TEXT NOT NULL, "
                       "created_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS daily_reviews ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "local_date TEXT NOT NULL UNIQUE, "
                       "completed_summary TEXT NOT NULL DEFAULT '', "
                       "missed_summary TEXT NOT NULL DEFAULT '', "
                       "blockers TEXT NOT NULL DEFAULT '', "
                       "improvement_plan TEXT NOT NULL DEFAULT '', "
                       "completed_count INTEGER NOT NULL DEFAULT 0, "
                       "total_count INTEGER NOT NULL DEFAULT 0, "
                       "created_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS weekly_reviews ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "week_start_date TEXT NOT NULL UNIQUE, "
                       "summary TEXT NOT NULL DEFAULT '', "
                       "wins TEXT NOT NULL DEFAULT '', "
                       "adjustments TEXT NOT NULL DEFAULT '', "
                       "created_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS streak_records ("
                       "local_date TEXT PRIMARY KEY, "
                       "commitment_pct REAL NOT NULL DEFAULT 0.0, "
                       "study_seconds INTEGER NOT NULL DEFAULT 0, "
                       "review_completed INTEGER NOT NULL DEFAULT 0, "
                       "is_rest_day INTEGER NOT NULL DEFAULT 0, "
                       "is_emergency_pause INTEGER NOT NULL DEFAULT 0, "
                       "qualified INTEGER NOT NULL DEFAULT 0, "
                       "streak_count INTEGER NOT NULL DEFAULT 0, "
                       "evaluated_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS rest_days ("
                       "local_date TEXT PRIMARY KEY, "
                       "kind TEXT NOT NULL, "
                       "reason TEXT NOT NULL DEFAULT '', "
                       "created_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS processed_events ("
                       "event_id TEXT PRIMARY KEY, "
                       "event_type TEXT NOT NULL, "
                       "processed_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS points_transactions ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "event_id TEXT NOT NULL UNIQUE, "
                       "tx_type TEXT NOT NULL, "
                       "amount INTEGER NOT NULL, "
                       "balance_after INTEGER NOT NULL, "
                       "description TEXT NOT NULL, "
                       "related_type TEXT NOT NULL DEFAULT '', "
                       "related_id INTEGER DEFAULT 0, "
                       "created_at TEXT NOT NULL, "
                       "local_date TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS xp_transactions ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "event_id TEXT NOT NULL UNIQUE, "
                       "amount INTEGER NOT NULL, "
                       "total_xp_after INTEGER NOT NULL, "
                       "description TEXT NOT NULL, "
                       "related_type TEXT NOT NULL DEFAULT '', "
                       "related_id INTEGER DEFAULT 0, "
                       "created_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS user_levels ("
                       "level INTEGER PRIMARY KEY, "
                       "title TEXT NOT NULL, "
                       "min_xp INTEGER NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS achievements ("
                       "code TEXT PRIMARY KEY, "
                       "name TEXT NOT NULL, "
                       "description TEXT NOT NULL, "
                       "icon TEXT NOT NULL, "
                       "category TEXT NOT NULL, "
                       "criteria_text TEXT NOT NULL, "
                       "mp_reward INTEGER NOT NULL DEFAULT 0, "
                       "xp_reward INTEGER NOT NULL DEFAULT 0)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS unlocked_achievements ("
                       "achievement_code TEXT PRIMARY KEY REFERENCES achievements(code) ON DELETE CASCADE, "
                       "unlocked_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS rewards ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "title TEXT NOT NULL, "
                       "description TEXT NOT NULL DEFAULT '', "
                       "category TEXT NOT NULL, "
                       "cost_mp INTEGER NOT NULL, "
                       "is_active INTEGER NOT NULL DEFAULT 1, "
                       "created_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS reward_redemptions ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "reward_id INTEGER REFERENCES rewards(id) ON DELETE SET NULL, "
                       "reward_title TEXT NOT NULL, "
                       "cost_mp INTEGER NOT NULL, "
                       "voucher_code TEXT NOT NULL UNIQUE, "
                       "status TEXT NOT NULL DEFAULT 'active', "
                       "redeemed_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS consequences ("
                       "code TEXT PRIMARY KEY, "
                       "title TEXT NOT NULL, "
                       "description TEXT NOT NULL, "
                       "mp_deduction INTEGER NOT NULL, "
                       "is_enabled INTEGER NOT NULL DEFAULT 1)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS consequence_history ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "consequence_code TEXT NOT NULL, "
                       "escalation_level INTEGER NOT NULL DEFAULT 0, "
                       "mp_deducted INTEGER NOT NULL DEFAULT 0, "
                       "reason TEXT NOT NULL, "
                       "corrective_action TEXT NOT NULL DEFAULT '', "
                       "confirmed_by_user INTEGER NOT NULL DEFAULT 1, "
                       "created_at TEXT NOT NULL, "
                       "local_date TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS detox_contracts ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "title TEXT NOT NULL, "
                       "platforms TEXT NOT NULL, "
                       "duration_days INTEGER NOT NULL, "
                       "start_at TEXT NOT NULL, "
                       "end_at TEXT NOT NULL, "
                       "status TEXT NOT NULL DEFAULT 'active', "
                       "override_count INTEGER NOT NULL DEFAULT 0, "
                       "last_override_reason TEXT NOT NULL DEFAULT '', "
                       "created_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS physical_challenges ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "title TEXT NOT NULL, "
                       "safe_limit TEXT NOT NULL, "
                       "notes TEXT NOT NULL DEFAULT '', "
                       "is_enabled INTEGER NOT NULL DEFAULT 1, "
                       "completed_count INTEGER NOT NULL DEFAULT 0, "
                       "last_completed_at TEXT)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS boss_battles ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "name TEXT NOT NULL, "
                       "description TEXT NOT NULL DEFAULT '', "
                       "difficulty TEXT NOT NULL, "
                       "status TEXT NOT NULL DEFAULT 'active', "
                       "was_abandoned INTEGER NOT NULL DEFAULT 0, "
                       "mp_reward INTEGER NOT NULL DEFAULT 50, "
                       "xp_reward INTEGER NOT NULL DEFAULT 150, "
                       "start_date TEXT NOT NULL, "
                       "target_date TEXT NOT NULL, "
                       "completed_at TEXT, "
                       "created_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS boss_objectives ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "boss_id INTEGER NOT NULL REFERENCES boss_battles(id) ON DELETE CASCADE, "
                       "title TEXT NOT NULL, "
                       "linked_task_id INTEGER REFERENCES tasks(id) ON DELETE SET NULL, "
                       "is_completed INTEGER NOT NULL DEFAULT 0, "
                       "sort_order INTEGER NOT NULL DEFAULT 0)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS quests ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "code TEXT NOT NULL UNIQUE, "
                       "scope TEXT NOT NULL, "
                       "title TEXT NOT NULL, "
                       "description TEXT NOT NULL, "
                       "metric_type TEXT NOT NULL, "
                       "target_value INTEGER NOT NULL, "
                       "current_value INTEGER NOT NULL DEFAULT 0, "
                       "mp_reward INTEGER NOT NULL, "
                       "xp_reward INTEGER NOT NULL, "
                       "period_key TEXT NOT NULL, "
                       "is_completed INTEGER NOT NULL DEFAULT 0, "
                       "reward_claimed INTEGER NOT NULL DEFAULT 0, "
                       "is_enabled INTEGER NOT NULL DEFAULT 1)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS north_star_responses ("
                       "question_key TEXT PRIMARY KEY, "
                       "question_text TEXT NOT NULL, "
                       "answer_text TEXT NOT NULL DEFAULT '', "
                       "sort_order INTEGER NOT NULL DEFAULT 0, "
                       "updated_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS personal_reminders ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "category TEXT NOT NULL, "
                       "message TEXT NOT NULL, "
                       "is_builtin INTEGER NOT NULL DEFAULT 0, "
                       "is_enabled INTEGER NOT NULL DEFAULT 1, "
                       "created_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS negative_thoughts ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "negative_thought TEXT NOT NULL, "
                       "constructive_alternative TEXT NOT NULL, "
                       "is_builtin INTEGER NOT NULL DEFAULT 0, "
                       "created_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS personal_records ("
                       "record_key TEXT PRIMARY KEY, "
                       "title TEXT NOT NULL, "
                       "unit TEXT NOT NULL, "
                       "current_value REAL NOT NULL DEFAULT 0, "
                       "previous_value REAL NOT NULL DEFAULT 0, "
                       "is_new INTEGER NOT NULL DEFAULT 0, "
                       "record_date TEXT NOT NULL DEFAULT '', "
                       "updated_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS milestone_events ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "event_key TEXT NOT NULL UNIQUE, "
                       "category TEXT NOT NULL, "
                       "title TEXT NOT NULL, "
                       "description TEXT NOT NULL, "
                       "occurred_at TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS timer_state ("
                       "id INTEGER PRIMARY KEY CHECK (id = 1), "
                       "mode TEXT NOT NULL DEFAULT 'pomodoro', "
                       "pomodoro_phase TEXT NOT NULL DEFAULT 'focus', "
                       "status TEXT NOT NULL DEFAULT 'idle', "
                       "active_task_id INTEGER DEFAULT 0, "
                       "planned_seconds INTEGER NOT NULL DEFAULT 2400, "
                       "accumulated_active_ms INTEGER NOT NULL DEFAULT 0, "
                       "current_block_study_ms INTEGER NOT NULL DEFAULT 0, "
                       "block_key TEXT NOT NULL DEFAULT '', "
                       "session_notes TEXT NOT NULL DEFAULT '', "
                       "started_utc TEXT DEFAULT '', "
                       "last_tick_utc TEXT DEFAULT '', "
                       "completed_focus_cycles INTEGER NOT NULL DEFAULT 0)"),

        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_focus_sessions_date ON focus_sessions(local_date)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_study_sessions_date ON study_sessions(local_date)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_distractions_date ON distractions(local_date)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_commitments_date ON daily_commitments(local_date)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_points_date ON points_transactions(local_date)")
    };

    QSqlQuery q(db);
    for (const QString& sql : statements) {
        if (!q.exec(sql)) {
            if (errorOut) *errorOut = QStringLiteral("Migration v1 failed: ") + q.lastError().text();
            return false;
        }
    }

    q.prepare(QStringLiteral("INSERT OR REPLACE INTO schema_migrations (version, applied_at) VALUES (1, ?)"));
    q.addBindValue(timeutil::nowUtcIso());
    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return false;
    }

    return tx.commit();
}

bool DatabaseManager::seedInitialData(QString* errorOut) {
    QSqlDatabase db = database();
    DatabaseTransaction tx(db);
    QSqlQuery q(db);
    const QString now = timeutil::nowUtcIso();

    // Seed user levels
    struct LevelSeed { int lvl; const char* title; int xp; };
    const LevelSeed levels[] = {
        {1, "Beginner", 0},
        {2, "Apprentice", 200},
        {3, "Practitioner", 500},
        {4, "Consistent", 1000},
        {5, "Disciplined", 2000},
        {6, "Dedicated", 3500},
        {7, "Master", 5500},
        {8, "Elite", 8000}
    };
    for (const auto& l : levels) {
        q.prepare(QStringLiteral("INSERT OR IGNORE INTO user_levels (level, title, min_xp) VALUES (?, ?, ?)"));
        q.addBindValue(l.lvl);
        q.addBindValue(QString::fromUtf8(l.title));
        q.addBindValue(l.xp);
        if (!q.exec()) {
            if (errorOut) *errorOut = q.lastError().text();
            return false;
        }
    }

    // Seed default timer_state singleton row
    q.exec(QStringLiteral("INSERT OR IGNORE INTO timer_state (id) VALUES (1)"));

    // Seed default settings
    struct SettingSeed { const char* k; const char* v; };
    const SettingSeed settings[] = {
        {"timer.focus_minutes", "40"},
        {"timer.short_break_minutes", "10"},
        {"timer.long_break_minutes", "20"},
        {"timer.long_break_interval", "4"},
        {"timer.completion_sound", "1"},
        {"widget.always_on_top", "1"},
        {"widget.compact", "0"},
        {"widget.visible", "0"},
        {"widget.opacity", "100"},
        {"widget.minimize_to_tray", "1"},
        {"widget.x", "-1"},
        {"widget.y", "-1"},
        {"gamification.daily_mp_cap", "300"},
        {"gamification.streak_min_study_minutes", "60"},
        {"gamification.streak_min_commitment_pct", "80"},
        {"gamification.mp_milestone_30", "10"},
        {"gamification.mp_milestone_60", "15"},
        {"gamification.mp_milestone_90", "20"},
        {"gamification.mp_milestone_120", "25"},
        {"gamification.mp_milestone_180", "30"},
        {"gamification.mp_milestone_240", "40"},
        {"gamification.mp_task_complete", "15"},
        {"gamification.mp_daily_contract", "25"},
        {"gamification.mp_daily_review", "10"},
        {"gamification.mp_streak_day", "10"},
        {"gamification.mp_weekly_review", "20"},
        {"gamification.consequence_max_level", "3"},
        {"reminders.enabled", "1"},
        {"reminders.builtin_enabled", "1"},
        {"reminders.mute_deep_work", "0"},
        {"reminders.quiet_start_hour", "23"},
        {"reminders.quiet_end_hour", "6"},
        {"reminders.milestone_notifications", "1"},
        {"reminders.frequency_minutes", "30"},
        {"appearance.animations", "1"},
        {"onboarding.completed", "0"}
    };
    for (const auto& s : settings) {
        q.prepare(QStringLiteral("INSERT OR IGNORE INTO application_settings (key, value, updated_at) VALUES (?, ?, ?)"));
        q.addBindValue(QString::fromUtf8(s.k));
        q.addBindValue(QString::fromUtf8(s.v));
        q.addBindValue(now);
        q.exec();
    }

    // Seed North Star 7 questions
    struct QuestionSeed { const char* key; const char* text; int order; };
    const QuestionSeed questions[] = {
        {"ns_professional", "What kind of professional do I want to become?", 1},
        {"ns_opportunities", "What opportunities am I working towards?", 2},
        {"ns_person", "What kind of person do I want to become?", 3},
        {"ns_habits", "What habits am I trying to overcome?", 4},
        {"ns_why", "Why does this journey matter to me?", 5},
        {"ns_future_3_5", "What would I like my life to look like in three to five years?", 6},
        {"ns_future_self", "What would I like my future self to remember?", 7}
    };
    for (const auto& qs : questions) {
        q.prepare(QStringLiteral("INSERT OR IGNORE INTO north_star_responses (question_key, question_text, answer_text, sort_order, updated_at) VALUES (?, ?, '', ?, ?)"));
        q.addBindValue(QString::fromUtf8(qs.key));
        q.addBindValue(QString::fromUtf8(qs.text));
        q.addBindValue(qs.order);
        q.addBindValue(now);
        q.exec();
    }

    // Seed built-in reminders only if empty
    q.exec(QStringLiteral("SELECT COUNT(*) FROM personal_reminders"));
    if (q.next() && q.value(0).toInt() == 0) {
        struct RemSeed { const char* cat; const char* msg; };
        const RemSeed rems[] = {
            {"Self-trust", "You are keeping a promise you made to yourself."},
            {"Long-term goals", "Your future is not determined by today's performance."},
            {"Discipline", "You don't need to be perfect. You need to keep showing up."},
            {"Career aspirations", "Every completed problem builds your technical understanding."},
            {"Overcoming procrastination", "You started despite not feeling motivated."},
            {"Personal identity", "Your discipline is being built through repeated actions."},
            {"Recovery after setbacks", "A setback is an event, not your identity."},
            {"Future self", "You can make a better decision with the time you have now."}
        };
        for (const auto& r : rems) {
            q.prepare(QStringLiteral("INSERT INTO personal_reminders (category, message, is_builtin, is_enabled, created_at) VALUES (?, ?, 1, 1, ?)"));
            q.addBindValue(QString::fromUtf8(r.cat));
            q.addBindValue(QString::fromUtf8(r.msg));
            q.addBindValue(now);
            q.exec();
        }
    }

    // Seed built-in negative thought reframes only if empty
    q.exec(QStringLiteral("SELECT COUNT(*) FROM negative_thoughts"));
    if (q.next() && q.value(0).toInt() == 0) {
        struct ThoughtSeed { const char* neg; const char* alt; };
        const ThoughtSeed thoughts[] = {
            {"I'm lazy.", "I'm learning to manage my attention and execute consistently."},
            {"I'll never succeed.", "My future is not predetermined by today's performance."},
            {"I've wasted my life.", "I can make a better decision with the time I have now."}
        };
        for (const auto& t : thoughts) {
            q.prepare(QStringLiteral("INSERT INTO negative_thoughts (negative_thought, constructive_alternative, is_builtin, created_at) VALUES (?, ?, 1, ?)"));
            q.addBindValue(QString::fromUtf8(t.neg));
            q.addBindValue(QString::fromUtf8(t.alt));
            q.addBindValue(now);
            q.exec();
        }
    }

    // Seed default rewards only if empty
    q.exec(QStringLiteral("SELECT COUNT(*) FROM rewards"));
    if (q.next() && q.value(0).toInt() == 0) {
        struct RewardSeed { const char* title; const char* desc; const char* cat; int cost; };
        const RewardSeed rewards[] = {
            {"Music session", "Guilt-free 30-minute favourite music break.", "Music", 60},
            {"Web-series episode", "Watch one episode after finishing your commitments.", "Web series", 120},
            {"Movie night", "Full movie evening unlocked by consistent effort.", "Movies", 250}
        };
        for (const auto& rw : rewards) {
            q.prepare(QStringLiteral("INSERT INTO rewards (title, description, category, cost_mp, is_active, created_at) VALUES (?, ?, ?, ?, 1, ?)"));
            q.addBindValue(QString::fromUtf8(rw.title));
            q.addBindValue(QString::fromUtf8(rw.desc));
            q.addBindValue(QString::fromUtf8(rw.cat));
            q.addBindValue(rw.cost);
            q.addBindValue(now);
            q.exec();
        }
    }

    // Seed configurable consequences
    struct ConseqSeed { const char* code; const char* title; const char* desc; int ded; };
    const ConseqSeed conseqs[] = {
        {"abandon_commitment", "Deliberately abandon a confirmed commitment", "Confirmed when stepping away from a committed daily target without emergency cause.", 5},
        {"repeated_abandonment", "Repeated unexplained abandonment", "Triggered after repeated unexcused abandonments across recent days.", 10},
        {"false_completion", "Falsely mark a task complete", "Self-reported accountability correction for premature completion.", 15},
        {"skip_daily_review", "Skip daily review", "Optional gentle deduction when daily review is skipped intentionally.", 3}
    };
    for (const auto& c : conseqs) {
        q.prepare(QStringLiteral("INSERT OR IGNORE INTO consequences (code, title, description, mp_deduction, is_enabled) VALUES (?, ?, ?, ?, 1)"));
        q.addBindValue(QString::fromUtf8(c.code));
        q.addBindValue(QString::fromUtf8(c.title));
        q.addBindValue(QString::fromUtf8(c.desc));
        q.addBindValue(c.ded);
        q.exec();
    }

    // Seed optional physical movement challenges
    q.exec(QStringLiteral("SELECT COUNT(*) FROM physical_challenges"));
    if (q.next() && q.value(0).toInt() == 0) {
        struct PhysSeed { const char* title; const char* limit; const char* notes; };
        const PhysSeed phys[] = {
            {"Comfortable pushup set", "Up to 15 reps", "Skip immediately if feeling pain, fatigue, or soreness."},
            {"Short movement break", "5 minutes", "Stretch shoulders, neck, and walk around the room."},
            {"Walking break", "10 minutes", "Refresh attention outdoors or indoors at a relaxed pace."}
        };
        for (const auto& p : phys) {
            q.prepare(QStringLiteral("INSERT INTO physical_challenges (title, safe_limit, notes, is_enabled) VALUES (?, ?, ?, 1)"));
            q.addBindValue(QString::fromUtf8(p.title));
            q.addBindValue(QString::fromUtf8(p.limit));
            q.addBindValue(QString::fromUtf8(p.notes));
            q.exec();
        }
    }

    // Seed achievements across all 8 categories
    struct AchSeed {
        const char* code; const char* name; const char* desc;
        const char* icon; const char* cat; const char* crit;
        int mp; int xp;
    };
    const AchSeed achievements[] = {
        {"focus_first", "First Focus", "Complete your first focus or study session.", "timer", "Focus", "Complete 1 study/focus session", 10, 40},
        {"focus_10", "Deep Worker", "Complete 10 focus or study sessions.", "flame", "Focus", "Complete 10 study/focus sessions", 20, 80},
        {"focus_50", "Unwavering Attention", "Complete 50 focus or study sessions.", "sun", "Focus", "Complete 50 study/focus sessions", 40, 180},
        {"consistency_first_review", "Honest Mirror", "Complete your first daily review.", "book", "Consistency", "Complete 1 daily review", 10, 30},
        {"consistency_contract_1", "Promise Kept", "Complete all commitments in a confirmed daily contract.", "check", "Consistency", "Complete 100% of a daily contract", 15, 50},
        {"streak_3", "First Steps", "Reach a 3-day qualifying streak.", "spark", "Streaks", "3 consecutive qualifying days", 15, 60},
        {"streak_7", "Consistency Bronze", "Reach a 7-day qualifying streak.", "bronze", "Streaks", "7 consecutive qualifying days", 25, 120},
        {"streak_14", "Discipline Silver", "Reach a 14-day qualifying streak.", "silver", "Streaks", "14 consecutive qualifying days", 35, 200},
        {"streak_21", "Habit Builder", "Reach a 21-day qualifying streak.", "habit", "Streaks", "21 consecutive qualifying days", 45, 280},
        {"streak_30", "Consistency Gold", "Reach a 30-day qualifying streak.", "gold", "Streaks", "30 consecutive qualifying days", 60, 400},
        {"streak_60", "Unstoppable", "Reach a 60-day qualifying streak.", "bolt", "Streaks", "60 consecutive qualifying days", 90, 700},
        {"streak_90", "Master of Momentum", "Reach a 90-day qualifying streak.", "crown", "Streaks", "90 consecutive qualifying days", 120, 1000},
        {"streak_180", "Discipline Elite", "Reach a 180-day qualifying streak.", "diamond", "Streaks", "180 consecutive qualifying days", 200, 1800},
        {"streak_365", "Year of Consistency", "Reach a 365-day qualifying streak.", "star", "Streaks", "365 consecutive qualifying days", 365, 3650},
        {"task_1", "Initiator", "Complete your first task.", "task", "Tasks", "Complete 1 task", 10, 30},
        {"task_25", "Builder", "Complete 25 tasks.", "layers", "Tasks", "Complete 25 tasks", 30, 150},
        {"task_100", "Centurion", "Complete 100 tasks.", "trophy", "Tasks", "Complete 100 tasks", 80, 450},
        {"comeback_back_on_track", "Back on Track", "Complete a commitment after a missed day.", "return", "Comebacks", "Complete a commitment following a non-qualifying/missed day", 20, 75},
        {"comeback_the_return", "The Return", "Complete 3 qualifying days after a setback.", "sunrise", "Comebacks", "3 qualifying days after a streak break", 30, 125},
        {"comeback_resilience", "Resilience", "Complete 7 qualifying recovery days.", "shield", "Comebacks", "7 qualifying days after a setback", 50, 220},
        {"comeback_never_gave_up", "Never Gave Up", "Successfully resume and complete a previously abandoned boss battle.", "phoenix", "Comebacks", "Resume and complete an abandoned boss battle", 60, 250},
        {"comeback_second_wind", "Second Wind", "Improve weekly consistency after a low-consistency week.", "wind", "Comebacks", "Higher study/commitment completion than prior weak week", 35, 140},
        {"boss_1", "Dragon Slayer", "Defeat your first Boss Battle.", "sword", "Boss battles", "Complete 1 boss battle", 40, 160},
        {"boss_5", "Mountain Climber", "Defeat 5 Boss Battles.", "mountain", "Boss battles", "Complete 5 boss battles", 100, 400},
        {"record_first", "New Benchmark", "Set a new personal record from real activity.", "medal", "Personal records", "Surpass any personal record baseline", 15, 50},
        {"level_4", "Consistent Identity", "Reach Level 4 (Consistent).", "badge", "Long-term progression", "Accumulate 1,000 XP", 40, 0},
        {"level_7", "Mastery Path", "Reach Level 7 (Master).", "crown", "Long-term progression", "Accumulate 5,500 XP", 100, 0}
    };
    for (const auto& a : achievements) {
        q.prepare(QStringLiteral("INSERT OR IGNORE INTO achievements (code, name, description, icon, category, criteria_text, mp_reward, xp_reward) VALUES (?, ?, ?, ?, ?, ?, ?, ?)"));
        q.addBindValue(QString::fromUtf8(a.code));
        q.addBindValue(QString::fromUtf8(a.name));
        q.addBindValue(QString::fromUtf8(a.desc));
        q.addBindValue(QString::fromUtf8(a.icon));
        q.addBindValue(QString::fromUtf8(a.cat));
        q.addBindValue(QString::fromUtf8(a.crit));
        q.addBindValue(a.mp);
        q.addBindValue(a.xp);
        q.exec();
    }

    // Seed personal record slots
    struct RecSeed { const char* key; const char* title; const char* unit; };
    const RecSeed records[] = {
        {"longest_focus_min", "Longest Uninterrupted Focus Session", "min"},
        {"most_focused_hours_week", "Most Focused Hours in One Week", "hrs"},
        {"highest_weekly_commitment_pct", "Highest Weekly Commitment Completion Rate", "%"},
        {"longest_streak_days", "Longest Qualifying Daily Streak", "days"},
        {"most_tasks_week", "Most Tasks Completed in a Week", "tasks"},
        {"lowest_distraction_freq", "Lowest Distraction Frequency (per 5+ sess week)", "per sess"},
        {"highest_focus_sessions_week", "Highest Completed Focus Sessions in a Week", "sessions"},
        {"best_monthly_consistency", "Best Monthly Consistency Rate", "%"},
        {"most_comeback_week", "Most Successful Comeback Week", "days"},
        {"most_bosses_completed", "Most Boss Battles Completed", "bosses"}
    };
    for (const auto& r : records) {
        q.prepare(QStringLiteral("INSERT OR IGNORE INTO personal_records (record_key, title, unit, current_value, previous_value, is_new, record_date, updated_at) VALUES (?, ?, ?, 0, 0, 0, '', ?)"));
        q.addBindValue(QString::fromUtf8(r.key));
        q.addBindValue(QString::fromUtf8(r.title));
        q.addBindValue(QString::fromUtf8(r.unit));
        q.addBindValue(now);
        q.exec();
    }

    return tx.commit();
}

bool DatabaseManager::backupTo(const QString& destFilePath, QString* errorOut) {
    if (m_dbPath == QLatin1String(":memory:")) {
        if (errorOut) *errorOut = QStringLiteral("In-memory database cannot be backed up via file.");
        return false;
    }
    QSqlDatabase db = database();
    if (!db.isOpen()) {
        if (errorOut) *errorOut = QStringLiteral("Database is not open.");
        return false;
    }
    if (QFile::exists(destFilePath)) {
        QFile::remove(destFilePath);
    }
    QSqlQuery q(db);
    // Use VACUUM INTO for a consistent hot SQLite backup including WAL pages
    QString escaped = destFilePath;
    escaped.replace(QLatin1Char('\''), QStringLiteral("''"));
    if (!q.exec(QStringLiteral("VACUUM INTO '%1'").arg(escaped))) {
        // Fallback: checkpoint WAL then copy
        q.exec(QStringLiteral("PRAGMA wal_checkpoint(TRUNCATE);"));
        if (!QFile::copy(m_dbPath, destFilePath)) {
            if (errorOut) *errorOut = QStringLiteral("Backup failed: ") + q.lastError().text();
            return false;
        }
    }
    return true;
}

bool DatabaseManager::restoreFrom(const QString& sourceFilePath, QString* errorOut) {
    if (!QFile::exists(sourceFilePath)) {
        if (errorOut) *errorOut = QStringLiteral("Backup file does not exist.");
        return false;
    }
    if (m_dbPath == QLatin1String(":memory:")) {
        if (errorOut) *errorOut = QStringLiteral("Cannot restore into in-memory database.");
        return false;
    }

    // Validate the backup file first using a temporary connection
    const QString checkConn = m_connectionName + QStringLiteral("_restore_check");
    bool valid = false;
    {
        QSqlDatabase checkDb = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), checkConn);
        checkDb.setDatabaseName(sourceFilePath);
        if (checkDb.open()) {
            QSqlQuery cq(checkDb);
            if (cq.exec(QStringLiteral("SELECT COUNT(*) FROM schema_migrations")) && cq.next() && cq.value(0).toInt() >= 1) {
                valid = true;
            }
            checkDb.close();
        }
    }
    QSqlDatabase::removeDatabase(checkConn);

    if (!valid) {
        if (errorOut) *errorOut = QStringLiteral("Selected file is not a valid Momentum backup database.");
        return false;
    }

    close();
    QFile::remove(m_dbPath + QStringLiteral("-wal"));
    QFile::remove(m_dbPath + QStringLiteral("-shm"));
    if (QFile::exists(m_dbPath) && !QFile::remove(m_dbPath)) {
        if (errorOut) *errorOut = QStringLiteral("Could not replace existing database file.");
        openConnection(nullptr);
        return false;
    }
    if (!QFile::copy(sourceFilePath, m_dbPath)) {
        if (errorOut) *errorOut = QStringLiteral("Failed to copy backup file.");
        return false;
    }

    return initialize(errorOut);
}

bool DatabaseManager::exportAllToCsvDirectory(const QString& dirPath, QString* errorOut) {
    QDir dir(dirPath);
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        if (errorOut) *errorOut = QStringLiteral("Cannot create export directory.");
        return false;
    }

    QSqlDatabase db = database();
    if (!db.isOpen()) {
        if (errorOut) *errorOut = QStringLiteral("Database is not open.");
        return false;
    }

    const QStringList tables = {
        QStringLiteral("tasks"),
        QStringLiteral("focus_sessions"),
        QStringLiteral("study_sessions"),
        QStringLiteral("distractions"),
        QStringLiteral("daily_commitments"),
        QStringLiteral("daily_reviews"),
        QStringLiteral("streak_records"),
        QStringLiteral("points_transactions"),
        QStringLiteral("xp_transactions"),
        QStringLiteral("unlocked_achievements"),
        QStringLiteral("reward_redemptions"),
        QStringLiteral("boss_battles"),
        QStringLiteral("personal_records"),
        QStringLiteral("milestone_events")
    };

    auto csvEscape = [](const QString& val) {
        QString s = val;
        s.replace(QLatin1Char('"'), QStringLiteral("\"\""));
        return QLatin1Char('"') + s + QLatin1Char('"');
    };

    for (const QString& table : tables) {
        QFile file(dir.filePath(table + QStringLiteral(".csv")));
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
            if (errorOut) *errorOut = QStringLiteral("Failed to write ") + file.fileName();
            return false;
        }
        QTextStream out(&file);
        out.setEncoding(QStringConverter::Utf8);

        QSqlQuery q(db);
        if (!q.exec(QStringLiteral("SELECT * FROM %1").arg(table))) {
            continue;
        }
        const QSqlRecord rec = q.record();
        QStringList headers;
        for (int i = 0; i < rec.count(); ++i) {
            headers << csvEscape(rec.fieldName(i));
        }
        out << headers.join(QLatin1Char(',')) << '\n';

        while (q.next()) {
            QStringList row;
            for (int i = 0; i < rec.count(); ++i) {
                row << csvEscape(q.value(i).toString());
            }
            out << row.join(QLatin1Char(',')) << '\n';
        }
    }
    return true;
}

bool DatabaseManager::resetAllData(QString* errorOut) {
    const QString path = m_dbPath;
    if (path == QLatin1String(":memory:")) {
        close();
        return initialize(errorOut);
    }
    close();
    QFile::remove(path + QStringLiteral("-wal"));
    QFile::remove(path + QStringLiteral("-shm"));
    if (QFile::exists(path) && !QFile::remove(path)) {
        if (errorOut) *errorOut = QStringLiteral("Failed to delete database file for reset.");
        return false;
    }
    return initialize(errorOut);
}

} // namespace momentum
