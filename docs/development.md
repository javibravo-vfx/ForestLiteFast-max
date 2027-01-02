# Development

- `core/forest.hpp`: the scatter. Plain C++20.
- `max/panel.hpp`: the panel. Plain Qt.
- `max/plugin.cpp`: the 3ds Max object and its connection to the panel.
- `tests/maxstub`: a small stand-in for the Max SDK, only for logic tests.

Tests without 3ds Max (Linux, Qt 6):

    cmake -S . -B build && cmake --build build && ctest --test-dir build

GitHub Actions builds the real plugin with Autodesk's SDK on `main` and on branches ending in `-dev`.
