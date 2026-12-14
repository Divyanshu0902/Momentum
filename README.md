<p align="center">
  <img src="docs/images/banner.jpg" alt="Momentum Banner" width="100%" />
</p>

<p align="center">
  <strong>Build trust through action.</strong><br/>
  <sub>Native local-first productivity, focus telemetry, and gamified discipline for Windows 11.</sub>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Release-v1.1.1-F49A45?style=for-the-badge" alt="Release v1.1.1" />
  <img src="https://img.shields.io/badge/C%2B%2B-20-00599C?style=for-the-badge&logo=cplusplus&logoColor=white" alt="C++20" />
  <img src="https://img.shields.io/badge/Qt-6.8%20Widgets-41CD52?style=for-the-badge&logo=qt&logoColor=white" alt="Qt 6.8" />
  <img src="https://img.shields.io/badge/Database-SQLite-003B57?style=for-the-badge&logo=sqlite&logoColor=white" alt="SQLite" />
  <img src="https://img.shields.io/badge/Platform-Windows%2011%20x64-0078D6?style=for-the-badge&logo=windows11&logoColor=white" alt="Windows 11 x64" />
  <img src="https://img.shields.io/badge/Privacy-100%25%20Local--First-171717?style=for-the-badge" alt="Local-First" />
</p>

<p align="center">
  <a href="https://github.com/Divyanshu0902/Momentum/releases/download/v1.1.1/Momentum-Setup-1.1.1-x64.exe">
    <img src="https://img.shields.io/badge/Download_Windows_Installer-v1.1.1_(.exe)-F49A45?style=for-the-badge&logo=windows11&logoColor=white" alt="Download Windows x64 Installer v1.1.1" />
  </a>
  <a href="https://github.com/Divyanshu0902/Momentum/releases/latest">
    <img src="https://img.shields.io/badge/Release_Notes-v1.1.1-222222?style=for-the-badge&logo=github&logoColor=white" alt="Release Notes" />
  </a>
  <a href="#quick-build-windows-11-x64">
    <img src="https://img.shields.io/badge/Build_From_Source-CMake-222222?style=for-the-badge&logo=cmake&logoColor=white" alt="Build From Source" />
  </a>
</p>

<p align="center">
  <a href="https://github.com/Divyanshu0902/Momentum/releases/download/v1.1.1/Momentum-Setup-1.1.1-x64.exe">Direct Installer (.exe)</a> ·
  <a href="https://github.com/Divyanshu0902/Momentum/releases">All Releases</a> ·
  <a href="docs/ARCHITECTURE.md">Architecture</a> ·
  <a href="docs/DATABASE_SCHEMA.md">Schema</a> ·
  <a href="docs/GAMIFICATION_SPEC.md">Gamification</a> ·
  <a href="docs/DEVELOPMENT_LOG.md">Changelog</a>
</p>

---

## Visual Tour

<table>
  <tr>
    <td width="50%" align="center">
      <img src="docs/images/timer-studio.png" alt="Focus Studio and Dual Study/Break Stopwatch" />
      <br/><sub><b>Focus Studio</b> — Pomodoro &amp; Dual Study/Break Stopwatch</sub>
    </td>
    <td width="50%" align="center">
      <img src="docs/images/boards.png" alt="Task Board and Daily Priority Slots" />
      <br/><sub><b>Boards</b> — Kanban Tasks, Commitments &amp; Boss Battles</sub>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <img src="docs/images/analytics-graph.png" alt="Hours Studied Smooth Gradient Chart" />
      <br/><sub><b>Analytics</b> — Day, Week, Month, Year &amp; Lifetime Charts</sub>
    </td>
    <td width="50%" align="center">
      <img src="docs/images/logs.png" alt="Session Logs with Date, Time, Study and Break Columns" />
      <br/><sub><b>Logs</b> — Unified Session History with Study &amp; Break Split</sub>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <img src="docs/images/streak-calendar.png" alt="35-Day Consistency Streak Calendar" />
      <br/><sub><b>Streaks</b> — Combined Qualification &amp; Rest-Day Calendar</sub>
    </td>
    <td width="50%" align="center" valign="middle">
      <img src="docs/images/widget-compact.png" alt="Floating Compact Widget" />
      &nbsp;&nbsp;&nbsp;
      <img src="docs/images/widget-icon.png" alt="Floating Icon Widget" height="34" />
      <br/><br/><sub><b>Floating Widget</b> — Full ↔ Compact ↔ Icon Always-on-Top</sub>
    </td>
  </tr>
</table>

---

## Core Features

| Pillar | What It Does |
|---|---|
| **Timers & Sound** | Monotonic `QElapsedTimer` Pomodoro (`40/10/20`) with completion chime + Normal Stopwatch with separate **Study** & **Break** tracking. |
| **Floating Widget** | Always-on-top draggable Full, auto-sizing Compact (`MM:SS` → `HH:MM:SS`), and Icon states synced live with System Tray. |
| **Tasks & Contracts** | 3-column board, max 3 daily priority commitments, distraction inbox (`Ctrl+Shift+D`), and Daily/Weekly Reviews. |
| **Analytics & Logs** | `QPainter` gradient trend curves (`Day` → `Lifetime`), 35-day streak calendar, and searchable `Date · Time · Study · Break` logs. |
| **Gamification** | Spendable **MP** & permanent **XP** levels, combined streak rules, comeback achievements, quests, bosses, and reward vouchers. |
| **North Star** | 7-prompt personal identity anchor, custom reminders, negative-thought reframing, 100% offline SQLite storage + CSV/backup export. |

---

## Architecture

```mermaid
flowchart LR
    subgraph UI["Presentation Layer (Qt 6 Widgets & QPainter)"]
        MW["MainWindow & Views"]
        FW["FloatingTimerWidget (3 States)"]
        TR["System Tray & Chime Audio"]
    end

    subgraph Core["Application Orchestration"]
        AC["ApplicationController"]
        TE["TimerEngine (QElapsedTimer)"]
    end

    subgraph Engines["Domain Engines"]
        GE["GamificationEngine (MP / XP)"]
        SE["StreakEngine & Achievements"]
        AN["AnalyticsEngine & PersonalRecords"]
        NS["NorthStar, Quests, Bosses & Detox"]
    end

    subgraph Data["Local Persistence (SQLite WAL)"]
        RP["7 Parameterized Repositories"]
        DB["DatabaseManager (Schema v2 + Backups)"]
    end

    UI <-->|"Signals / Slots"| AC
    UI <-->|"Live Sync"| TE
    AC --> TE
    AC --> Engines
    TE -->|"Verified Events"| Engines
    Engines --> RP
    RP --> DB
```

### Gamification & Telemetry Pipeline

```mermaid
flowchart TD
    S["Focus / Stopwatch Session (Breaks Excluded)"] --> MS["Milestones (30m–240m) & Task Actuals"]
    C["Confirmed Commitments + Daily Review"] --> ST["Combined Streak Engine"]
    S --> ST
    MS --> GE["GamificationEngine (Idempotent Ledger)"]
    ST --> GE
    GE --> MP["Spendable MP → Reward Vouchers"]
    GE --> XP["Permanent XP → Levels & Achievements"]
    S --> ANA["Analytics Curves, Logs & Personal Records"]
```

---

## Quick Build (Windows 11 x64)

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="D:/Qt/6.8.1/mingw_64"
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

<p align="center">
  <a href="docs/PRODUCT_SPEC.md">Product Spec</a> ·
  <a href="docs/ARCHITECTURE.md">Architecture</a> ·
  <a href="docs/DATABASE_SCHEMA.md">Schema</a> ·
  <a href="docs/GAMIFICATION_SPEC.md">Gamification</a> ·
  <a href="docs/TESTING.md">Testing</a> ·
  <a href="docs/DEVELOPMENT_LOG.md">Changelog</a>
</p>
