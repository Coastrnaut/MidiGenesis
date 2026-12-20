# Data model: Package check refuses test-only libraries (MG-2096)

## Problem line (added)

`test-only library shipped: <package-relative path>` (one per matching file, in the check's path order).

## Planted cases (added)

| Case | Plant | Exit | Expected line |
|---|---|---|---|
| qt test library | complete package + `bin/Qt6Test.dll` | 1 | `test-only library shipped: bin/Qt6Test.dll` |
| debug qt test library | complete package + `bin/qt6testd.dll` | 1 | `test-only library shipped: bin/qt6testd.dll` |
| gtest library | complete package + `bin/gtest.dll` | 1 | `test-only library shipped: bin/gtest.dll` |
| nested plugin folder | complete package + `plugins/x/Qt6Test.dll` | 1 | `test-only library shipped: plugins/x/Qt6Test.dll` |
| two libraries | complete package + `bin/gtest.dll` + `bin/gmock.dll` | 1 | one line for each |
| look-alike name | complete package + `bin/latest.dll` | 0 | (no test-only line) |
