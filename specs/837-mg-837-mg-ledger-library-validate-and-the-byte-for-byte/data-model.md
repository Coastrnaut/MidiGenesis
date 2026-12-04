# Data model: mg_ledger (MG-837)

## JSON value (tools/ledger/json.h)

| Kind | Stored as | Written as (Python `json.dumps`) |
|---|---|---|
| null / bool | flag | `null`, `true`, `false` |
| int | decimal text (arbitrary size; `-0` becomes `0`) | the text |
| float | double | Python `repr` (`1.0`, `1e-05`, `1e+16`, `NaN`, `Infinity`, `-Infinity`) |
| string | UTF-8 bytes (lone surrogates kept as 3-byte sequences) | `"..."` with `\"`, `\\`, `\n`, `\r`, `\t`, `\b`, `\f`, other < 0x20 and all non-ASCII as `\uXXXX` (lowercase hex; pairs above U+FFFF) |
| array | vector | `[]` or `[` newline, items at indent+2 separated by `,` newline, `]` |
| object | ordered vector of (key, value); duplicate key: value replaced at the first position | `{}` or `{` newline, `"key": value` items, `}` |

## Ledger document

Loaded from `MG_LEDGER_PATH` (relative to the working directory) or `<root>/.autonomy/ledger.json`; line ending
form (LF or CRLF) recorded at load and reused on save.

## Planted case (tests/ledger_cpp/cases/validate/NN-name.cmake)

Variables available to the case: `doc` (ledger text, edited in place), `CASE_DIR` (private scratch folder), `REPO`,
`HEAD` (full revision), `PYTHON`. The case may set `CASE_ENV` (extra `NAME=value` environment for both tools) and sets `EXPECT` (a substring the stdout must contain; empty for internal
errors) and `EXPECT_EXIT` (0 or 1).

| # | Case | Planted defect (based on) | Expected text |
|---|---|---|---|
| 00 | real | none | `ledger valid` |
| 01 | blocked-no-blocker | MG-004 `blocked`, blocker null (test_ledger) | `requires blocker` |
| 02 | skipped-dependency | MG-001 pending, MG-002 pass (test_ledger) | `skipped dependency` |
| 03 | fake-pass | MG-002 checks `[]` | `fake pass` |
| 04 | mock-only | MG-002 one check of kind `mock` | `mock-only` |
| 05 | failed-check | MG-002 check exit_code 1 | `exit_code 1` |
| 06 | missing-log | MG-002 check log `.autonomy/evidence/nope.log` | `missing evidence` |
| 07 | tampered-hash | MG-002 check log_sha256 zeros | `hash mismatch` |
| 08 | unknown-source | MG-137 source_revision `1234...5678` | `does not exist` |
| 09 | real-validation-mock | MG-063 real_validation pass with `mock` evidence | `real_validation pass requires` |
| 10 | missing-id | second-to-last record removed | `feature IDs must be exactly` |
| 11 | plan-predecessors | MG-302 predecessors `["MG-300"]` | `differ from plan` |
| 12 | invalid-state | MG-005 state `done` | `invalid state done` |
| 13 | invalid-real-state | MG-005 real_validation state `maybe` | `invalid real_validation state` |
| 14 | invalid-current | current `MG-999` | `current feature invalid` |
| 15 | check-not-in-manifest | MG-144 check run_id `invented-run` (test_round2_audit 01) | `not found in any recorded manifest` |
| 16 | manifest-revision | private manifest copy with source_revision HEAD~1 (02) | `source_revision differs` |
| 17 | dirty-manifest | private manifest copy worktree_dirty true (03) | `dirty worktree` |
| 18 | missing-manifest | evidence `<scratch>/nope.json` (04) | `missing` |
| 19 | unreadable-manifest | evidence file `{not json` | `unreadable` |
| 20 | missing-plan | spec copy without plan.md (06) | `lacks plan.md` |
| 21 | unchecked-task | spec copy, tasks.md + `- [ ] T999` (07) | `unchecked item in tasks.md` |
| 22 | unchecked-checklist | spec copy, checklist + `- [ ] CHK999` (08) | `unchecked item in` |
| 23 | open-clarification | spec copy, spec.md + `[NEEDS CLARIFICATION: ...]` (09) | `NEEDS CLARIFICATION` |
| 24 | unknown-predecessor | MG-144 predecessors `["MG-999"]` (10) | `predecessor MG-999 unknown` |
| 25 | later-predecessor | MG-144 predecessors `["MG-145"]` (11) | `not earlier` |
| 26 | differing-predecessor | MG-144 predecessors `["MG-140"]` (12) | `differ from plan` |
| 27 | blocked-real-no-note | MG-181 real_validation blocked, note null (13) | `owner action` |
| 28 | stale-no-note | MG-144 source_revision = parent of the commit that added its spec.md (05) | `stale evidence` |
| 29 | stale-other-note | as 28 with a wording note for another revision (test_ledger_wording) | `wording note was made for` |
| 30 | stale-edited-note | as 28, note for the right revision with wrong blobs | `was edited after the wording note` |
| 31 | stale-matching-note | as 28, note with the current blob hashes (spec.md missing at the old revision) | `spec.md is missing at gated revision` |
| 32 | amendment-missing | last record removed while `round6_amendments` declares it | `feature IDs must be exactly` |
| 33 | python-values | MG-002 check exit_code `true`, name null; MG-144 predecessors `["MG-14'0"]` | `exit_code True` |
| 34 | crash-no-state | MG-006 without `state` | (internal error; empty stdout) |
| 35 | crash-real-validation | MG-007 real_validation `null` | (internal error; empty stdout) |
| 37 | plan-path-override | `MG_PLAN_PATH` = active plan copy with MG-830's Dependency line changed (CASE_ENV) | `differ from plan` |
| 38 | id-map-override | `MG_ID_MAP_PATH` = id map copy without its `amendments` header (CASE_ENV) | (both tools agree; exit as Python) |
| 36 | divergence-valid | MG-001 blocked with blocker, MG-002 pass with a divergence note (test_ledger) | `ledger valid` (exit 0) |
