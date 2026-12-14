# Momentum — Gamification Specification

## 1. Design Principle
- **MP (Momentum Points)** is spendable currency. It can be earned, spent in the Reward Shop, and deducted (never below `0`) by user-confirmed accountability rules.
- **XP (Experience Points)** is permanent lifetime progression. It is never spent and never deducted.
- **Idempotency**: Every rewardable or deductible action generates a deterministic `event_id` checked against `processed_events` inside an atomic SQLite transaction.

## 2. Default MP Values & Daily Cap
| Event | Default MP |
|---|---|
| 30-minute study milestone | 10 MP |
| 60-minute study milestone | 15 MP |
| 90-minute study milestone | 20 MP |
| 120-minute study milestone | 25 MP |
| 180-minute study milestone | 30 MP |
| 240-minute study milestone | 40 MP |
| Planned task completion | 15 MP |
| Daily contract completion | 25 MP |
| Daily review | 10 MP |
| Qualifying streak day | 10 MP |
| Weekly review | 20 MP |
- Configurable daily MP earning cap (default `300 MP/day`) prevents farming while allowing rich productive days.

## 3. XP Levels
| Level | Title | Minimum XP |
|---|---|---:|
| 1 | Beginner | 0 |
| 2 | Apprentice | 200 |
| 3 | Practitioner | 500 |
| 4 | Consistent | 1,000 |
| 5 | Disciplined | 2,000 |
| 6 | Dedicated | 3,500 |
| 7 | Master | 5,500 |
| 8 | Elite | 8,000 |

Anti-farming rule: Sessions shorter than 60 seconds earn 0 XP.

## 4. Combined Daily Streak Rule
A local calendar day qualifies if:
1. At least 1 daily commitment was confirmed and `completed / confirmed >= 80%` (configurable).
2. Total active non-break study duration on that local date >= `60 minutes` (configurable).
3. The Daily Review for that local date is completed.

Scheduled rest days and emergency pauses bridge the streak without breaking it and without fabricating study minutes.

## 5. Adaptive Consequence Escalation
- **Level 0**: Gentle constructive reminder.
- **Level 1**: Small MP deduction + accountability reflection prompt.
- **Level 2**: Capped MP deduction + corrective action selection.
- **Level 3**: Voluntary accountability challenge (user-selected, never forced physical punishment).
Maximum escalation is strictly capped at Level 3.
