# CalendarApp

A terminal-based calendar application supporting multiple user roles, event management, and advanced recurrence handling.

## Features

* **User Roles & Permissions**

  * **Guest**: View public events only. Cannot add or modify events.
  * **User**: Manage private events and view all public events.
  * **Admin**: Full access to all events, including other users’ private events.

* **Event Management**

  * Add, edit, and remove events with support for partial title matching.
  * Set events as public or private.
  * Event descriptions and priority filtering.
  * Recurring events with iCalendar RRULE support (e.g., weekly on Fridays).
  * Conflict detection and handling.

* **Command Interface**

  * Interactive commands: `login`, `add`, `view`, `edit`, `remove`, `undo`, `redo`, `export`, `import`, `settz`, `help`, `exit`.
  * Date/time filtering including ranges and specific timestamps.
  * Search and limit results.
  * Undo/redo for all modifying commands (except `view` and `export`).
  * Persistent user session across restarts (auto-login last user).

* **Timezone Management**

  * Set timezone offset to view events adjusted to different timezones.

* **Data Import/Export**

  * Import and export calendar data using `.ics` files with duplicate handling.

## Installation

Requires CMake and a C++ compiler (tested with g++ on Windows 10).

```bash
cd CalendarApp
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## Usage

Run the application:

```bash
./build/calendarApp   # On Linux/macOS
.\build\calendarApp.exe   # On Windows (PowerShell or Command Prompt)
.\build\Release\calendarApp.exe # On Multi-Config Generators (Visual Studio)
```

Example commands (entered interactively or piped from a script):

```
login Alice
add "Team Meeting" --date="2025-05-20 09:00-10:00" --public
view --all --public
undo
redo
export mycalendar
import mycalendar
exit
```

## Commands Overview

* `login <username> [--admin|--guest]`: Switch user or role.
* `add "Event Title" [--date="YYYY-MM-DD HH:MM-HH:MM"] [--public|--private] [--description="text"] [--priority=N] [--recur="RRULE"]`: Add event.
* `view [--all] [--date=DATE_OR_RANGE] [--public] [--private] [--search=term] [--limit=N] [--priority=N]`: View events.
* `edit "Title" [--date=DATE]`: Edit an existing event with interactive prompts.
* `remove "Title" [--date=DATE]`: Remove event(s) with interactive prompts.
* `undo`: Undo last action (multiple levels).
* `redo`: Redo last undone action.
* `export <filename>`: Export calendar to `.ics` file.
* `import <filename>`: Import events from `.ics` file.
* `settz <offset>`: Set timezone offset (e.g., 0 for UTC, 2 for UTC+2).
* `help`: Display help text with all commands.
* `exit`: Exit the application.

## Notes

* Guests cannot add or modify events.
* Undo/redo does not apply to `view` and `export` commands.
* The app auto-logs into the last active user on startup.
* Partial matching is case-insensitive for event titles in `edit` and `remove` commands.

## License

MIT License