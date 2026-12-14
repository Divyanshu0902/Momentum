# Momentum — Development Log

## 2026-12-14 — Complete Autonomous Implementation & Packaging

### Phase 0 & 1 — Environment Inspection & Documentation
- Verified Windows 11 x64 environment: CMake 4.4.5, Ninja, GCC 13.2.0 (`x86_64-w64-mingw32`), Qt 6.8.1 (`D:\Qt\6.8.1\mingw_64`), and Inno Setup 6 (`ISCC.exe`).
- Authored `README.md`, `PRODUCT_SPEC.md`, `ARCHITECTURE.md`, `DATABASE_SCHEMA.md`, `GAMIFICATION_SPEC.md`, and `TESTING.md`.
- Generated custom Momentum `.ico`, `.png`, `.svg`, and Windows `.rc` version/icon resources.

### Phase 2–6 — Core Foundation, Database, Timers, Gamification & Behavioural Engines
- Implemented `DatabaseManager` with SQLite WAL mode, `PRAGMA foreign_keys = ON`, schema versioning (`v1` across 34 tables), RAII `DatabaseTransaction`, `VACUUM INTO` hot backup, validated restore, CSV export, and confirmed reset.
- Implemented all 7 repositories with parameterized queries, UTC ISO-8601 timestamps, and `dbText()` non-null text sanitization for Qt `QSQLITE`.
- Implemented `TimerEngine` using monotonic `QElapsedTimer` for both Pomodoro (40/10/20 defaults) and Normal Stopwatch (+ manual study log), excluding break and paused intervals, persisting `timer_state` for restart recovery without duplicate sessions, and evaluating cumulative 30–240 minute study milestones with DB idempotency.
- Implemented `GamificationEngine` (idempotent `processed_events`, separate MP & permanent XP, daily MP cap, non-negative MP clamping, anti-farming `<60s` protection, 8 configurable levels).
- Implemented `StreakEngine` (combined 3-factor rule in local calendar time, <3 commitment scaling, scheduled rest days, emergency pauses, 3–365 day milestones), `AchievementEngine` (27 seeded permanent achievements across 8 categories including 5 Comeback achievements), `RewardEngine` (atomic transactional voucher redemption), `ConsequenceEngine` (bounded Level 0–3 escalation, corrective actions, tracking-only digital detox with transparent override log, safe physical movement challenges), `BossBattleService`, `QuestService`, `PersonalRecordService` (10 real-data records), `ReminderEngine`, and `AnalyticsEngine`.

### Phase 7–16 — Native Qt 6 Desktop UI & Floating Widget
- Built dark `#080808` / charcoal `#171717` / warm orange `#F49A45` theme with Windows DWM dark titlebar integration.
- Implemented `MainWindow` with rounded segmented navigation (`Dashboard`, `Boards`, `Pomodoro`, `Analytics`, `Rewards`, `Settings`), HUD, positive toast banner, `Ctrl+Shift+D` distraction capture, and `TrayController` system tray integration.
- Implemented `FloatingTimerWidget` (frameless draggable `Qt::WindowStaysOnTopHint`, Compact & Expanded states, two-way synchronization with `TimerEngine`, hiding never pauses/stops timer).
- Implemented custom `QPainter` `CircularTimerWidget`, `SmoothAreaChartWidget` (smooth cubic Bezier curves, translucent orange gradient fill, interactive hover tooltips, empty state), and `StreakCalendarWidget`.

### Phase 17–19 — Testing, Release Build & Installer Verification
- Executed all 5 Qt Test suites via CTest (`100% tests passed out of 5` in 1.05s):
  - `test_database`
  - `test_tasks_and_timer`
  - `test_gamification`
  - `test_streaks_and_progression`
  - `test_integration`
- Deployed Release x64 portable bundle via `windeployqt6.exe` to `dist/portable/Momentum/`.
- Compiled Inno Setup 6 installer `dist/Momentum-Setup-1.0.0-x64.exe` (14,028,593 bytes, unsigned).
- Verified silent install (`ExitCode=0`), isolated launch with stripped `PATH` (no Qt/MinGW dependencies, running cleanly after 3s), local SQLite database creation, and silent uninstall (`ExitCode=0`, install directory removed).

## 2026-12-14 — Release v1.1.0 (Completion Chime & Stopwatch Dual Study/Break Timer)

- Preserved **v1.0.0** source snapshot on Git commit `6489800` with annotated tag `v1.0.0` and branch `release/1.0.0`, alongside `dist/Momentum-Setup-1.0.0-x64.exe` and `dist/portable-1.0.0/`.
- Added Pomodoro Focus session completion chime (`resources/sounds/pomodoro_complete.wav`, Win32 `SoundPlayer` with `winmm`, Settings toggle `timer.completion_sound` + `Test Chime` button; auto-suppressed on `offscreen` test platform).
- Implemented dual **Study (left of Play/Pause) + Break (right of Play/Pause)** tracking in Normal Stopwatch mode (`TimerEngine`, SQLite schema v2 migration adding `accumulated_break_ms` and `break_seconds`, `DashboardPage`, `PomodoroPage`, `FloatingTimerWidget` Full & Compact modes, and `LogsPage`). Break duration runs only while paused in Stopwatch mode and never counts toward study hours, milestones, XP, or streaks.
- Re-executed all 5 Qt Test suites via CTest (`100% tests passed out of 5`), redeployed portable bundle, and built `dist/Momentum-Setup-1.1.0-x64.exe`.

## 2026-12-14 — Release v1.1.1 (QA Audit Fixes & 1h+ Compact Widget Auto-Resize)

- **Floating Widget (`1h+` overflow & Pomodoro safety)**: Triggered dynamic `resizeToFitContent()` inside `syncFromEngine()` whenever the Compact widget's `sizeHint()` grows or shrinks (so crossing `01:00:00` on either Study or Break timer expands the widget frame cleanly without clipping seconds); updated Pomodoro active `Reset` action on the full widget to `End Early` (preserving elapsed focus).
- **Single-Instance & Clean Installer Upgrades**: Added `QLocalServer` + Win32 `MomentumSingleInstanceMutex` in `main.cpp` and `AppMutex`/`CloseApplications=force` in `installer/Momentum.iss` so upgrades cleanly replace tray-resident instances and second launches raise the existing window.
- **Analytics, Streaks, Achievements & Personal Records Fixes**:
  - Updated `AchievementEngine::evaluateAll()` to idempotently award MP, XP, Timeline, and toast even if `StreakEngine` unlocked the milestone row first.
  - Aligned `AnalyticsEngine` `currentStreak()` and `buildStreakCalendar(35)` with `rest_days`, matched `CommitmentCompletionPct` to confirmed commitments, and used real completion hours for intra-day cumulative buckets.
  - Fixed `PersonalRecordService` to count Stopwatch sessions (`longest_focus_min`, `lowest_distraction_freq` + Timeline), ignore `is_emergency_pause = 1` days in `most_comeback_week`, and evaluate `most_tasks_week` in local calendar boundaries.
- **Logs & Boards Polish**: Computed `LogsPage` `(X mins)` from displayed local minute endpoints; added `Study` + `Break` columns to `PomodoroPage` Recent Sessions; prevented `BoardsPage` from overwriting `completed_at` when editing already-completed tasks.
