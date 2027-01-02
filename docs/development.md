# Development

- `core/forest.hpp`: the scatter. Plain C++20.
- `max/panel.hpp`: the panel. Plain Qt.
- `core/filters.hpp`, `core/paint.hpp`, `core/plants.hpp`: areas and patches, hand painting, ready plants.
- The core knows nothing about plants as such: it glues oriented instances to a surface, so other tools can use it.
- `max/plugin.cpp`: the 3ds Max object and its connection to the panel.
- `tests/maxstub`: a small stand-in for the Max SDK, only for logic tests.

Tests without 3ds Max (Linux, Qt 6):

    cmake -S . -B build && cmake --build build && ctest --test-dir build

GitHub Actions builds the real plugin with Autodesk's SDK on `main` and on branches ending in `-dev`.
A push to `main` with a new version in `CMakeLists.txt` publishes a release, which Studio Installer picks up.
