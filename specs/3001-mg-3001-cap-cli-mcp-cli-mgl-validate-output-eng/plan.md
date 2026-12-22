# Implementation Plan: One error per duplicate definition in `mgl validate --lint` (MG-3001)

**Branch**: `feat/spec-ahead-8` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Extend MG-1723's "each problem once" pairing in the `mgl validate --lint` text printer with the duplicate-name codes,
print rules skipped for one reason on one line, and spell the harmony kind word right in `mgl.sem.duplicate_name`. A
CMake script test checks a five-duplicate plan and rejects two planted outputs. No change to JSON, MCP, studio
reports, exit codes or repair-turn templates.

## Technical Context

- C++20; the printer is in the CLI (links Qt-free core); the message fix is in mg_core (src/mgl). No Qt in mg_core.
- Test: a CMake `-P` script driving the built `midigenesis` executable, like tests/cli/mgl_lint_summary_mg1723.cmake.
- Offline; no provider; fixtures are hand-written MGL.

## Real code read

- src/cli/mgl_cli.cpp:347-349: `lintText` is true for `--lint` without `--json`; then `printDiagnostics` is skipped.
  :372-378 the `--lint --json` branch (unchanged). :379-411 the MG-1723 text printer:
  - :382-384 `kPairs` maps `mgl.compile.no_effect`, `mgl.compile.theme_loop`, `mgl.compile.engine_failed` to lint rules.
  - :392-403 a validation diagnostic is skipped when its code is in `kPairs`, its location is known and a lint finding of
    the paired rule has the same line; otherwise it goes to `std::cerr` and is tallied.
  - :404-407 lint findings to `std::cout`, tallied; :409 one `skipped <rule>: <why>` line per `lint.rulesSkipped`
    entry; :411 the summary `lint <file> errors=E warnings=W notes=N`.
  - :413-414 exit codes come from `r.diagnostics` and `lint.ok()`, not from what was printed.
- src/mgl/semantic.cpp:240-250 `table(items, kind, out)`: the message is
  `"duplicate " + kind.substr(0, size - 1) + " name '<n>'"` with kind `sections|harmonies|themes|tracks|phrases`
  (:253-257), so "harmonies" gives "harmonie". Location `items[i].loc` (the name token), path `idx(kind,i)/name`.
- src/mgl/motif.cpp:160-163 `mgl.motif.duplicate_name` "phrase '<n>' has the same name as a theme" at
  `d_.phrases[j].loc`.
- src/mgl/lint.cpp:186-205 `duplicates(...)` adds `lint.names.duplicate` at `it.loc` with the rename fix; :211-216
  `checkNames` covers sections, harmonies, themes and phrases (one shared namespace) and tracks. Same item, so the same
  line as the validation error (observed: validation at 6:9, lint at 6:1).
- src/mgl/fixits.cpp:276 `fixDuplicateName` reads the first quoted name of the message, which stays first after FR-004.
- src/mgl/repair_turn.cpp:99-105 uses the code and line only.
- src/orchestration/llm_song_plan.cpp:278-279 writes its own `skipped <rule>: <why>` lines into repair content; not
  touched (FR-005).
- tests/cli/mgl_lint_summary_mg1723.cmake: counts `: error [a-z]` lines of both streams against the one summary line;
  registered at tests/mgl/CMakeLists.txt:668-680 as `backlog.cap_0264.ac01_lint_summary_counts_match` (MODE=summary).
- Observed behaviour (read-only build drop of main, 2026-12-22): three duplicates and two unknown instruments gave 8
  error lines and `errors=8`, and five `skipped ...: the plan has validation errors (fix them first)` lines.

## Design

1. **Pairs** (FR-001, FR-002): add `{"mgl.sem.duplicate_name", "lint.names.duplicate"}` and
   `{"mgl.motif.duplicate_name", "lint.names.duplicate"}` to `kPairs`. The existing same-line rule then prints only the
   lint line and tallies it once. No other code path changes; a duplicate whose lint finding is absent keeps its
   validation line.
2. **Grouped skipped lines** (FR-003): replace the :409 loop by grouping `lint.rulesSkipped` by reason in the order each
   reason first appears; one rule → `<file>: skipped <rule>: <reason>` (today's form); two or more →
   `<file>: skipped N rules: <r1>, <r2>, ...: <reason>`. Same stream (`std::cout`).
3. **Kind word** (FR-004): in `table()` pass the singular kind (`"section"`, `"harmony"`, `"theme"`, `"track"`,
   `"phrase"`) next to the plural used for the path, and build the message from the singular. Paths stay as they are.
4. Untouched: `--json`, `--lint --json` (:372-378), plain text (`printDiagnostics`), MCP `mgl_validate`, studio JSON
   (src/cli/studio/studio_plan.cpp), exit codes (:413-414), llm_song_plan.cpp.

## Tests

- New `cli.mgl_validate_duplicates_once` (tests/cli/mgl_validate_duplicates_mg3001.cmake, MODE=run) over
  tests/fixtures/mgl/mg3001/five_duplicates.mgl: one duplicate of each kind and no other error.
- New `cli.mgl_validate_duplicates_planted` (MODE=planted): the same checker on two planted outputs must reject both.
- Rerun unchanged: `backlog.cap_0264.ac01_lint_summary_counts_match`, `core.r6_mgl_diag_registry`,
  `core.r6_mgl_diag_quality`, `core.r6_mgl_fixits`, `core.r6_mgl_fixits_no_new_errors`, `unit.r6_mcp_validate_matches_cli`.

## Constitution Check

- I: C++/CMake only. Pass. II: mg_core stays Qt-free; offline. Pass. III, IV: no engine or MIDI change. Pass.
- V: two tests, two planted faults. Pass. VI: no metric row, no CHART change, no quality claim. Pass.
- VII: hand-written fixtures. Pass. MGL: no grammar change, no prompt template change.

## Project Structure

```text
src/cli/mgl_cli.cpp                          # kPairs + grouped skipped lines
src/mgl/semantic.cpp                         # singular kind word
tests/cli/mgl_validate_duplicates_mg3001.cmake   # new
tests/fixtures/mgl/mg3001/five_duplicates.mgl    # new
tests/fixtures/mgl/mg3001/planted_double.txt     # new
tests/fixtures/mgl/mg3001/planted_skipped.txt    # new
tests/mgl/CMakeLists.txt                     # registration after the MG-1723 block
```

## Complexity Tracking

None. About 2 h; no split.
