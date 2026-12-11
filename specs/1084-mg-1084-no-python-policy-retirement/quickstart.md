# Quickstart: check MG-1084

1. Through the test token: `ctest -R "^governance\.r8_no_python"`; both tests pass.
2. `git ls-files "*.py" "*.pyw"` (holdout pruned) lists only `.specify/`, `tools/daw/ableton/` and the historical
   rows of `python_exceptions.tsv`.
3. A text search of CMakeLists.txt, `cmake/`, `tests/` CMake files and `.github/workflows/` finds no
   `find_package(Python3`, `Python3_EXECUTABLE`, `PYTHONDONTWRITEBYTECODE=1` setter or setup-python step.
4. With Python removed from PATH: configure, build and `ctest --preset windows-msvc-release` pass (gate run).
5. `python_retirement.tsv` has one row per removed line with reason and keeping test.
