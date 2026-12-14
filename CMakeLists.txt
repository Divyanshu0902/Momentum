cmake_minimum_required(VERSION 3.24)
project(Momentum VERSION 1.1.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

if(NOT CMAKE_PREFIX_PATH AND EXISTS "D:/Qt/6.8.1/mingw_64")
    list(APPEND CMAKE_PREFIX_PATH "D:/Qt/6.8.1/mingw_64")
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Sql Network Test Svg)

set(MOMENTUM_CORE_SOURCES
    src/models/DomainModels.h
    src/utils/TimeUtils.h
    src/utils/SoundPlayer.h
    src/utils/SoundPlayer.cpp
    src/core/Theme.h
    src/core/Theme.cpp
    src/core/ApplicationController.h
    src/core/ApplicationController.cpp
    src/database/DatabaseManager.h
    src/database/DatabaseManager.cpp
    src/repositories/TaskRepository.h
    src/repositories/TaskRepository.cpp
    src/repositories/SessionRepository.h
    src/repositories/SessionRepository.cpp
    src/repositories/CommitmentRepository.h
    src/repositories/CommitmentRepository.cpp
    src/repositories/GamificationRepository.h
    src/repositories/GamificationRepository.cpp
    src/repositories/RewardsConsequenceRepository.h
    src/repositories/RewardsConsequenceRepository.cpp
    src/repositories/ProgressionRepository.h
    src/repositories/ProgressionRepository.cpp
    src/repositories/NorthStarRepository.h
    src/repositories/NorthStarRepository.cpp
    src/timers/TimerEngine.h
    src/timers/TimerEngine.cpp
    src/gamification/points/GamificationEngine.h
    src/gamification/points/GamificationEngine.cpp
    src/gamification/streaks/StreakEngine.h
    src/gamification/streaks/StreakEngine.cpp
    src/gamification/achievements/AchievementEngine.h
    src/gamification/achievements/AchievementEngine.cpp
    src/gamification/rewards/RewardEngine.h
    src/gamification/rewards/RewardEngine.cpp
    src/gamification/consequences/ConsequenceEngine.h
    src/gamification/consequences/ConsequenceEngine.cpp
    src/gamification/boss_battles/BossBattleService.h
    src/gamification/boss_battles/BossBattleService.cpp
    src/gamification/quests/QuestService.h
    src/gamification/quests/QuestService.cpp
    src/gamification/personal_records/PersonalRecordService.h
    src/gamification/personal_records/PersonalRecordService.cpp
    src/gamification/reminders/ReminderEngine.h
    src/gamification/reminders/ReminderEngine.cpp
    src/analytics/AnalyticsEngine.h
    src/analytics/AnalyticsEngine.cpp
    src/ui/components/CircularTimerWidget.h
    src/ui/components/CircularTimerWidget.cpp
    src/ui/components/SmoothAreaChartWidget.h
    src/ui/components/SmoothAreaChartWidget.cpp
    src/ui/components/StreakCalendarWidget.h
    src/ui/components/StreakCalendarWidget.cpp
    src/ui/onboarding/NorthStarDialog.h
    src/ui/onboarding/NorthStarDialog.cpp
    src/ui/dashboard/DashboardPage.h
    src/ui/dashboard/DashboardPage.cpp
    src/ui/boards/BoardsPage.h
    src/ui/boards/BoardsPage.cpp
    src/ui/pomodoro/PomodoroPage.h
    src/ui/pomodoro/PomodoroPage.cpp
    src/ui/analytics/AnalyticsPage.h
    src/ui/analytics/AnalyticsPage.cpp
    src/ui/logs/LogsPage.h
    src/ui/logs/LogsPage.cpp
    src/ui/rewards/RewardsPage.h
    src/ui/rewards/RewardsPage.cpp
    src/ui/settings/SettingsPage.h
    src/ui/settings/SettingsPage.cpp
    src/widgets/FloatingTimerWidget.h
    src/widgets/FloatingTimerWidget.cpp
    src/widgets/TrayController.h
    src/widgets/TrayController.cpp
    src/ui/mainwindow/MainWindow.h
    src/ui/mainwindow/MainWindow.cpp
    resources/resources.qrc
)

add_library(momentum_core STATIC ${MOMENTUM_CORE_SOURCES})
target_include_directories(momentum_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(momentum_core PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::Svg
)
if(WIN32)
    target_link_libraries(momentum_core PUBLIC dwmapi winmm)
endif()

if(MINGW)
    set(MOMENTUM_RC_OBJ "${CMAKE_CURRENT_BINARY_DIR}/momentum_rc.obj")
    add_custom_command(
        OUTPUT "${MOMENTUM_RC_OBJ}"
        COMMAND "${CMAKE_RC_COMPILER}" -O coff
                -i "${CMAKE_CURRENT_SOURCE_DIR}/resources/momentum.rc"
                -o "${MOMENTUM_RC_OBJ}"
        DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/resources/momentum.rc"
                "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/momentum.ico"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/resources"
        COMMENT "Compiling Windows resource file"
    )
    add_executable(Momentum WIN32
        src/main/main.cpp
        "${MOMENTUM_RC_OBJ}"
    )
else()
    add_executable(Momentum WIN32
        src/main/main.cpp
        resources/momentum.rc
    )
endif()
target_link_libraries(Momentum PRIVATE momentum_core Qt6::Network)

enable_testing()
add_subdirectory(tests)
