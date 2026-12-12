# R8F09 planning note: capability layout and beginner-readable C++

Status: static planning only (no MG ids, no bind). Branch `round8/plan-g2-f02` at e2e2415c6 (cut from
`round8/integ`). Numbers are from `git ls-files`/`git grep` at that revision; F05's census replaces them when it lands.

## 1. Scope from the plan

Plan handle R8F09 (master plan §6), phase 2A, entry F05 and F08. Owner/reviewer: architecture and subsystem owners.
Organize active source and tests by subsystem, remove round names, split by cohesion/coupling/churn/build impact,
delete dead code only after a static, dynamic and external caller audit. Small clear functions, comments that explain
musical intent. Mechanical parity, stable public ids, explicit migrations. Exit: independent beginner walkthrough,
before/after outputs, include/link graph, measured build change, compatibility tests, no line quota.

Acceptance cases: R8F09-AC01 mechanical move (MGL compile, project save/export, public command behavior unchanged),
AC02 dead-code proof (dynamic registration and external API searched; unresolved caller blocks), AC03 file cohesion
(split a large unit; review call flow, include graph, build timing; no cycles), AC04 round names (rename by capability,
historical ledger stays readable, old evidence paths in Git unchanged), AC05 beginner walkthrough (a reviewer who is
not the author traces a scoped generation error), AC06 external compatibility (.mgproj/MGL/CLI/MCP ids unchanged or
explicitly migrated). Old ids: 4A, 8B, 13B (§9), B01, B09..B13, L05, L06.

## 2. Current facts

- Product code: `src/` has 24 subsystem folders and `include/midigenesis/` 502 headers (44,665 lines). Largest
  folders: gui 279 files/49,455 lines, orchestration 105/39,795, analysis 78/29,445, cli 67/21,560 (59 flat
  `studio_*` files), generators 46/15,585, mgl 37/16,067, workspace 58/15,740, mcp 38/13,767.
- Tooling: `tools/repo_check` 132 files/63,411 lines, `tools/evidence` 153/49,448, `tools/ledger` 46/10,998.
  Tests: 1,318 C++ files/325,788 lines.
- One core library. `src/CMakeLists.txt:6-11` globs 16 modules (core, midi, theory, generators, ai, analysis,
  evolution, export, mgl, orchestration, workspace, pianoroll, timeline, arrange, shell, composer) into one static
  `mg_core` (`:46`). The module comment at `src/CMakeLists.txt:1-5` is stale (it omits `ai`). There are no per-
  subsystem targets, so there is no enforced dependency direction between, say, generators and orchestration.
  The Qt-free rule is enforced by a configure-time link check and `governance.qt_free_core` (CLAUDE.md).
- Round names in active paths: none in `src/` or `include/` file names. 14 in `tools/repo_check/checks/`
  (`r6_274_text.h` .. `r6_284_util.h`, `round3_*.cpp` .. `round6_migration.cpp`). Tests: 3,250 files under `tests/r6`,
  96 under `tests/r7`, 22 `tests/*.cmake` files named `round3_*`..`round5_*`/`r6_*`, targets `mg_r6_testkit`
  (`tests/r6/corpus/testkit.cmake:6`) and `r7_entry_cases` (`tests/r6/r7/entry_cases.cmake:5`), 196 CTest names
  `governance.r6_*`/`r7_*`. 46 symbol-level `r6`/`r7` hits in src/include.
- Comments: 17,879 comment lines in src/include; 6,473 lines carry an `MG-NNN` id; about 702 comment lines point at
  docs/ or specs/ paths. Many comments record history (which MG added what) rather than musical intent.
- Hotspot translation units (lines): `src/theory/fixtures_v1.cpp` 3,795; `tools/repo_check/checks/round6_migration.cpp`
  2,361; `src/workspace_qt/sqlite_store.cpp` 2,234; `src/gui/studio_shell.cpp` 2,138; `src/gui/mainwindow.cpp` 2,087;
  `tools/ledger/round.cpp` 1,758; `src/cli_ws/ws_cli.cpp` 1,713; `src/workspace/service.cpp` 1,436;
  `src/gui/panels.cpp` 1,378; `src/mgl/parser.cpp` 1,338.
- Bytes that must not change: workspace schema SQL files are sha256-pinned (`src/workspace/schema.cpp:39-47`) and
  their first comment lines name spec paths. Do not edit them, not even comments.
- Runtime docs reads exist in product headers (`include/midigenesis/theory/fixtures.h:46-50`,
  `include/midigenesis/analysis/metric_cards.h:20`, `analysis/corpus.h:26-27`, `src/analysis/corpus_attributes.cpp:18-20`,
  `src/analysis/corpus_holdout.cpp:20`). Those belong to F07 (canonical resources), not F09.

## 3. Proposed design

Work in mechanical, behavior-neutral steps, one subsystem per feature, each with its own parity proof.

1. Target graph first (B01, B13). Split `mg_core` into a few static libraries along the real include graph from F05,
   for example `mg_music` (core, midi, theory, timeline), `mg_generate` (generators, evolution, arrange, composer),
   `mg_analyze` (analysis), `mg_lang` (mgl), `mg_export`, `mg_ai` (ai, orchestration), `mg_workspace` (workspace,
   shell, pianoroll), with `mg_core` kept as an INTERFACE target that links them all, so callers do not change.
   Enforce the direction with `target_link_libraries` only (no new checker). Cycles found by F05 decide the exact cut;
   a cycle is broken by moving a header, not by adding an abstraction.
2. Round names (AC04, 8B). Rename `tools/repo_check/checks/r6_*`/`roundN_*` by capability, rename the two round-named
   test targets and the `tests/r6`, `tests/r7` folders by subsystem (for example `tests/evidence/entries/`,
   `tests/research/`). CTest names: keep old names as the stable public ids where gates, CI, the census or ledger
   evidence cite them; rename only names no record cites, with a name map in the feature evidence. Never change old
   evidence paths in Git.
3. Cohesion splits (AC03, B10). Only where F05/F06 show build or churn cost: start with `src/gui/studio_shell.cpp`,
   `src/gui/mainwindow.cpp`, `src/workspace/service.cpp`, `src/mgl/parser.cpp`. Generated or table-like files
   (`theory/fixtures_v1.cpp`) stay whole unless F07 moves the data out. Each split records the include graph and a
   same-host build time before and after (when the measurement host is released).
4. Dead code (AC02, 13B, L06). Candidate list from F05 (unreferenced symbols) plus dynamic registration (tool
   registry, MCP tools, CLI verbs, strategy registries) plus external surface (.mgproj, MGL, CLI, MCP). A candidate is
   deleted only with a caller map showing no required caller; anything unresolved stays.
5. Readability (AC05, L05). Rewrite history comments into short intent comments where a file is touched anyway; move
   MG-id history to the ledger, which already has it. Do not chase a comment or line quota. The walkthrough is the
   acceptance: a reviewer who did not write the code traces a scoped regeneration error through validation, lock check,
   candidate and commit, and writes the notes into the feature evidence.

## 4. File ownership

F09 owns, one subsystem at a time: `src/CMakeLists.txt` target definitions, file moves inside `src/<subsystem>` and
`include/midigenesis/<subsystem>`, `tests/r6` and `tests/r7` folder renames, `tools/repo_check/checks/r6_*` and
`round*` renames. Each F09 feature declares its subsystem; two F09 features never share a subsystem.
Not F09: docs-reading code (F07), shared JSON/path/hash/process helpers (F08), regex and redaction code (F10),
`tools/ledger/*` (F02 and the id chore), workspace schema SQL (frozen bytes), anything F14/F15 edit in
`src/generators/edit.cpp` (sequence after them or before them, never in parallel).

## 5. Predecessors

F05 census (include/link graph, fan-in, churn, dead-symbol list, dynamic reads), F08 shared utilities (so moves do not
copy duplicates), F06 timing baseline for measured build change. F27's CMake option/target split should land first or
be designed together: both edit `src/CMakeLists.txt` and the root `CMakeLists.txt`. Recommend F27 owns the
tools/tests option split and F09 owns the product target split.

## 6. Independent oracle and tests

- AC01/AC06: before/after goldens produced by the old binary on dev fixtures: MGL compile canonical plan and note
  events, project save bytes, SMF export bytes, CLI `--help`/exit codes, MCP tool list JSON. Compared with
  `cmake -E compare_files`; produced once before the move by a reviewer, not by the mover.
- Graph: configure must fail on a planted forbidden link (for example `mg_music` linking `mg_ai`).
- AC02: a planted unused wrapper that is reached only through dynamic registration must be kept by the audit.
- AC04: a name inventory diff (`git grep` of old names) must be empty in active paths and unchanged in ledger,
  evidence and docs history.
- Targeted tests per subsystem (cycle-time rule 2), plus the full gate only at integration.

## 7. Risks

- Renaming CTest names breaks the census rows (OD-R8-15), gate known-flaky lists and ledger check evidence. Keep names
  until F24 owns a mapped rename.
- Splitting `mg_core` changes link order and static-initialization of self-registering tables. Test that every
  registry count is unchanged after the split.
- Large folder moves conflict with every other branch. Do them in a quiet window, one subsystem per merge, right after
  a `round8/integ` update.
- Beginner readability is judged by people; record the reviewer and notes, no score.

## 8. Open questions (recommended defaults)

1. How many core libraries? Default: as few as the measured include graph supports cleanly (about 5-7); `mg_core`
   stays as the umbrella name for compatibility.
2. Keep old CTest names? Default: yes until F24 maps them; new names only for new tests.
3. Comment cleanup scope? Default: only in files a feature already touches; no repository-wide comment pass.
4. `tests/r6` rename timing? Default: after F24's test map, because 3,250 files move and every test path in evidence
   changes.
