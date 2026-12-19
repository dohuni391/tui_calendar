# tui_calendar

A terminal-based calendar application with multiple user roles, recurring events (iCalendar RRULE), conflict detection, timezone support, undo/redo and `.ics` import/export.

## Features

* **User roles and permissions**
  * **Guest**: can only view public events. Cannot add, edit or remove events.
  * **User**: manages their own events and can view everyone's public events.
  * **Admin**: full access to all events, including other users' private events.
* **Event management**
  * Add, edit and remove events. Titles are matched partially and case-insensitively.
  * Public or private events, descriptions and priorities (1–9).
  * Recurring events using iCalendar RRULE syntax (e.g. every Friday, the last Friday of each month).
  * Conflict detection when adding an event, with suggested free time slots.
* **Undo/redo** for every command that changes data. The history is kept across restarts.
* **Timezones**: view and enter times in any UTC offset. Events are stored in UTC, so changing the offset never alters the stored events. All-day events keep their date.
* **Persistence**: data is saved automatically, and the last logged-in user is logged back in on startup.
* **Import/export** of `.ics` files, with a prompt for duplicates.

## Building

Requires CMake 3.10+ and a C++20 compiler (GCC, Clang or MSVC). No other dependencies.

```bash
cd tui_calendar
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## Running

```bash
./build/tui_calendar               # Linux/macOS
.\build\tui_calendar.exe           # Windows
.\build\Release\tui_calendar.exe   # Multi-config generators (Visual Studio)
```

Commands are typed at the `>` prompt. You can also pipe a script into the program: it exits at the end of the input.

```bash
./build/tui_calendar < my_commands.txt
```

Data is stored in a `calendar_data/` folder in the **current working directory**, so run the program from the same folder each time.

## Quick example

```
login Alice
add "Team Meeting" --date="2025-05-20 09:00-10:00" --public --priority=1
add "Weekly Sync" --date="2025-05-02 10:00-11:00" --recur="FREQ=WEEKLY;BYDAY=FR"
view --date=2025-05-01:2025-05-31
undo
redo
export mycalendar
exit
```

`demo_instructions.txt` contains a longer walkthrough of all the features.

## Commands

| Command | Description |
|---|---|
| `login <username> [--admin \| --guest]` | Log in or switch user. A user keeps the role they were first created with. |
| `add "Title" [options]` | Add an event (options below). |
| `view [options]` | List events (options below). Without `--date` or `--all`, shows today. |
| `edit "Title" [--date=RANGE]` | Edit a matching event interactively: title, description, date range, priority or recurrence rule. |
| `remove "Title" [--date=RANGE]` | Remove matching events interactively: one of them, all of them, or none. |
| `undo` / `redo` | Undo or redo the last command that changed data (multiple levels). |
| `settz <offset>` | Set the timezone offset in hours, from `-12` to `14` (e.g. `0` for UTC, `2` for UTC+2). |
| `export <file>` | Export the visible events to `<file>.ics`. |
| `import <file>` | Import events from `<file>.ics`. Imported events belong to the current user. |
| `help` | Show all commands and their options. |
| `exit` / `quit` | Exit the application. |

### `add` options

| Option | Description |
|---|---|
| `--date=RANGE` | When the event takes place (see date formats below). Default: an all-day event today. A date without a time creates an all-day event. |
| `--description="text"` | A description. |
| `--public` | Make the event visible to all users. Events are private by default. |
| `--priority=N` | Priority from 1 (highest) to 9. 0 means no priority. |
| `--recur="RRULE"` | Recurrence rule (see below). |

### `view` options

| Option | Description |
|---|---|
| `--date=RANGE` | Show events that overlap this date or range. |
| `--all` | Show all events. A recurring event is listed once, with its rule. |
| `--public` / `--private` | Show only public or only private events. |
| `--search=term` | Show only events whose title or description contains the term. |
| `--priority=N` | Show only events with this priority. |
| `--limit=N` | Maximum number of events to show (default 15, `-1` for no limit). |

### Date formats

| Format | Example | Meaning |
|---|---|---|
| `YYYY-MM-DD` | `2025-05-20` | The whole day. |
| `YYYY-MM-DD HH:MM` | `2025-05-20 14:00` | That time (30 minutes by default). |
| `YYYY-MM-DD HH:MM-HH:MM` | `2025-05-20 14:00-16:00` | A time range on that day. If the end is earlier than the start, the range ends the next day. |
| `YYYY-MM-DD HH:MM-YYYY-MM-DD HH:MM` | `2025-05-20 22:00-2025-05-21 02:00` | An exact range. |
| `YYYY-MM-DD:YYYY-MM-DD` | `2025-05-01:2025-05-31` | A range of days. Both ends are included. |
| `HH:MM-HH:MM` | `09:00-10:00` | A time range today. |

Put values that contain spaces in quotes, e.g. `--date="2025-05-20 14:00-16:00"`. Dates are interpreted in the current timezone (`settz`).

### Recurrence rules

The rules follow the iCalendar RRULE syntax. Supported parts: `FREQ` (`DAILY`, `WEEKLY`, `MONTHLY`, `YEARLY`), `INTERVAL`, `COUNT`, `UNTIL`, `BYDAY`, `BYMONTHDAY` and `BYMONTH`.

```
FREQ=DAILY;COUNT=10                     every day, 10 times
FREQ=WEEKLY;BYDAY=MO,WE,FR              every Monday, Wednesday and Friday
FREQ=WEEKLY;INTERVAL=2                  every other week
FREQ=MONTHLY;BYMONTHDAY=15              the 15th of every month
FREQ=MONTHLY;BYDAY=4SU;COUNT=5          the 4th Sunday of the month, 5 times
FREQ=MONTHLY;BYDAY=-1FR                 the last Friday of every month
FREQ=YEARLY;BYMONTH=2;BYMONTHDAY=29     every 29 February
```

Occurrences never come before the event's start date. Without `COUNT` or `UNTIL`, a rule produces at most 1000 occurrences. `edit` and `remove` apply to the **whole series** of a recurring event.

## Notes

* When a new event overlaps an existing one, you can skip it, add it anyway, or move it to one of the suggested free slots.
* `view` and `export` don't change data, so they are not part of the undo history. Neither are commands that ended up changing nothing (skipped or denied).
* Data files are binary and stored in `calendar_data/`. If a file is damaged, the app prints a warning and starts anyway.

## License

MIT License
