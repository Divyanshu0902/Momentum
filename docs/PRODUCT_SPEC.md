# Momentum — Product Specification

## 1. Identity & Philosophy
- **Name**: Momentum
- **Tagline**: *Build trust through action.*
- **Core Principle**: **Reward consistency, not perfection.**
- **Privacy Guarantee**: 100% local-first SQLite storage (`%LOCALAPPDATA%/Momentum/momentum.db`). No network calls, no telemetry, no accounts, no keystroke/browser/window surveillance.

## 2. Primary Navigation & Surfaces
1. **Dashboard (Default Home)**: North Star anchor, today's study summary, current streak, MP & XP/Level HUD, today's 3 priority commitments contract, daily/weekly review triggers, active quests, and quick timer launch.
2. **Boards**: Task Board (`To Do`, `In Progress`, `Completed`, General Backlog), Daily Commitments & Reviews, Boss Battles, and Distraction Inbox.
3. **Pomodoro (Focus Studio)**: Shared Pomodoro & Normal Stopwatch modes, custom circular progress ring, active task binding, cumulative study milestone tracker (30/60/90/120/180/240m), manual study entry, session history, and contextual reminders.
4. **Analytics**: Smooth `QPainter` area charts (Day/Week/Month across focused minutes, completed sessions, tasks completed, commitment completion), 10 supporting metric cards, Streak Calendar, Personal Records (Current vs Previous), and Momentum Timeline.
5. **Rewards**: Virtual Reward Shop with custom rewards & transactional vouchers, Permanent Achievements (8 categories including Comebacks), Daily & Weekly Quests, Adaptive Consequence & Digital Detox center, and MP/XP Transaction Ledger.
6. **Settings**: Timer durations, Floating widget & System tray preferences, Gamification parameters & caps, North Star & Reminder library / Negative thought reframes / Quiet periods, Reward management, Appearance, and Data tools (DB location, CSV export, Backup, Restore, Reset).
7. **Floating Always-on-Top Widget**: Draggable Compact & Expanded states synchronized with the shared `TimerEngine`.
8. **North Star Onboarding**: First-launch 7-question reflection (non-blocking, editable later).

## 3. Visual Tokens
| Token | Hex |
|---|---|
| Main Background | `#080808` |
| Secondary Background | `#111111` |
| Navigation Surface | `#191919` |
| Card Background | `#171717` |
| Elevated Surface | `#222222` |
| Primary Accent | `#F49A45` |
| Accent Hover | `#FFAE62` |
| Primary Text | `#F4F4F4` |
| Secondary Text | `#A5A5A5` |
| Muted Text | `#777777` |
| Border | `#303030` |
| Success | `#65B98A` |
| Warning | `#E6B45F` |
| Error | `#DB6666` |
