add_executable(workspace_tests local_file_provider_test.cpp)
target_link_libraries(workspace_tests PRIVATE Qt6::Test workspace infrastructure)
fasthub_add_test(workspace_tests workspace_tests)

add_executable(file_locator_tests file_locator_test.cpp)
target_link_libraries(file_locator_tests PRIVATE Qt6::Test workspace infrastructure)
fasthub_add_test(file_locator_tests file_locator_tests)

add_executable(link_parser_test link_parser_test.cpp)
target_link_libraries(link_parser_test PRIVATE Qt6::Test workspace infrastructure)
fasthub_add_test(link_parser_test link_parser_test)

add_executable(ui_layout_tests ui_layout_test.cpp)
target_link_libraries(ui_layout_tests PRIVATE Qt6::Test Qt6::Widgets ui workspace infrastructure)
fasthub_add_test(ui_layout_tests ui_layout_tests)
