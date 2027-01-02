# Quickstart: MG-2959

From a built tree: `ctest --preset agent-ninja-release -R "^(build\.qt_free_core_guard|governance\.qt_free_core(_selftest)?)$"`

Expected: 3 tests, all passed. With `-V` the first one prints the chain that each of the 8 refused cases was refused for.
