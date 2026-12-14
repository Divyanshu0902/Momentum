function(add_momentum_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE momentum_core Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endfunction()

add_momentum_test(test_database unit/test_database.cpp)
add_momentum_test(test_tasks_and_timer unit/test_tasks_and_timer.cpp)
add_momentum_test(test_gamification unit/test_gamification.cpp)
add_momentum_test(test_streaks_and_progression unit/test_streaks_and_progression.cpp)
add_momentum_test(test_integration integration/test_integration.cpp)
