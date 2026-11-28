cmake_minimum_required(VERSION 3.16)
project(tui_calendar VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CALENDAR_LIB_SOURCES
  src/Utils.cpp
  src/calendar/Calendar.cpp
  src/calendar/Event.cpp
  src/calendar/RecurrenceRule.cpp
  src/calendar/Date.cpp
  src/commands/Command.cpp
  src/commands/ViewCommand.cpp
  src/commands/AddCommand.cpp
  src/commands/RemoveCommand.cpp
  src/commands/EditCommand.cpp
  src/commands/LoginCommand.cpp
  src/commands/ImportCommand.cpp
  src/commands/ExportCommand.cpp
  src/commands/SetTimezoneCommand.cpp
  src/security/Encryption.cpp
  src/security/UserManager.cpp
)

add_library(calendar_lib STATIC ${CALENDAR_LIB_SOURCES})
target_include_directories(calendar_lib PUBLIC ${PROJECT_SOURCE_DIR}/include)

add_executable(tui_calendar src/main.cpp)
target_link_libraries(tui_calendar PRIVATE calendar_lib)

include(CTest)
if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
