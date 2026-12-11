# Chrono Disk Map

A program for Linux that shows where the space on a disk goes.

Under development: nothing works yet.

## Build

Needs CMake and Qt 6 (Widgets, Test).

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

## Licence

GNU Affero General Public License version 3: see `LICENSE`.
