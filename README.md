# Momentum — Build trust through action.

**Momentum** is a native C++20 / Qt 6 Windows 11 personal productivity, focus, and behavioural discipline desktop application. It is completely local-first with zero cloud dependencies, zero user accounts, and zero invasive monitoring.

## Core Capabilities

- **Task & Daily Commitment Management**: Three-column task board (`To Do`, `In Progress`, `Completed`), daily priority commitments (max 3), general backlog, actual focus duration tracking, and historical session preservation.
- **Unified Timer System**: Single shared monotonic (`QElapsedTimer`) engine powering both **Pomodoro** (configurable Focus / Short Break / Long Break) and **Normal Study Stopwatch** (plus manual study entries), with crash/restart state recovery and cumulative study milestones (30–240 min).
- **Floating Always-on-Top Widget & System Tray**: Native draggable Qt floating widget with Compact and Expanded states, real-time two-way synchronization with the main window, and system tray integration.
- **Distraction Inbox**: Rapid capture (`Ctrl+Shift+D`) across 6 categories during sessions with review and dismissal (tracking-only, non-invasive).
- **Your North Star**: Reflective 7-question onboarding, personal reminder library, built-in constructive messages, and user-authored negative-thought reframing.
- **Gamification Engine**:
  - **Momentum Points (MP)**: Spendable currency with daily earning caps, atomic reward shop redemptions, and full ledger.
  - **Experience Points (XP)**: Permanent non-deductible progression across 8+ levels (`Beginner` to `Elite`).
  - **Combined Daily Streak Engine**: Requires >=80% daily commitment completion, >=60 min active study time, and completed daily review, with scheduled rest days and emergency pauses.
  - **Achievements & Comeback System**: Permanent achievement collection including `Back on Track`, `The Return`, `Resilience`, `Never Gave Up`, and `Second Wind`.
  - **Boss Battles, Quests, Personal Records & Momentum Timeline**.
  - **Adaptive Accountability & Digital Detox**: Bounded, user-confirmed consequence escalation, corrective actions, voluntary tracking-only detox contracts, and optional safe movement challenges.
- **Analytics**: Custom `QPainter` smooth gradient area charts, Day/Week/Month views, streak calendar, and 10+ live metric cards derived strictly from SQLite records.
- **Data Portability**: Local SQLite persistence with schema migrations, CSV export, backup, restore, and confirmed reset.

## Building from Source (Windows 11 x64)

### Prerequisites
- CMake >= 3.24
- Ninja
- MinGW-w64 GCC 13+ (x86_64) or MSVC 2022
- Qt 6.8+ (`Core`, `Gui`, `Widgets`, `Sql`, `Test`, `Svg`)
- Inno Setup 6 (optional, for Windows installer generation)

### Configure & Build (Release x64)
```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="D:/Qt/6.8.1/mingw_64"
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Documentation
- [Product Specification](docs/PRODUCT_SPEC.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Database Schema](docs/DATABASE_SCHEMA.md)
- [Gamification Specification](docs/GAMIFICATION_SPEC.md)
- [Testing Plan](docs/TESTING.md)
- [Development Log](docs/DEVELOPMENT_LOG.md)
