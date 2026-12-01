add_executable(sync_tests sync_service_test.cpp)
target_link_libraries(sync_tests PRIVATE Qt6::Test Qt6::Sql Qt6::Concurrent sync database core infrastructure)
fasthub_add_test(sync_tests sync_tests)
