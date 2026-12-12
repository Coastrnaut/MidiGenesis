# Build notes 2: 28 pending items that mention cleanup

Read on 2026-12-12 at main eb9109643 (its product code equals the code read at 826bc4f96) and at the branch
`integ/build-1000` dc32fb42c. Only code and records were read; nothing was built or run. The same list, one line per
item, is in `build-ready-2.tsv`.

Verdicts: **ready** (build it from the note), **on a branch** (written, not on main; do not write it again), **done**,
**blocked**, **needs a decision**. "Keep" means: must not change.

## Cleanup and tooling

### MG-3434: allocate stops writing manifests. On a branch, large; merge first
- Where: `chore/mg-ledger-batch-amend` 92b5e3dcc (slot 3). Main is unchanged: `cmdAllocate` in `tools/ledger/backlog.cpp`
  still writes the plan manifest through `extendBuildManifest`. The branch is not in `integ/build-1000`.
- Left to do: T017 (full test run) and the merge. Raise the backlog count and the list of moved ids to the last id on
  main: the item names MG-1287..3433, but main now holds ids up to MG-3458.
- Keep: the manifests of plans 4 to 6 and every recorded id, byte for byte.
- Check: a second `allocate` run changes no manifest; `mg_ledger validate` passes with ids above 3433; an old-format
  binary cannot write the new file (db4cb7b6b on main had to restore the format after that happened).
- Clashes: any branch that edits `.autonomy/ledger.json`, `ledger-append.json` or `tools/ledger/*.cpp`. Allocate no new
  ids until it is merged.

### MG-3455: stale-reference scan. On a branch
- Where: `chore/lane-d-cleanup` 33d9fc649, already in `integ/build-1000`. 15 stale references, comments and docs only.
- Left to do: merge to main. Nothing else to build.
- Clashes: the docs-move branch `feat/mg-1112-1122-docs-moves` touches the same kind of lines; scan again after it lands.

### MG-3457: delete the RP-187 commit map. On a branch; the item text is wrong
- The map was never tracked on main: `specs/rp-187-commit-repoint` FR-004 forbids committing it. So there is no file to
  delete. The branch (in `integ/build-1000`) holds the proof of absence in `evidence/search.md`.
- The only copy is outside the repository. Research no longer needs it; deleting that copy is engineering's choice.

### MG-2739: no Python or PowerShell outside the allowed places. On a branch
- Where: `feat/mg-1083-2739-python-retire`, in `integ/build-1000`: rule `[deleted-returned]` in
  `tools/repo_check/checks/no_python_tooling.cpp` with five planted cases. Compiled, not run (T004 open).
- Clashes: MG-1083 and MG-2738 edit the same check and the same branch.

### MG-2765: wording of MG-965's script-size rule. On a branch, one ledger step open
- Where: same branch, `tests/governance/r8/mg965_wording_note.cmake` (`backlog.r8_492.ac01`).
- Left to do, lead only: T002 `mg_ledger wording MG-965 --note ...` (the test fails until the note exists) and T004,
  the row in `tests/test-audit.tsv`.
- AC-2 of MG-2766 asks for the same thing as AC-1 here; one test covers both.

### MG-2766: input builders of the experiment checks. On a branch
- Where: same branch, `tests/governance/r8/input_builders.cmake` (`backlog.r8_493.ac01`); `ac02` uses MG-2765's driver.
- Left to do: T006 (run), after MG-2765's ledger note.

### MG-2769: core builds without warnings on GCC and Clang, same notes on all platforms. Being built, large
- Where: `feat/mg-3448-2769-search-warnings`. Spec, plan and tasks are written; all 13 tasks are still open.
- Files: `CMakeLists.txt`, `src/CMakeLists.txt`, `cmake/MidiGenesisCompilerFlags.cmake`, `CMakePresets.json`, the 8
  warning sites in `src/analysis/listening/listening_draw.cpp`, `src/export/package.cpp`, `src/export/production_midi.cpp`,
  `src/workspace/utc_time.cpp`, `src/generators/rhythm_grammar.cpp`, `src/orchestration/contextual_actions.cpp`, plus new
  checks under `tests/core_standalone/` and the three CI workflows.
- Keep: Windows output bytes and every golden note file. A sort change that alters notes is a defect, not a fix.
- Limit: T012 and T013 read CI builds on three platforms, so it cannot be finished inside a stretch without CI. Build
  T001 to T011 and leave those two open.
