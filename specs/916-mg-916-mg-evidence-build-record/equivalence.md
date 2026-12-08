# Equivalence log: `mg_evidence build check|freeze --check-only` and the cli.md generator target (MG-916)

Research equivalence-checklist section 1 (D/S/P inputs only). The Python these commands replace,
scripts/experiments/evidence.py build-check, the precondition part of build-freeze (`--check-only`) and
render_cli_reference, is unchanged in this branch. The oracle is evidence.py itself:
tests/evidence/build_record/build_record.cmake runs `python -I scripts/experiments/evidence.py build-check <which>
--root <copy>` and `build-freeze <args> --root <copy>` on the same planted copy as `mg_evidence build ...` (every
check is read-only). `-DMODE=live -DUPDATE=ON` pinned the records into tests/evidence/build_record/expected/
(40 files: 38 evidence.py records and the two mg_evidence-only usage records). evidence.r7_build_record compares against those pins without Python;
governance.r7_build_record_parity runs evidence.py live whenever Python is found.

A record is the exit code, stdout and stderr with CRLF turned into LF. Commit ids are written as `<label>` (full) and
`<label:12>` (the 12-digit prefix evidence.py prints), the label being the planted commit's message (A, B, C, D, E,
S), so the records do not depend on object ids.

## Inputs by class

| class | inputs | used for |
|---|---|---|
| S | a base repository planted below the test's work folder: commit A (src/main.cpp, CMakeLists.txt, tests/CMakeLists.txt, docs/readme.md), commit B (.autonomy/ledger.json with MG-001 pass at A, MG-002 not_applicable, MG-003 pass at A and MG-769 naming MG-001 and MG-002; evidence-build-preconditions.json naming MG-003; parser-inputs.json with the key fix merged at A and the tempo fix excluded), commit C (evidence-build.json for source commit B, from tests/evidence/build_record/plant/record.json: three configurations, repository-relative folders, the holdout hash-file path named only) | every case |
| P | edits of base copies: record removed, not JSON, `{}`, a list, mixed field faults, unknown source commit, a docs-only commit after the freeze, commits changing src/, CMakeLists.txt, cmake/, CMakePresets.json, include/ and tools/sub/CMakeLists.txt (and tests/, docs/, srcx/ which are not build inputs), ledger edits (open predecessor, revision not in the history, no MG-769 entry, ledger removed), record checked-list edit, absolute paths (a drive path and a leading-slash path), /fp:fast split, Qt flag 0, a second compiler, folders outside the bin root, parser decisions excluded and pending, an empty local bin root for the runner check | build check (26) |
| P | committed edits for the freeze verdict: main and HEAD~1, a side-branch commit, an open predecessor plus an unknown revision, a revision on a side branch, preconditions removed, parser inputs pending plus an unknown merge commit, parser inputs removed, ledger removed, ledger not JSON, an unknown --commit, --check-only with --rebuild | build freeze (12) |
| P | build freeze without --check-only and with --rehearse: mg_evidence only (evidence.py would start a build), pinned from mg_evidence | usage (2) |
| D | the in-process studio catalog (`catalogJson` for midigenesis_ws and the field names of the `studio --help --json` envelope) against `evidence.py cli-reference write --program midigenesis_ws` into a scratch root | cli.md bytes (live, with the built midigenesis_ws) |

None of these is out/r6-holdout, its backup, a registered entry run or the freeze itself; no hash file under
tests/fixtures/r6/holdout/ is read or written (the record names the path only); no provider is called.

## Verdicts

| case group | result |
|---|---|
| build check record: pre_freeze, not JSON (exit 5), `{}`, a list, mixed field faults, history_missing, ok after a docs-only commit, build inputs after the freeze (six paths over two commits; tests/, docs/ and srcx/ ignored) | equal (8/8) |
| build check after-products: pre_freeze, ok, predecessor_open (open state; revision not in the history), checked_list_differs, ledger missing (exit 3), no MG-769 entry (exit 5), history_missing | equal (8/8) |
| build check configurations: pre_freeze, ok, absolute_path_in_record, fp_split_wrong, qt_split_wrong, compiler_differs, built_outside_bin_root, parser_inputs_undecided (two forms), runner_check_failed (empty local bin root) | equal (10/10) |
| build freeze --check-only: preconditions_ok (main, HEAD~1), refused_commit_not_on_main, refused_preconditions (open plus unknown revision; not an ancestor; preconditions removed), refused_parser_inputs (pending plus unknown merge commit; file removed), ledger removed (exit 3), ledger not JSON (exit 5), unknown --commit (exit 2), --check-only with --rebuild (exit 2) | equal (12/12) |
| build freeze without --check-only, with --rehearse | exit 2 naming evidence.py (mg_evidence only, 2/2) |
| cli.md: generator --write, fresh check OK, edited file reported stale | passed (3/3) |
| cli.md bytes: generator output against `evidence.py cli-reference write --program midigenesis_ws` | equal (live, 1/1) |

Live run 2026-12-07 (Python 3.12.10): `r7_build_record_parity: OK (44 cases, mode live)`; pinned: `r7_build_record: OK
(43 cases, mode pinned)` (the byte comparison needs Python and midigenesis_ws).

## Known differences

- Configuration order in the fp and Qt problem lists and the field order of absolute-path findings follow key order
  (mg::Json maps); evidence.py follows the record's insertion order. Records are written with sort_keys (freeze_record
  through dumps), so the order is the same; the planted record is key-sorted.
- `git log --format=%H --name-only` became `git log --pretty=oneline --no-abbrev-commit --no-decorate --name-only`:
  the process helper refuses a literal '%'. A line that starts with 40 hex digits followed by a space starts a commit.
- Regular-expression classes are ASCII (ABS and SLASH_PATH): a non-ASCII letter directly before a drive letter is a
  word character for Python's `\b` but not here.
- Inputs evidence.py answers with a traceback (a checked row without an id, a non-dict parser entry under
  prompt_key_parser_fix in the record) are answered with a verdict here; no committed record has them.
- `build freeze` without `--check-only` (and `--rebuild`, `--rehearse`) exits 2 naming evidence.py as the owner of the
  build path (research D1); evidence.py builds there.
- The cli.md renderer is declared in src/cli/studio_catalog.h beside catalogMarkdown (the task list said studio_core.h),
  and the generator check is registered as governance.r6_studio_cli_reference.

## Path-map row proposals

| old path | new command | commit | tests |
|---|---|---|---|
| scripts/experiments/evidence.py build-check record\|after-products\|configurations | `mg_evidence build check ...` | (this branch) | evidence.r7_build_record, governance.r7_build_record_parity |
| evidence.py build-freeze --check-only | `mg_evidence build freeze --check-only` | (this branch) | evidence.r7_build_record, governance.r7_build_record_parity |
| evidence.py cli-reference write | `mg_core_tests r6_studio_catalog_check cli_reference <cli.md> --write` (goldens catalogs class) | (this branch) | governance.r6_studio_cli_reference, evidence.r7_build_record |
