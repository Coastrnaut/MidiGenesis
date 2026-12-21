# Research: Build guide commands checked for existence (MG-3784)

## R1. Check, never run

- Decision: read the guide and the CMake files; start no process.
- Rationale: running the guide's commands builds the product (minutes to an hour) and needs the compiler, Qt and Ninja;
  the ledger's lead decision is existence only.
- Alternatives considered: `cmake --list-presets` (starts a process and needs the configured toolchain environment);
  running the configure step (builds files, slow).

## R2. Preset kinds from CMakePresets.json

- Decision: read `configurePresets`, `buildPresets`, `testPresets`, `packagePresets` and `workflowPresets` names; the
  command decides the kind (`cmake --preset` configure, `cmake --build --preset` build, `ctest --preset` test,
  `cpack --preset` package, `cmake --workflow --preset` workflow).
- Rationale: a build preset given to `cmake --preset` fails just like an unknown one.
- Alternatives considered: one flat name list (would miss the kind mix-up).

## R3. Targets

- Decision: a target exists when some `CMakeLists.txt` or `*.cmake` file of the repository has
  `add_executable(NAME`, `add_library(NAME` or `add_custom_target(NAME`; CMake's own targets (`all`, `install`,
  `clean`, `test`, `package`) count as existing.
- Rationale: a text scan is fast and needs no configure; targets with generated names are not documented in the guide.

## R4. Script options

- Decision: `-P FILE` must exist relative to the repository root; each `-DNAME=` given with it must appear as a whole
  word in the script or a file it includes through `${CMAKE_CURRENT_LIST_DIR}`. Without `-P`, `-DNAME=` must appear as a
  whole word in some CMake file of the project or in `CMakePresets.json`.
- Rationale: every documented script reads its variables by name (checked: gate, campaign, lab_bin_drop,
  check_package); a misspelt name appears nowhere.

## R5. Host tags

- Decision: `host=` in the fence info string (the same form as the MG-1856 docs.check tags), names from windows, linux,
  macos. PowerShell blocks name windows; the shell block with the `linux-gcc` presets names linux.
- Rationale: one tag form across the guides.

## R6. Lines and comments

- Decision: a build command starts at the first word `cmake`, `ctest` or `cpack` (after `NAME=value` environment words)
  of a line, or after `#` when a comment offers another command (`# or: cmake --preset ...`). Other lines of the block
  are not commands. Build-folder paths (`--install DIR`, `cpack --config FILE`) are not checked.
