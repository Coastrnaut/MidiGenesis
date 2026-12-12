# Evidence: stale-reference scan

Run on 2026-12-12 on branch `chore/lane-d-cleanup` (base `db4cb7b6b`). The scan rules are in [plan.md](../plan.md), the full table
is [stale-refs.tsv](stale-refs.tsv) (columns in [data-model.md](../data-model.md)).

## Counts

33,843 references were read; 11,070 are hits.

| Class | Engineering pages | Code comments | Total |
|---|---|---|---|
| fixed | 12 | 3 | 15 |
| noted | 50 | 3 | 53 |
| record | 5,722 | 405 | 6,127 |
| false positive | 4,523 | 352 | 4,875 |
| **all** | 10,307 | 763 | **11,070** |

Second scan after the fixes: 11,051 hits. All 15 fixed hits are gone, 4 more hits went away because this branch created the
spec folders they name, and there is no new hit. **Unfixed run instructions that could be
fixed by editing a page or comment: 0.** The old owner script names in three generated reports remain, because their text comes
from the ledger (item 2 below).

How the classes were made: the fixed and noted hits were read one by one. The record and false positive groups were sorted by
rule (file, token shape, or a word such as "port of" in the comment), not read line by line. As a check, the lines of these groups
that name a script after a run word were listed: those outside `rounds/` were read, those under `rounds/` only by file name. That
check moved 11 hits from record to noted. Single lines in the rule-sorted groups can still have a wrong class.

## Pages under `rounds/` treated as living

Everything else under `rounds/` is a dated record.

- `round3/evaluation/protocol.md`: the owner checks in it are still open
- `round6/contracts/analyze-seeds.md`, `auto-cli.md`, `theory-checkers.md`: contracts of commands that exist today
- `round6/operator/*.md` and `round6/process-rules.md`: current instructions; only placeholders, or old names translated at the top

The closed handoff pages (`round4/handoff.md`, `round5/handoff.md`) hold old `scripts/ledger.py` commands. They are records of
those days and stay unchanged.

## For the lead

1. `src/cli/studio/studio_core.h:136` names `src/cli/studio_script.cpp`; today it is `src/cli/studio/studio_script.cpp`. The file is
   changed by `feat/mg-1112-1122-docs-moves`, so it was not edited here. It is the only live hit in a file of that branch.
2. Owner steps still name `scripts/owner/*.ps1` in pages generated from ledger notes: `release/release-readiness.md` and `.json`
   (13 hits), `reports/feature-evidence.md` (5) and `rounds/round2/owner-review.md` (5). Today's files are `cmake/owner/*.cmake` and
   `docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1`. Change the ledger notes, then generate the pages again.
3. `tests/ledger_cpp/ci_evidence.cmake` still has a parity mode (lines 6 and 77 to 125) that starts the deleted
   `scripts/ci_evidence.py`. No test turns it on; the code can be removed in a later change.
4. `autocreator.md:52` names `scripts/speckit_feature.py`; the command is now `mg_ledger bind`. The plan is preserved text, so it stays.

## Checks on the change

- Changed code lines: 3, all comment text (`studio_toolsafety_inject.cpp:229`, `r6-277.cmake:6`, `r6-282.cmake:10`).
- No registration file, frozen record, preregistration or older spec folder changed.
- No file pinned by a live hash changed. The only recorded digests of the edited pages are in a dated inventory.
- Round wording: no edited line gained such a word; `r6-277.cmake:6` lost one.

No build and no CTest was run. For the batch gate: `^(governance|docs)\.`, `cli.r6_toolsafety_inject`,
`release.offline_pre_acceptance` and `test_human_study`.
