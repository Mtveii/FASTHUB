add_executable(canvas_tests canvas_document_test.cpp)
target_link_libraries(canvas_tests PRIVATE Qt6::Test core)
fasthub_add_test(canvas_tests canvas_tests)
