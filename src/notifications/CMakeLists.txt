add_library(notifications STATIC
    notification_center.cpp
    notification_center.h
)
target_include_directories(notifications PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(notifications PRIVATE Qt6::Core)
