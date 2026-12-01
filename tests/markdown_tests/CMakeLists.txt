add_executable(markdown_tests markdown_renderer_test.cpp)
target_link_libraries(markdown_tests PRIVATE Qt6::Test Qt6::Gui Qt6::Widgets ui md4c)
fasthub_add_test(markdown_tests markdown_tests)
