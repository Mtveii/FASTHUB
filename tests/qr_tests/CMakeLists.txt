add_executable(qr_tests qr_login_dialog_test.cpp)
target_link_libraries(qr_tests PRIVATE Qt6::Test Qt6::Gui Qt6::Widgets ui qrcodegen)
fasthub_add_test(qr_tests qr_tests)
