# Project Definition
cmake_minimum_required(VERSION 3.10.0)
project(calendarApp VERSION 0.1.0 LANGUAGES C CXX)

# Compiler Settings
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Library Definition (calendar_lib)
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
# Make the "include" directory available to targets linking this library
target_include_directories(calendar_lib PUBLIC ${PROJECT_SOURCE_DIR}/include)

# Main Executable Definition (tui_calendar_v2)
add_executable(calendarApp src/main.cpp)
target_link_libraries(calendarApp
  PRIVATE calendar_lib
)