enable_testing()

find_package(Qt6 REQUIRED COMPONENTS Test)

# Register a test and, on headless Linux, force the offscreen QPA platform.
function(fasthub_add_test test_name target_name)
    add_test(NAME ${test_name} COMMAND ${target_name})
    if(UNIX AND NOT APPLE)
        set_tests_properties(${test_name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endif()
endfunction()

add_subdirectory(core_tests)
add_subdirectory(database_tests)
add_subdirectory(search_tests)
add_subdirectory(workspace_tests)
add_subdirectory(sync_tests)
add_subdirectory(theme_tests)
add_subdirectory(qr_tests)
add_subdirectory(markdown_tests)
add_subdirectory(steam_tests)
add_subdirectory(telegram_tests)
add_subdirectory(canvas_tests)
add_subdirectory(misc_tests)
