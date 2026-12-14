# MOMENTUM — MASTER AUTONOMOUS DEVELOPMENT PROMPT
## Native C++ Windows 11 Productivity, Focus and Gamified Discipline Application

You are acting as a senior C++ software architect, Windows desktop application engineer, UI/UX designer, database engineer and QA engineer.

Your assignment is to independently design, implement, compile, test, debug, refine and package a complete Windows 11 desktop application called **Momentum**.

This is an end-to-end software development assignment.

You must autonomously execute the entire development lifecycle, including planning, architecture, implementation, compilation, testing, debugging, refinement, Release builds and Windows installer generation.

Do not stop after creating a plan, mockup, project skeleton, documentation or partially functional UI.

Continue until all achievable acceptance criteria have been satisfied.

Do not request approval between development phases. Make sensible engineering decisions, document them and continue.

---

# PART 1 — PRODUCT VISION

## 1.1 Product identity

**Product:** Momentum

**Tagline:** Build trust through action.

Momentum is a personal productivity and behavioural improvement application designed to help users:

- Overcome procrastination.
- Improve task initiation.
- Develop sustained attention.
- Reduce automatic social media checking through awareness and tracking.
- Keep realistic commitments.
- Track actual study and working hours.
- Develop consistent habits.
- Build self-trust.
- Replace destructive self-talk with constructive self-reflection.
- Understand behavioural patterns through analytics.
- Make personal development engaging through gamification.

Momentum is NOT simply a Pomodoro timer, task manager or habit tracker.

It combines productivity, behavioural tracking, accountability, gamification and personal development.

## 1.2 Product philosophy

The most important product principle is:

**Reward consistency, not perfection.**

The application must encourage meaningful work without creating unhealthy pressure, shame or compulsive productivity.

It must reward:

- Starting difficult tasks.
- Keeping realistic commitments.
- Sustaining focus.
- Returning after setbacks.
- Building consistency.
- Completing meaningful objectives.

It must never imply that a user's personal worth depends on productivity statistics.

## 1.3 Privacy

- Local-first application.
- No mandatory internet connection.
- No user accounts.
- No cloud dependency.
- No external AI APIs.
- No invasive monitoring.
- No automatic browser-history collection.
- No keystroke monitoring.
- No collection of private application contents.

All behavioural and personal reminder data must remain in the local SQLite database.

---

# PART 2 — TECHNICAL STACK

## 2.1 Mandatory stack

- C++20.
- Qt 6 Widgets.
- Qt 6 Core.
- Qt 6 GUI.
- Qt 6 SQL.
- CMake.
- SQLite.
- Qt Test.
- Windows 11 x64.
- MSVC where available.

Use QPainter for custom visual components.

Use Qt Stylesheets for consistent styling.

Do not use:

- Electron.
- React.
- Node.js.
- Python application runtimes.
- JavaScript application frameworks.
- Web-based application interfaces.

## 2.2 Architecture

Implement a modular architecture with clear separation between:

- Application entry point.
- Core application services.
- Domain models.
- Database.
- Repositories.
- Task management.
- Timer engines.
- Session management.
- Gamification engine.
- Reward engine.
- Achievement engine.
- Streak engine.
- Reminder engine.
- Analytics engine.
- Main UI.
- Floating widget.
- System tray integration.
- Testing.

Business logic must not be embedded inside UI components.

The timer engine must operate independently of UI refresh frequency.

Use:

- RAII.
- Smart pointers.
- Appropriate signals and slots.
- Explicit error handling.
- Transactions.
- Consistent naming conventions.
- Small, focused functions.

## 2.3 Suggested structure

Momentum/
- CMakeLists.txt
- README.md
- AGENTS.md
- resources/
  - icons/
  - styles/
  - images/
- docs/
  - PRODUCT_SPEC.md
  - ARCHITECTURE.md
  - DATABASE_SCHEMA.md
  - GAMIFICATION_SPEC.md
  - DEVELOPMENT_LOG.md
  - TESTING.md
- src/
  - main/
  - core/
  - models/
  - database/
  - repositories/
  - services/
  - timers/
  - gamification/
    - points/
    - experience/
    - streaks/
    - achievements/
    - rewards/
    - consequences/
    - boss_battles/
    - quests/
    - reminders/
    - personal_records/
  - analytics/
  - widgets/
  - ui/
    - mainwindow/
    - dashboard/
    - boards/
    - pomodoro/
    - stopwatch/
    - analytics/
    - rewards/
    - settings/
    - onboarding/
    - components/
  - utils/
- tests/
  - unit/
  - integration/
- installer/
- dist/

Improve the structure where necessary, but avoid unnecessary complexity.

---

# PART 3 — VISUAL DESIGN

## 3.1 Design references

The user supplied two reference images.

Reference image 1 defines the primary design identity.

Reference image 2 defines the analytics graph concept.

### Primary appearance

Use:

- Deep black background.
- Dark charcoal panels.
- Warm orange accents.
- Large circular countdown timer.
- Rounded navigation.
- Minimal icons.
- Clean typography.
- Generous spacing.
- Subtle shadows.
- Orange glow around active timer elements.

The second reference contributes:

- Smooth line charts.
- Gradient-filled chart areas.
- Weekly performance trends.
- Supporting metric cards.

Do not copy its purple palette.

## 3.2 Colour tokens

| Element | Colour |
|---|---|
| Main background | #080808 |
| Secondary background | #111111 |
| Navigation | #191919 |
| Card background | #171717 |
| Elevated surface | #222222 |
| Primary accent | #F49A45 |
| Accent hover | #FFAE62 |
| Primary text | #F4F4F4 |
| Secondary text | #A5A5A5 |
| Muted text | #777777 |
| Borders | #303030 |
| Success | #65B98A |
| Warning | #E6B45F |
| Error | #DB6666 |

Use consistent design tokens throughout the application.

Do not create unrelated visual styles for individual modules.

---

# PART 4 — MAIN APPLICATION

## 4.1 Navigation

Implement five primary navigation destinations:

1. Boards.
2. Pomodoro.
3. Analytics.
4. Rewards.
5. Settings.

The North Star/personal identity section should also be accessible through the Dashboard and Settings.

Use a rounded segmented navigation bar.

The active section must use the orange accent.

The application should open to the Dashboard by default.

Support normal window resizing and a sensible minimum size.

---

# PART 5 — TASK MANAGEMENT

Implement a fully functional task management system.

Features:

- Create tasks.
- Edit tasks.
- Delete tasks.
- Mark completed.
- Reopen completed tasks.
- Set priority.
- Set estimated duration.
- Add descriptions.
- Track actual focused duration.
- Track task status.
- Store creation and completion timestamps.

Task sections:

- To Do.
- In Progress.
- Completed.

Allow a maximum of three daily priority commitments, with a separate general backlog.

Tasks must be selectable from both timer modes.

Completed focus sessions and stopwatch sessions must update the linked task's actual duration.

Deleting a task must not destroy its historical session records.

---

# PART 6 — TIMER SYSTEM

Both timer modes must use a shared timer/session service.

The main application and floating widget must never have independent competing timer engines.

## 6.1 Pomodoro

Initial configuration:

| Mode | Duration |
|---|---:|
| Focus | 40 minutes |
| Short Break | 10 minutes |
| Long Break | 20 minutes |

Configurable durations.

Features:

- Circular countdown.
- Orange progress ring.
- Active task.
- Start.
- Pause.
- Resume.
- Reset.
- Early termination.
- Emergency override.
- Session history.
- Notifications.

Use QElapsedTimer or equivalent monotonic timing.

Do not rely on repeatedly decrementing integer counters.

Persist active session state and recover appropriately after restart.

Break sessions must not count as study time.

## 6.2 Normal study timer

Implement a separate stopwatch mode.

Features:

- Start.
- Pause.
- Resume.
- Stop.
- Reset.
- Task association.
- Optional session description.
- Actual elapsed-time display.

No automatic countdown.

No automatic breaks.

No forced Pomodoro intervals.

Use QElapsedTimer or equivalent monotonic timing.

Paused duration must not count towards actual study time.

Persist sessions across application restarts.

Allow manually entered study records, clearly marked as manual entries.

## 6.3 Study milestones

During both timer modes, track cumulative active study time.

Initial milestone schedule:

| Active study duration | Event |
|---|---|
| 30 minutes | Milestone 1 |
| 60 minutes | Milestone 2 |
| 90 minutes | Milestone 3 |
| 120 minutes | Milestone 4 |
| 180 minutes | Milestone 5 |
| 240 minutes | Milestone 6 |

Breaks and paused time must not count.

Each milestone can trigger:

- A small positive notification.
- Configurable MP reward.
- XP reward.
- A personal reminder.
- Achievement evaluation.

Never award the same milestone twice within the same logical study block.

Persist milestone history to prevent duplicate awards after restarts.

Allow users to configure notification frequency.

---

# PART 7 — FLOATING ALWAYS-ON-TOP WIDGET

Implement a separate native Qt floating widget.

Use appropriate Windows window flags, including Qt::WindowStaysOnTopHint where suitable.

Features:

- Always-on-top behaviour.
- Draggable positioning.
- Expanded state.
- Compact state.
- Minimise/collapse.
- Restore.
- Hide/show.
- System tray integration.
- Timer controls.
- Today's total study time.
- Current task.
- Streak indicator.
- Next study milestone.

The widget must support both:

- Pomodoro.
- Normal stopwatch.

The floating widget must observe the shared timer engine.

Any action from either interface must update the other immediately.

Minimising or hiding the widget must never pause or terminate a session.

Persist widget position and display preferences.

Closing the main window should optionally minimise Momentum to the system tray.

Provide an explicit Exit command.

Do not claim the application can prevent force-closing through Task Manager.

---

# PART 8 — DISTRACTION TRACKING

Implement a distraction inbox.

During a session, allow the user to capture an unrelated thought or distraction through a configurable shortcut.

Categories:

- Social media.
- YouTube/video.
- Unrelated research.
- Random thought.
- Personal errand.
- Other.

Store:

- Description.
- Category.
- Timestamp.
- Associated session.

Allow review and dismissal.

The MVP is tracking-only.

Do not implement website blocking, application blocking, browser surveillance, DNS modification or invasive monitoring.

---

# PART 9 — GAMIFICATION ENGINE

This is a major product subsystem.

Implement it as a modular service independent of UI presentation.

The gamification engine must receive verified application events, calculate rewards and update persistent records.

Examples of events:

- Focus session completed.
- Stopwatch session completed.
- Study milestone reached.
- Task completed.
- Daily contract completed.
- Streak day qualified.
- Boss battle completed.
- Comeback achieved.
- Weekly review completed.

All reward calculations must be centralised.

Do not award points independently from multiple UI components.

Use unique event identifiers and database transactions to prevent duplicate rewards.

## 9.1 Momentum Points (MP)

MP is the application's spendable virtual currency.

MP can be:

- Earned.
- Spent.
- Deducted through configured consequences.
- Viewed in transaction history.

Initial suggested earning values:

| Activity | MP |
|---|---:|
| 30-minute study milestone | 10 |
| 60-minute study milestone | 15 |
| 90-minute study milestone | 20 |
| 120-minute study milestone | 25 |
| 180-minute study milestone | 30 |
| 240-minute study milestone | 40 |
| Planned task completion | 15 |
| Daily contract completion | 25 |
| Daily review | 10 |
| Qualifying streak day | 10 |
| Weekly review | 20 |

These values are configurable.

IMPORTANT:

These are cumulative milestone rewards, not repeated rewards for all previously completed milestones.

Do not double-count the same activity across milestone, session and quest events.

Introduce reasonable configurable daily earning limits.

MP cannot become negative.

Maintain a complete transaction history:

- Transaction ID.
- Event ID.
- Transaction type.
- Amount.
- Description.
- Timestamp.
- Related task/session/achievement.

## 9.2 Experience Points (XP)

XP is permanent progression.

XP and MP must be separate systems.

XP:

- Accumulates permanently.
- Cannot be deducted.
- Cannot be spent.
- Determines the user's level.
- Unlocks titles and progression achievements.

Suggested initial progression:

| Level | Title | XP |
|---|---|---:|
| 1 | Beginner | 0 |
| 2 | Apprentice | 200 |
| 3 | Practitioner | 500 |
| 4 | Consistent | 1,000 |
| 5 | Disciplined | 2,000 |
| 6 | Dedicated | 3,500 |
| 7 | Master | 5,500 |
| 8 | Elite | 8,000 |

Implement configurable progression.

Award XP for verified meaningful activity.

Do not allow XP farming by repeatedly starting and stopping timers.

Maintain a permanent XP history.

## 9.3 Daily commitment contracts

Each day, allow the user to create up to three priority commitments.

Each commitment should contain:

- Title.
- Description.
- Estimated effort.
- Linked task where applicable.
- Completion criteria.
- Status.

At the beginning of the day, the user confirms their daily contract.

Once confirmed, changes should be logged transparently.

Allow reasonable modifications when circumstances change.

The daily review must ask:

- Which commitments were completed?
- Which were not?
- What prevented completion?
- What can be improved tomorrow?

Do not equate a failed commitment with personal failure.

## 9.4 Daily streak engine

The user selected a COMBINED qualification rule.

A day qualifies only when:

1. At least 80% of realistic daily commitments are completed.
2. A configurable minimum active study duration is achieved.
3. The daily review is completed.

Initial default minimum study duration: 60 minutes.

Make the threshold configurable.

Use actual session records to calculate study time.

Do not count breaks.

Handle rounding and commitment counts correctly.

If the user has fewer than three commitments, calculate the percentage against the actual number of confirmed commitments.

Support:

- Current streak.
- Longest streak.
- Historical streak records.
- Streak calendar.
- Next milestone.
- Streak awards.

Suggested milestones:

| Consecutive qualifying days | Award |
|---:|---|
| 3 | First Steps |
| 7 | Consistency Bronze |
| 14 | Discipline Silver |
| 21 | Habit Builder |
| 30 | Consistency Gold |
| 60 | Unstoppable |
| 90 | Master of Momentum |
| 180 | Discipline Elite |
| 365 | Year of Consistency |

Award permanent achievements when milestones are reached.

A broken streak must not erase previously earned achievements.

Support scheduled rest days and emergency pauses.

Do not incentivise studying while ill or sacrificing sleep to protect a streak.

Use the local calendar and timezone consistently, including across application restarts.

## 9.5 Achievement system

Implement a permanent achievement collection.

Categories:

- Focus.
- Consistency.
- Streaks.
- Tasks.
- Comebacks.
- Boss battles.
- Personal records.
- Long-term progression.

Achievements should include:

- Name.
- Description.
- Icon.
- Category.
- Unlock criteria.
- Unlock timestamp.
- Optional MP/XP reward.

Achievements are permanent.

They must not be removed after a broken streak or reduced productivity period.

---

# PART 10 — PERSONAL NORTH STAR AND REMINDERS

This is one of the most important product features.

Its purpose is to help users develop constructive internal dialogue and reconnect with their personal ambitions.

Call this feature:

**YOUR NORTH STAR**

## 10.1 Onboarding reflection

During first launch, introduce a reflective onboarding experience.

Allow the user to answer:

1. What kind of professional do I want to become?
2. What opportunities am I working towards?
3. What kind of person do I want to become?
4. What habits am I trying to overcome?
5. Why does this journey matter to me?
6. What would I like my life to look like in three to five years?
7. What would I like my future self to remember?

Answers must be editable later.

Do not require completion of every question to use the application.

Store all responses locally.

## 10.2 Personal reminder library

Allow users to create their own reminder messages.

Support categories:

- Career aspirations.
- Personal identity.
- Self-trust.
- Discipline.
- Overcoming procrastination.
- Long-term goals.
- Future self.
- Recovery after setbacks.

Allow users to add, edit, delete, enable and disable reminders.

## 10.3 Built-in reminder library

Provide optional predefined constructive reminders.

Examples:

- You are keeping a promise you made to yourself.
- Your future is not determined by today's performance.
- You don't need to be perfect. You need to keep showing up.
- Every completed problem builds your technical understanding.
- You started despite not feeling motivated.
- Your discipline is being built through repeated actions.
- A setback is an event, not your identity.
- You can make a better decision with the time you have now.

Do not use shame, threats or self-condemning language.

## 10.4 Negative thought to constructive response

Allow users to record recurring negative thoughts and create constructive alternatives.

Examples:

Negative: "I'm lazy."

Alternative: "I'm learning to manage my attention and execute consistently."

Negative: "I'll never succeed."

Alternative: "My future is not predetermined by today's performance."

Negative: "I've wasted my life."

Alternative: "I can make a better decision with the time I have now."

This is a user-created reflection feature, not a diagnostic or therapeutic system.

Do not automatically reinterpret sensitive personal thoughts using an external AI service.

## 10.5 Reminder triggers

Allow reminders to appear:

- At the beginning of a focus session.
- At study milestones.
- After returning from an abandoned session.
- During daily review.
- During weekly review.
- When a comeback achievement is unlocked.

Provide configurable frequency and categories.

Do not interrupt the user excessively.

Allow reminders to be disabled during deep work.

Personal reminders should take priority over generic messages when enabled.

---

# PART 11 — MOTIVATIONAL STUDY MILESTONES

At 30, 60, 90, 120, 180 and 240 minutes of cumulative active study, optionally display milestone notifications.

Examples:

30 minutes:

"You chose to stay with the work instead of escaping into distractions."

60 minutes:

"You're keeping a promise you made to yourself."

90 minutes:

"Your future engineering skills are being built through today's practice."

120 minutes:

"You don't need to know everything today. You need to understand something more than yesterday."

180 minutes:

"Your technical depth is built through thousands of focused minutes like these."

Use the user's personal reminders where available.

Notification controls must allow:

- Enable/disable.
- Frequency.
- Message categories.
- Custom messages.
- Quiet periods.
- Notification previews.

Do not display a notification every few minutes.

---

# PART 12 — REWARD SHOP

Implement a fully functional virtual reward shop.

The user must be able to create custom rewards.

Initial examples:

| Reward | Suggested cost |
|---|---:|
| Music session | 60 MP |
| Web-series episode | 120 MP |
| Movie night | 250 MP |
| Custom entertainment reward | User-defined |

Reward categories:

- Music.
- Movies.
- Web series.
- Gaming.
- Hobbies.
- Custom personal rewards.

Rewards are self-managed privileges.

Do not integrate with streaming service accounts or automatically unlock external content.

## Redemption workflow

1. User selects a reward.
2. Application checks MP balance.
3. User confirms redemption.
4. MP is deducted transactionally.
5. Redemption is recorded.
6. Reward voucher appears in the redeemed rewards history.

Prevent duplicate deductions.

Allow the user to configure reward descriptions and costs.

Do not make essential activities, food, sleep, exercise, social contact or access to support conditional on points.

---

# PART 13 — ADAPTIVE CONSEQUENCE SYSTEM

The user wants configurable adaptive consequences.

Implement a controlled accountability system.

IMPORTANT: Adaptivity must never become arbitrary punishment.

## 13.1 Point deductions

Allow configurable deductions for clearly defined, user-confirmed behaviours.

Initial examples:

| Behaviour | Suggested deduction |
|---|---:|
| Deliberately abandon a confirmed commitment | -5 MP |
| Repeated unexplained abandonment | -10 MP |
| Falsely mark a task complete | -15 MP |
| Skip daily review | -3 MP |

These are suggestions, not automatic universal rules.

The user must be able to configure them.

Never create a negative MP balance.

## 13.2 Adaptive escalation

Escalation may occur only after repeated, unexplained avoidance.

The system must consider:

- Number of recent missed commitments.
- User-recorded reasons.
- Frequency of abandonment.
- Whether targets were realistic.
- Previous corrective actions.

Suggested levels:

Level 0:
- Gentle reminder.

Level 1:
- Small MP deduction.
- Short accountability reflection.

Level 2:
- Larger but capped MP deduction.
- Corrective action.

Level 3:
- User-selected voluntary accountability challenge.

Never escalate indefinitely.

Provide an explicit maximum intensity.

Require user confirmation before applying consequences where appropriate.

## 13.3 Corrective actions

Examples:

- Break an unfinished task into smaller steps.
- Complete a 15-minute restart session.
- Write down the distraction trigger.
- Reconsider unrealistic workload.
- Complete a short daily reflection.
- Schedule a specific restart time.

Corrective actions should address the cause of avoidance rather than simply create additional work.

## 13.4 Digital detox commitments

Support voluntary social media detox contracts.

Options:

- One-day detox.
- Two-day detox.
- Three-day detox.
- Custom duration.

The user explicitly commits to avoiding selected platforms.

Momentum records the commitment and displays reminders.

IMPORTANT:

The initial application is tracking-only regarding external applications and websites.

Do not implement DNS manipulation, hidden monitoring, website blocking or forced application restrictions.

Do not claim that a detox contract is technically enforced.

Allow emergency override and record the override transparently.

## 13.5 Physical challenges

Allow optional user-configured movement challenges.

Examples:

- Comfortable pushup set.
- Comfortable pullup set.
- Short movement break.
- Walking break.

The user must define their own safe limits.

Never automatically prescribe a physically demanding challenge based on productivity failure.

Never use exercise as a compulsory punishment.

Avoid encouraging exercise when the user reports pain, injury, illness or fatigue.

---

# PART 14 — BOSS BATTLES

Implement a dedicated boss battle system.

A boss battle represents a difficult task or project the user has been avoiding.

Users can create custom boss battles.

Example:

Name: The Mathematics Mountain.

Objectives:

- Understand the required theory.
- Complete 10 selected PYQs.
- Review mistakes.
- Complete a timed practice.

Each boss battle should contain:

- Name.
- Description.
- Difficulty.
- Objectives.
- Linked tasks.
- Progress.
- Start date.
- Target date.
- Completion status.
- Rewards.
- Completion timestamp.

Suggested difficulty levels:

- Easy.
- Medium.
- Hard.
- Expert.

Reward completion through configurable MP and XP.

Do not reward time alone when the challenge requires measurable deliverables.

Allow boss battles to be paused and resumed.

Support a comeback achievement when the user successfully resumes a previously abandoned boss battle.

Boss battles must not become a source of unrealistic workload.

---

# PART 15 — COMEBACK ACHIEVEMENTS

This is a core feature.

Reward the ability to recover after an unproductive period.

Suggested achievements:

| Achievement | Condition |
|---|---|
| Back on Track | Complete a commitment after a missed day |
| The Return | Complete 3 qualifying days after a setback |
| Resilience | Complete 7 qualifying recovery days |
| Never Gave Up | Successfully resume an abandoned boss battle |
| Second Wind | Improve weekly consistency after a poor week |

Keep all earned achievements permanently.

Do not treat a broken streak as loss of previous progress.

The application should use constructive recovery messages.

Example:

"Your comeback starts today."

---

# PART 16 — PERSONAL RECORDS

Implement a personal records subsystem.

Track:

- Longest uninterrupted focus session.
- Most focused hours in one week.
- Highest weekly commitment completion rate.
- Longest qualifying daily streak.
- Most tasks completed in a week.
- Lowest distraction frequency.
- Highest number of completed focus sessions.
- Best monthly consistency.
- Most successful comeback week.
- Most boss battles completed.

Records must be calculated from actual database data.

Distinguish between:

- Current record.
- Previous record.
- New record.
- Record date.

Only update a record when it is genuinely surpassed.

Do not turn extreme study duration into a competitive target.

Do not incentivise sleep deprivation or unhealthy overwork.

---

# PART 17 — DAILY AND WEEKLY QUESTS

Implement optional challenges based on actual user commitments.

Examples:

Daily quests:

- Complete two hours of study.
- Complete three priority tasks.
- Complete daily review.
- Capture and review distractions.
- Finish one selected boss objective.

Weekly quests:

- Complete 12 focused study hours.
- Complete a defined number of priority tasks.
- Maintain a qualifying streak.
- Complete a weekly review.

Each quest should contain:

- Description.
- Criteria.
- Progress.
- MP reward.
- XP reward.
- Completion status.

Quests must be configurable.

Do not create arbitrary quests that contradict the user's actual commitments.

Avoid duplicating rewards for the same activity without explicit balancing rules.

---

# PART 18 — MOMENTUM TIMELINE

Implement a chronological history of important personal progress.

Record milestones such as:

- First completed focus session.
- First seven-day streak.
- First boss battle defeated.
- First 20-hour study week.
- First comeback achievement.
- First 30-day consistency milestone.
- First 100 completed tasks.
- First level milestone.
- New personal records.

Display these as a chronological timeline.

Allow filtering by:

- All.
- Focus.
- Achievements.
- Streaks.
- Boss battles.
- Personal records.

This timeline must use real historical events.

---

# PART 19 — ANALYTICS

Implement a dedicated analytics section.

Use QPainter for custom charts.

The design must follow the second reference's smooth graph concept and the first reference's black/orange palette.

## Main graph

Support:

- Day.
- Week.
- Month.

Metrics:

- Daily focused minutes.
- Completed sessions.
- Tasks completed.
- Commitment completion.

Display:

- Orange smooth curve.
- Translucent orange area.
- Grid lines.
- Axis labels.
- Hover information.
- Responsive resizing.

## Supporting metrics

- Total focused time.
- Pomodoro sessions.
- Stopwatch sessions.
- Tasks completed.
- Average session duration.
- Distraction entries.
- Commitment completion rate.
- Current streak.
- MP earned.
- XP earned.

## Additional graphs

Where useful, provide:

- Commitment reliability trend.
- Streak calendar.
- MP transaction history.
- XP progression.
- Weekly study duration.

Never fabricate historical values.

Display suitable empty states.

---

# PART 20 — SETTINGS

Implement functional settings for:

Timer:
- Focus duration.
- Short break.
- Long break.
- Stopwatch behaviour.

Floating widget:
- Always-on-top.
- Compact mode.
- Position.
- System tray.
- Show/hide.

Gamification:
- MP earning values.
- XP progression.
- Daily streak threshold.
- Minimum study duration.
- Achievement notifications.
- Reward costs.
- Consequence intensity.
- Point deductions.
- Daily earning cap.

Reminders:
- Personal reminders.
- Built-in reminders.
- Categories.
- Frequency.
- Quiet periods.
- Negative-thought alternatives.

Rewards:
- Custom reward creation.
- Reward editing.
- Reward cost.
- Reward history.

Appearance:
- Dark theme.
- Orange accent.
- Timer animations.

Data:
- Database location.
- CSV export.
- Backup.
- Restore.
- Reset with confirmation.

All settings must persist.

---

# PART 21 — DATABASE DESIGN

Use SQLite with schema versioning.

Suggested tables:

- tasks
- focus_sessions
- study_sessions
- distractions
- daily_commitments
- daily_reviews
- streak_records
- points_transactions
- xp_transactions
- user_levels
- achievements
- unlocked_achievements
- rewards
- reward_redemptions
- consequences
- consequence_history
- boss_battles
- boss_objectives
- quests
- quest_progress
- personal_reminders
- north_star_responses
- negative_thoughts
- constructive_responses
- personal_records
- milestone_events
- application_settings
- timer_state

You may consolidate tables where appropriate.

Use appropriate foreign keys and indexes.

Enable foreign key enforcement.

Store timestamps consistently in UTC.

Display local time.

Use transactions for all reward, deduction, redemption and achievement operations.

Implement safe migrations.

Never silently destroy historical data.

## Critical data integrity rules

- Every reward event must be unique.
- Every XP award must be traceable.
- Every MP transaction must be traceable.
- Reward redemption must be atomic.
- A milestone must not award points twice.
- A streak milestone must not unlock twice.
- A completed achievement must remain permanent.
- Timer recovery must not create duplicate sessions.
- Historical session data must survive task deletion.

Implement an event-processing mechanism with idempotency keys.

---

# PART 22 — TESTING

Testing is mandatory.

Write actual unit and integration tests.

Test:

Timer:
- Countdown.
- Stopwatch.
- Pause.
- Resume.
- Reset.
- Recovery.
- Break exclusion.
- Daily aggregation.

Task management:
- CRUD.
- Completion.
- Duration updates.

Floating widget:
- Always-on-top.
- Minimise.
- Expand.
- Synchronisation.
- System tray.
- Timer continuity.

Gamification:
- MP calculation.
- XP calculation.
- Level progression.
- MP deductions.
- Reward redemption.
- Duplicate reward prevention.
- Streak qualification.
- Streak breaks.
- Rest days.
- Comeback achievements.
- Boss battle completion.
- Quest progression.
- Personal record updates.
- Reminder selection.
- Adaptive consequence limits.

Database:
- Initialisation.
- Migrations.
- Transactions.
- Rollbacks.
- Backup.
- Restore.
- Persistence.

Integration workflows:

1. Create a task.
2. Create a daily commitment.
3. Start a Pomodoro.
4. Reach a study milestone.
5. Verify MP and XP.
6. Complete the task.
7. Verify daily progress.
8. Complete the daily review.
9. Verify streak qualification.
10. Verify achievement evaluation.

Additional workflow:

1. Start a normal stopwatch.
2. Record active time.
3. Pause and resume.
4. Stop.
5. Verify actual study time.
6. Verify analytics.
7. Verify task duration.
8. Verify rewards.

Additional gamification workflow:

1. Create a boss battle.
2. Complete its objectives.
3. Unlock rewards.
4. Verify achievement history.
5. Simulate a setback.
6. Complete comeback conditions.
7. Verify comeback achievement.

Use CMake and CTest.

Fix failures.

Do not disable failing tests to produce a successful report.

---

# PART 23 — WINDOWS INSTALLER

The final deliverable MUST include a Windows installer.

Use a suitable packaging system:

- Qt Installer Framework.
- NSIS.
- CPack with a suitable Windows generator.

Choose the most reliable available option.

Build a Release x64 executable.

Use windeployqt where appropriate.

Bundle all required Qt runtime dependencies and application resources.

Installer requirements:

- Standard Windows installation directory.
- Start Menu shortcut.
- Optional desktop shortcut.
- Application icon.
- Uninstaller.
- Windows Installed Apps compatibility.
- Proper application metadata.
- No dependency on the development environment.

Metadata:

- Product: Momentum.
- Publisher: Momentum.
- Version: 1.0.0.
- Architecture: x64.

Expected installer filename:

Momentum-Setup-1.0.0-x64.exe

Validate installation, launching, database initialisation, timer operation, floating widget and uninstallation where possible.

If code signing is unavailable, produce an unsigned installer and document possible SmartScreen warnings.

Also produce a portable Release build if feasible.

Never claim that an installer was tested if it was only generated.

---

# PART 24 — DEVELOPMENT EXECUTION PROTOCOL

Execute all phases autonomously.

### Phase 0 — Environment inspection

Inspect compiler, CMake, Qt, SQLite, Windows SDK and installer tooling.

Inspect supplied reference images.

### Phase 1 — Architecture and documentation

Create:

- PRODUCT_SPEC.md
- ARCHITECTURE.md
- DATABASE_SCHEMA.md
- GAMIFICATION_SPEC.md
- DEVELOPMENT_LOG.md
- TESTING.md

### Phase 2 — Foundation

Implement application shell, database, models and navigation.

Compile.

### Phase 3 — Tasks

Implement boards and task persistence.

Test.

### Phase 4 — Timer engines

Implement Pomodoro and stopwatch.

Test timing and persistence.

### Phase 5 — Floating widget

Implement expanded and compact states, always-on-top behaviour, tray and shared timer integration.

Test.

### Phase 6 — Distraction tracking

Implement distraction inbox.

Test.

### Phase 7 — Gamification foundation

Implement event processing, MP, XP, transactions and levels.

Test idempotency.

### Phase 8 — Daily contracts and streaks

Implement daily commitments, reviews, streak qualification and milestone awards.

Test calendar boundaries and timezone behaviour.

### Phase 9 — North Star and reminders

Implement onboarding, personal reminders, built-in messages and constructive self-reflection.

### Phase 10 — Rewards and consequences

Implement reward shop, redemption, configurable deductions, adaptive accountability and digital detox contracts.

### Phase 11 — Boss battles and achievements

Implement objectives, rewards, comeback achievements and permanent achievement history.

### Phase 12 — Quests and personal records

Implement daily/weekly quests and personal records.

### Phase 13 — Momentum Timeline

Implement chronological milestones.

### Phase 14 — Analytics

Implement actual-data charts and historical reporting.

### Phase 15 — Settings

Implement configuration, CSV export and backup/restore.

### Phase 16 — Visual refinement

Review all screens and widgets against supplied references.

### Phase 17 — Testing

Execute complete unit and integration tests.

Fix all discovered issues.

### Phase 18 — Release packaging

Build Release x64.

Bundle dependencies.

Generate the Windows installer.

Validate the installed application.

### Phase 19 — Final acceptance

Review every acceptance criterion.

Update documentation.

Prepare final delivery report.

Do not ask the user for approval between phases.

Do not stop after producing a plan.

Do not stop after the first successful compilation.

Continue until the implementation is complete or a genuine environment limitation prevents further progress.

---

# PART 25 — DEFINITION OF DONE

The MVP is complete only when:

[ ] Native C++ application builds successfully.

[ ] Application launches on Windows 11.

[ ] Black/orange visual design is implemented.

[ ] Task management works.

[ ] Pomodoro works.

[ ] Normal stopwatch works.

[ ] Floating always-on-top widget works.

[ ] Widget supports expanded and compact states.

[ ] Main window and widget share timer state.

[ ] Distraction inbox works.

[ ] Study time is calculated accurately.

[ ] Analytics displays actual data.

[ ] MP and XP are separate.

[ ] MP earning and deductions work.

[ ] XP progression works.

[ ] Levels unlock correctly.

[ ] Daily contracts work.

[ ] Combined streak qualification works.

[ ] Streak milestone awards work.

[ ] North Star onboarding works.

[ ] Personal reminder library works.

[ ] Built-in reminders work.

[ ] Constructive self-reflection works.

[ ] Study milestone notifications work.

[ ] Reward shop works.

[ ] Reward redemption is transactional.

[ ] Adaptive consequences work within configured limits.

[ ] Digital detox contracts work as tracking-only commitments.

[ ] Boss battles work.

[ ] Comeback achievements work.

[ ] Personal records work.

[ ] Daily and weekly quests work.

[ ] Momentum Timeline works.

[ ] All settings persist.

[ ] Database backup and CSV export work.

[ ] Unit tests pass.

[ ] Integration tests pass.

[ ] CTest executes successfully.

[ ] Release build succeeds.

[ ] Windows installer is generated.

[ ] Installed application launches independently.

[ ] Uninstallation works.

[ ] Documentation is complete.

If something cannot be completed, state the exact reason and remaining work.

Never claim completion falsely.

---

# PART 26 — FINAL INSTRUCTIONS

The objective is to deliver a complete native Windows application, not a convincing prototype.

Prioritise functional correctness, data integrity and maintainability over unnecessary visual complexity.

Keep all reward calculations centralised.

Prevent duplicate rewards.

Preserve historical data.

Use actual recorded activity.

Keep the application lightweight.

Do not introduce unnecessary dependencies.

Do not implement features outside the specified scope.

Maintain DEVELOPMENT_LOG.md throughout development.

Before finishing, perform a complete acceptance review.

The final response must report:

1. Implemented features.
2. Functional features.
3. Compilation results.
4. Unit and integration test results.
5. Gamification test results.
6. Installer generation and validation results.
7. Exact installer location.
8. Exact installation instructions.
9. Known limitations.

**ULTIMATE OBJECTIVE: Deliver Momentum as a complete, installable, native C++ Windows 11 application combining task management, Pomodoro, normal stopwatch, floating widget, distraction tracking, analytics, personal North Star, MP, XP, levels, daily streaks, achievements, rewards, adaptive consequences, boss battles, comeback achievements, personal records, quests and a chronological progress timeline.**

Begin by inspecting the development environment and supplied reference images. Then execute the complete development workflow autonomously.