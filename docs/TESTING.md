# Momentum — Testing Strategy

Testing uses **Qt Test** (`QTest`) integrated with **CTest**.

## Test Suites

1. **`test_database`**: Initialization, schema versioning, foreign key enforcement, transaction commit/rollback, backup & restore, CSV export, and task deletion preserving historical sessions.
2. **`test_tasks`**: Task CRUD, status transitions (`todo`, `in_progress`, `completed`), reopening tasks, daily priority limits (max 3), and duration accumulation.
3. **`test_timer`**: Pomodoro countdown, Stopwatch elapsed timing, pause/resume excluding paused time, reset, crash/restart recovery without duplicate sessions, break exclusion from study time, and study milestone idempotency.
4. **`test_gamification`**: MP earning, daily cap, non-negative MP clamping, XP permanent progression & level-ups, anti-farming short-session protection, idempotent event deduplication, transactional reward redemption, adaptive consequence level cap, and detox override logging.
5. **`test_streaks_comebacks`**: Combined 3-factor streak qualification, <3 commitment percentage calculation, streak break & preservation of achievements, scheduled rest days / emergency pauses, comeback achievements (`Back on Track`, `The Return`, `Resilience`, `Never Gave Up`, `Second Wind`), boss battle objectives & completion, quests, personal records (Current vs Previous), and reminder priority/quiet-period filtering.
6. **`test_integration`**:
   - End-to-end Workflow A: Task -> Daily Commitment -> Pomodoro -> Milestone -> MP/XP -> Task Completion -> Daily Review -> Streak Qualification -> Achievement Evaluation.
   - End-to-end Workflow B: Stopwatch -> Pause/Resume -> Stop -> Study Time -> Analytics -> Task Duration -> Rewards.
   - End-to-end Workflow C: Boss Battle -> Objectives -> Rewards -> Abandon/Setback -> Resume -> `Never Gave Up` Comeback Achievement.
   - Floating widget <-> MainWindow timer synchronization, compact/expanded states, and always-on-top flags.
