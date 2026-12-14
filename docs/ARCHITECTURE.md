# Momentum — Architecture

## 1. Layering & Separation of Concerns
Momentum enforces strict separation between UI presentation, domain services, and SQLite persistence:

1. **Application Root (`src/core/`)**
   - `ApplicationController`: Owns lifecycle, database initialization, repository instantiation, service wiring, and Qt signal connections between engines and UI surfaces.
   - `AppConfig`: Strongly-typed accessors over `application_settings`.
   - `Theme`: Centralized color tokens, stylesheet generation, and Windows DWM dark titlebar integration.
2. **Domain Models (`src/models/`)**
   - Pure C++20 structs (`DomainModels.h`) with no UI or SQL dependencies.
3. **Persistence Layer (`src/database/`, `src/repositories/`)**
   - `DatabaseManager`: Manages `QSQLITE` connection, `PRAGMA foreign_keys = ON`, WAL journaling, schema migrations, RAII `DatabaseTransaction`, backup/restore, CSV export, and reset.
   - Repositories (`TaskRepository`, `SessionRepository`, `CommitmentRepository`, `GamificationRepository`, `RewardsConsequenceRepository`, `ProgressionRepository`, `NorthStarRepository`): Parameterized queries, UTC ISO-8601 persistence, local-time conversion helpers.
4. **Timer Engine (`src/timers/`)**
   - `TimerEngine`: Single authoritative state machine using `QElapsedTimer` for monotonic elapsed measurement. Both `MainWindow` (`PomodoroPage`) and `FloatingTimerWidget` observe `TimerEngine` via Qt signals (`ticked`, `stateChanged`, `sessionCompleted`, `milestoneReached`).
   - State is persisted in `timer_state` for crash/restart recovery without creating duplicate session records.
5. **Gamification & Behavioural Services (`src/gamification/`)**
   - `GamificationEngine`: Centralized event processor using idempotency keys (`processed_events`) inside SQLite transactions. Coordinates MP, XP, Levels, Daily Caps, and Ledger entries.
   - `StreakEngine`: Evaluates the combined daily qualification rule in local calendar time, handles scheduled rest days and emergency pauses, and awards streak milestones.
   - `AchievementEngine`: Evaluates permanent achievements across 8 categories (including 5 Comeback achievements).
   - `RewardEngine`: Transactional reward shop redemptions and custom reward CRUD.
   - `ConsequenceEngine`: Bounded adaptive accountability (Levels 0–3), corrective actions, tracking-only digital detox contracts, and optional safe physical challenges.
   - `BossBattleService`: Custom boss battles, measurable objectives, pause/resume/abandonment, and `Never Gave Up` comeback triggers.
   - `QuestService`: Daily & Weekly quests synced to real user activity without double-rewarding milestones.
   - `PersonalRecordService`: Evaluates 10 real-data personal records tracking Current vs Previous values.
   - `TimelineService`: Records chronological historical milestones (`milestone_events`).
   - `ReminderEngine`: North Star responses, personal/built-in reminders, negative-thought reframes, and quiet-period-aware trigger selection.
6. **Analytics Engine (`src/analytics/`)**
   - `AnalyticsEngine`: Aggregates `focus_sessions`, `study_sessions`, `tasks`, `daily_commitments`, `distractions`, `points_transactions`, and `xp_transactions` by local calendar day/week/month.
7. **Presentation (`src/ui/`, `src/widgets/`)**
   - `MainWindow`, `NavPillBar`, `DashboardPage`, `BoardsPage`, `PomodoroPage`, `AnalyticsPage`, `RewardsPage`, `SettingsPage`, `NorthStarDialog`, `FloatingTimerWidget`, `TrayController`, and custom `QPainter` widgets (`CircularTimerWidget`, `SmoothAreaChartWidget`, `StreakCalendarWidget`).
