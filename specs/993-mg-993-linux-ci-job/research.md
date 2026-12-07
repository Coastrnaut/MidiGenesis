# Research: MG-993

## R1 Runner and Qt
- Decision: `ubuntu-latest` (GitHub-hosted); Qt 6.8.3 `linux_gcc_64` through jurplel/install-qt-action@v4 with cache,
  modules qtmultimedia (same action and version as windows-ci).
- Rationale: the project needs Qt 6.5+ (cmake/MidiGenesisQt.cmake); the Ubuntu 24.04 archive ships 6.4; one Qt
  version on both platforms keeps results comparable.
- Alternatives: apt Qt (too old); building Qt (too slow).

## R2 Runtime packages
- Decision: apt in the job: ninja-build plus the Qt runtime libraries for offscreen tests (libgl1, libegl1,
  libxkbcommon0, libxkbcommon-x11-0, libfontconfig1, libfreetype6, libdbus-1-3, libglib2.0-0, libxcb-cursor0,
  libpulse0). GCC and CMake come preinstalled on the runner image (no version pin, owner rule: no compiler pin).
- Rationale: offscreen Qt still loads fontconfig/freetype and GL; Qt Multimedia loads PulseAudio when present.

## R3 Compiler cache
- Decision: `command -v sccache` in a step; when found pass `-DMIDIGENESIS_SCCACHE=ON` (the opt-in that needs a
  Ninja generator; linux-gcc is Ninja Multi-Config); otherwise log "no compiler cache".
- Rationale: plan text "sccache only if already installed"; nothing is downloaded.

## R4 Skip report without Python
- Decision: print `build/linux-gcc/windows_only/registry.tsv` (name, reason, present) and `ctest -N -L windows_only`.
- Rationale: tooling rule (no new Python); the registry file is the MG-992 source of the reasons.

## R5 Guard scope and patterns
- Decision: Linux workflows (a `runs-on:` containing ubuntu or linux, or a file name starting with linux), the whole
  CMakePresets.json and files under tests/r7/linux*. Case-insensitive substrings: `r6-holdout`, `holdout-backup`,
  `tests/fixtures/r6/holdout`, `prompts/holdout.json`, `--bin-root`, `--mode registered`, `midigenesis-out`.
- Rationale: these name the sealed evaluation set, its fixtures and prompts, a registered-mode entry run
  (run_experiment.py/evidence.py use registered mode exactly when a bin root is given) and the private results repo.
- The current tree has no match (checked with grep on 2026-12-07).

## R6 Runbook check
- Decision: required phrases (case-insensitive) plus a resolving relative link to reproduction-rules.md; all links on
  the page resolve.

## R7 YAML validation
- Decision: no YAML parser is available on the host (no PyYAML, no actionlint, nothing may be installed); the
  workflow is kept in the same block style as windows-ci, checked for tabs and indentation by review, and its first run
  on main is the proof (lead).
