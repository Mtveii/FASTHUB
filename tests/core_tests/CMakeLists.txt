add_executable(core_tests id_utils_test.cpp)
target_link_libraries(core_tests PRIVATE Qt6::Test core)
fasthub_add_test(core_tests core_tests)
