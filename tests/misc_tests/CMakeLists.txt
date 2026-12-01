add_executable(misc_tests misc_tests.cpp)
target_link_libraries(misc_tests PRIVATE Qt6::Test Qt6::Core notifications workspace)
fasthub_add_test(misc_tests misc_tests)
