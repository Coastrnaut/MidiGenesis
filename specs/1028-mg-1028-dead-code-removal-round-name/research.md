# Research: MG-1028

## R1 Capability names

- Decision: names in data-model.md (files, namespaces, registration identifiers). Each name says what the unit checks
  or provides, read from its header comment and its callers.
- Rationale: R8F09-AC04 asks for names by capability; the subcommand names stay (Clarification 1).
- Alternatives: keeping round names with a comment (rejected, AC04); renaming subcommands too (rejected: CTest,
  parity and historical evidence name them; F24 owns any alias).

## R2 Dead-code candidates

- Decision: candidates are (a) forwards that G6 left in `tools/repo_check`: `goldenutil::sha` (was
  `r284::sha`, one line over `mg::sha256Hex`), the private SHA-256 and CRC-32 forwards in `shot_util.cpp` and
  `ux_inventory.cpp`, `py::floatRepr` in `helpers/py_json.h` and the `floatRepr` forward in `ux_json.cpp` (both over
  `pyjson::repr`), `findRoot` in `helpers/paths.cpp` (over `mg::findRepoRoot`); (b) text helpers in the checker that
  duplicate `mg::text` (trim, split, join, lower, replaceAll, CRLF) where semantics are identical; (c) functions in the
  14 renamed files with no caller: `inline` header functions and non-static functions by name search (unused static
  and anonymous-namespace functions cannot exist: mg_apply_flags turns C4505/C5245 into errors under /WX). The exact list is fixed
  after the G6 merge and recorded in caller-map.tsv.
- Rationale: these became dead or duplicate because of MG-1023..1026, which is why they are predecessors.
- Alternatives: a new automatic dead-code tool (rejected: over scope; MG-1006 gives no dead-symbol list, and the
  caller map plus the build is a stronger proof for about ten items).

## R3 Caller search method

- Decision: per candidate, `git grep -n -w <name>` over the tracked tree with pathspecs `:!out` (static and external),
  the registered names from `mg_repo_check list` and `build/.../repo_check/registrations.txt` (dynamic), and
  `.github/workflows` plus docs for subcommand names (external). A forward is deleted only when all its callers move
  to the successor in the same commit and the successor's contract (G6 contracts) states identical results for those
  callers' inputs; otherwise it stays with the difference named.
- Rationale: R8F09-AC02 "delete only if no required caller or successor present; unresolved caller blocks".
- Alternatives: symbol tables from the linker map (kept as a cross-check only; header-only helpers do not appear).

## R4 New checks as CMake scripts

- Decision: two `cmake -P` drivers in `tests/governance/r8/` registered with `add_test` in
  `tests/repo_check/batches/r8-g7.cmake` (the group batch pattern of r8-g2). Each has a self-test mode with a planted
  case. They are judged by exit code (FATAL_ERROR on failure), so no test-honesty reason or pass pattern is needed.
  No parity record is added: the batch parity check covers only `mg_add_repo_check` registrations, and these tests
  register none (a `parity/r8-g7.json` would be an empty record).
- Rationale: CMake and C++ tooling rule; no new checker subcommand is needed for a name scan.
- Alternatives: a new `mg_repo_check round-names` subcommand (rejected: it would itself change the subcommand list
  the second check guards, and adds C++ for a glob).

## R5 Merge safety

- Decision: renames are pure `git mv` commits; content edits follow in later commits. Other open branches that edit
  these files (for example docs_check.cpp under F03/MG-1087) merge through Git rename detection; the namespace rename
  is one mechanical commit that can be re-run with the same substitution list after any merge.
- Rationale: Round 8 has many open branches; F09 note risk 3.

## R6 Census inputs

- Decision: `tests/governance/r8/loc-classes.tsv` uses folder prefixes for `tools/`, so the renames need no row
  change; `regex-purposes.tsv` has no rows for these files today; if a row for an old path exists at implement time
  it is updated to the new path in the same commit (S1 append rule; the reviewer column kept).
- Rationale: governance.r8_loc_census and r8_regex_census must stay green.
