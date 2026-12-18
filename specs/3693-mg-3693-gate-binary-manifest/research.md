# Research: MG-3693

## R1. Where the compiler is named
- Decision: read `build/<family>/CMakeFiles/<cmake version>/CMakeCXXCompiler.cmake`, taking `set(CMAKE_CXX_COMPILER "...")`.
  When several version folders exist, use the last one sorted by name.
- Rationale: the cache entry is `CMAKE_CXX_COMPILER:UNINITIALIZED=cl` under the presets (a bare name, seen in slot-2's
  cache). The generated compiler file always holds the full path.
- Alternatives: `where cl` (depends on the shell environment, so it differs between gate and drop); the cache entry
  (not a path).

## R2. The banner
- Decision: when the compiler's file name is `cl` or `cl.exe`, run it with no arguments and take the first line of the
  combined output that contains `Version`. Otherwise run it with `--version` and take the first non-empty line. Use
  TIMEOUT 30. An empty result, a non-zero start or a missing file gives `unknown`.
- Rationale: cl prints `Microsoft (R) C/C++ Optimizing Compiler Version 19.51.36231 for x64` to stderr and exits
  non-zero without inputs. GCC and Clang print their version on the first line of `--version`.

## R3. Qt version
- Decision: `Qt6_DIR` from the cache; read `Qt6ConfigVersionImpl.cmake`, else `Qt6ConfigVersion.cmake`, in that
  folder, and take the first `set(PACKAGE_VERSION "x")`. Otherwise `unknown`.
- Rationale: Qt 6.11.1's `Qt6ConfigVersionImpl.cmake` line 10 holds `set(PACKAGE_VERSION "6.11.1")`.

## R4. Drop format
- Decision: the lines are `<sha256> *bin/<file>` (build-proto-fc13860d5, 150 lines). Only `.exe` and `.dll` entries
  are compared, by file name.
- Alternatives: comparing relative paths. Gate output and drop folders are laid out differently, so names are the
  stable key.

## R5. Passed manifest
- Decision: a manifest counts as passed when every `requested_steps` entry has a step with `exit_code` 0, and it has a
  `build` block whose `output_present` is true.
- Rationale: this is the same notion of "all steps passed" that the gate prints. A failed run's binaries were not
  tested.
