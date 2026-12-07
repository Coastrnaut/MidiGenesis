# Research: MG-983 Linux presets

- **Generator** — Decision: Ninja Multi-Config with `CMAKE_CONFIGURATION_TYPES=Debug;Release`. Rationale: the L2 gate
  builds `<family>-debug` and `<family>-release` from one configure preset `<family>`; Windows does the same with
  `windows-msvc-ninja`. Alternative: single-config Ninja with separate Debug/Release configure presets (rejected:
  breaks the gate's step list and doubles configure presets).
- **Compiler naming** — Decision: `CMAKE_C_COMPILER`/`CMAKE_CXX_COMPILER` = `gcc`/`g++` and `clang`/`clang++`.
  Rationale: owner rule "no compiler pin"; distributions point the plain names at their default version.
- **Host condition** — Decision: `condition: hostSystemName equals Linux` on a hidden base preset, inherited by every
  Linux configure preset; build/test presets inherit visibility through their configure preset. Rationale:
  `cmake --list-presets` on Windows keeps its current list.
- **Qt discovery** — Decision: no preset variable. `cmake/MidiGenesisQt.cmake` tries the default search (system Qt
  under /usr), then `QTDIR` / `MIDIGENESIS_QT_DIR`. Alternative: `CMAKE_PREFIX_PATH: $env{...}` (rejected: an empty
  variable would replace a developer's own prefix).
- **Warnings as errors** — Decision: OFF in the Linux base preset until MG-993 records a clean Linux CI build
  (reversible lead decision). Rationale: GCC/Clang warnings are unverified on this host; a fatal unseen warning would
  block the first Linux configure-build without telling anything new.
- **fp contraction** — Decision: `-ffp-contract=off` in `mg_apply_flags` (all targets). Rationale: GCC defaults to
  `-ffp-contract=fast` for non-ISO modes and may fuse on FMA-capable targets; Clang defaults to `on` (fuses within
  expressions). Tests and tools computing expected floating values must round like mg_core.
- **Forbidden flags** — `-ffast-math`, `-Ofast`, `-funsafe-math-optimizations`, `-march=native`, `-mtune=native`,
  `/fp:fast`. `-fno-fast-math` is allowed (matched as a separate token). The experiment arm fp-fast-probe passes
  `CXXFLAGS=/fp:fast` on the command line from scripts/experiments and is out of scan scope by design.
- **Windows identity** — the preset diff is append-only; checked at merge with `git diff` (spec Clarifications).
