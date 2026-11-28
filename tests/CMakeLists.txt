cmake_minimum_required(VERSION 3.16)

add_executable(date_tests date_tests.cpp)
target_link_libraries(date_tests PRIVATE calendar_lib)

add_test(NAME date_tests COMMAND date_tests)
