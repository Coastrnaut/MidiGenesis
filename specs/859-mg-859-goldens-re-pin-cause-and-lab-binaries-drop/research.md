# Research: Goldens, re-pin cause and lab binaries drop

## R1 Where programs are started
- Decision: CMake front ends (`cmake -P cmake/goldens_update.cmake`, `cmake/repin_cause.cmake`,
  `cmake/lab_bin_drop.cmake`) run git, the MCP stdio script, `mg_core_tests`, windeployqt and the captured commands
  with `execute_process` (TIMEOUT, OUTPUT_FILE); `mg_repo_check` subcommands make every decision from the saved output.
- Rationale: owner portable rule (scripts-consolidation-plan.md): running programs and timeouts go through CMake;
  repo_check.h promises "no process start"; matches mg_add_repo_tool_check (MG-845) and the r6-278 merge driver.
- Alternatives: the C runtime popen helper of mg_ledger (tools/ledger/process.cpp) - rejected: no timeouts (the
  lab drop captures need one), breaks the repo_check rule, and the plan names CMake for program starts.

## R2 Changed-line count
- Decision: reimplement CPython's `SequenceMatcher` matching-block recursion (no junk, autojunk=False) and count
  max(gap_a, gap_b) for each gap between merged matching blocks, which equals the sum over non-equal opcodes.
- Rationale: the report's `changed_lines` and the structural test counts must match the Python numbers exactly.

## R3 Git data for repin-cause
- Decision: one `git show --unified=0 --no-renames` patch per commit, split by its `diff --git a/P b/P` headers;
  for a modified (M) path that section equals `git show sha -- P`.
- Rationale: one git call per commit instead of one per path; same removed/added lines (lines starting `---`/`+++`
  skipped as before).

## R4 JSON layout
- Decision: report via `py::dumps(indent 2)` in insertion order; lab manifest via a recursive key sort then
  `py::dumps(indent 1)`; planted server via a compact sorted dump (separators "," ":"); pins manifest via
  `py::dumps(indent 2)` of the order-kept document.
- Rationale: byte-identical files with the Python `json.dumps` calls they replace.

## R5 File timestamps in drivers
- Decision: drivers order file writes with a 1-2 s `cmake -E sleep` and `file(TOUCH)` instead of setting arbitrary
  times; git commit dates come from `GIT_COMMITTER_DATE`.
- Rationale: CMake cannot set an arbitrary mtime; the stale/fresh decisions only need a strict order.
