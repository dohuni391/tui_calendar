# TUI Calendar

A terminal-based C++20 calendar with event management, recurrence rules, users, and `.ics` import/export.

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

Run:

```sh
./build/tui_calendar
```

## Architecture

- `include/calendar`, `src/calendar`: domain model and calendar operations
- `include/commands`, `src/commands`: command implementations and CLI dispatch
- `include/security`, `src/security`: users, permissions, and persistence helpers
- `tests`: automated unit tests

## License

MIT License
