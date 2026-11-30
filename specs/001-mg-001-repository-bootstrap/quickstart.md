# Quickstart validation: MG-001

Prerequisites: Windows 11 x64, Visual Studio 2026 with Desktop C++, CMake ≥ 3.25, Qt ≥ 6.5 msvc20xx_64.

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release
```
Expected: 0 errors/warnings, 100% tests pass (≥ 4 tests incl. `studio.startup`, `cli.version`).

Boundary check:
```powershell
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug
ctest --preset windows-msvc-core-debug
```
Expected: 3 tests pass; `build/windows-msvc-core/CMakeCache.txt` contains no `Qt6` entries.
