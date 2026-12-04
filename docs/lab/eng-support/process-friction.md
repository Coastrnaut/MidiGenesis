# RP-167 Process friction: where engineering time goes

Research feature RP-167 (doc-only). Source revision: origin/main `fc24fa1b3e`. Data: `docs/lab/eng-support/rp167-data.json`, written by
`python -I docs/lab/eng-support/tools/rp167_mine.py --rev fc24fa1b3e --out docs/lab/eng-support/rp167-data.json`. Running it twice gives byte-identical output.
Self-check: `python -I docs/lab/eng-support/tools/rp167_check.py`.

## Method

- Period: every commit reachable from origin/main, from 2026-11-30 10:39 (`a1aa9182`) to 2026-12-03 20:25 (`fc24fa1b3e`). That is 1924 commits: 1380 engineering and 544 research. Research commits are those whose subject starts with docs(lab), docs(paper), paper, specs(research) or ledger(research).
- State history: the ledger has no history field, and `started_utc` is set for only 2 of 643 features (MG-621, MG-642, ledger `fc24fa1b3e`). Both values were written at a later restart, after the first pass. The miner therefore replays all 65 commits that touch `.autonomy/ledger.json` (first `a1aa9182`, last `fc24fa1b3e`) and compares state, attempts, source revision and gate run id per feature. Limitation: a reopen followed by a re-pass between two ledger commits is invisible.
- Merge conflicts: history keeps only resolutions, not conflicts. The miner replays every two-parent merge with `git merge-tree --write-tree` (default strategy). A merge whose replay is clean counts as clean.
- Causes of second gates are found by keyword rules: ledger note or divergence first, then the subjects of commits that name the feature between its first gate and its last pass. The root cause wins: a spec edit made by a checklist review counts as "unticked checklists" (spec Clarifications).
- Lower bounds: usage-limit stops are recorded only in a CLAUDE.md lesson (`753a1b38`), not in the ledger.

## Attempts per feature

| Attempts | Features (all 643, ledger `fc24fa1b3e`) |
|---|---|
| 0 | 4 (pending or blocked, e.g. MG-643) |
| 1 | 525 (e.g. MG-612) |
| 2 | 102 (e.g. MG-613) |
| 3 | 12 (Rounds 1-2 only, e.g. MG-104, MG-169) |

- Rounds 1-2: 88 features have 2 or more attempts (e.g. MG-102, MG-104). Most come from the batch re-record `314669d781` (69 features), which happened before the analysed period, so they are left out of the cause analysis.
- Rounds 3-5: 26 features have 2 attempts (MG-342, MG-375, MG-611, and MG-613..MG-640 without MG-618, MG-623 and MG-637..MG-639). None has 3.

## Second gates by cause (Rounds 3-5, 26 features)

| Cause | Features | Reference |
|---|---|---|
| Unticked checklists (spec fixes after gate 1 made the evidence stale) | 23: MG-613..MG-617, MG-619..MG-622, MG-624..MG-636, MG-640 | gate 1 `7b5bb452b5` recorded only MG-612/618/623/641; re-gate `a340866519`; lesson `e2c9f37b` |
| Test failure found after pass | 2: MG-375 (code added after pass, `fa04c6a1d3`), MG-611 (tool-turn defect found by the MG-606/608 journeys, `d00cf34017`, re-record `133d4efaa3`) | ledger divergence MG-611 |
| Stale evidence after spec edit (amendment) | 1: MG-342 (per-edit undo amendment) | `4808484ac8`, re-record `8276f350f5` |
| Golden moved | 0 (re-pins happened inside the feature branch before gate 1, e.g. MG-637 `acc8b29192`) | - |
| Merge conflict | 0 (conflicts were resolved before gate 1; see Merge conflicts, e.g. `eeda94070b`) | - |
| Usage-limit interruption | 0 in the ledger; at least 3 agents restarted (lower bound) | CLAUDE.md lesson `753a1b38` |
| Total | 26 | |

- The 23 checklist features finished their first gate at `7b5bb452b5` (12:25) and passed at `a340866519` (13:45). That second gate cost one full batch-gate cycle and 117 checklist-review commits.
- Round 5 start-to-pass: features with a second gate took a median of 10.4 h (n=23, e.g. MG-613 13.5 h, `a340866519`); one-gate features took 6.3 h (n=6: MG-612, MG-618, MG-623, MG-637, MG-641, MG-642).

## Time from start to pass

Start is the earliest of `started_utc`, the first ledger commit where the feature is not pending, and the first commit in its spec directory, as long as it comes before the first pass. For all 339 rows this turned out to be the first spec commit. End is the first ledger commit that shows the feature as pass.

| Round | n | Median h | p90 h | Example longest |
|---|---|---|---|---|
| R3 (MG-302..581) | 280 | 2.33 | 4.90 | MG-387 12.9 h (`36d11b065b`) |
| R4 (MG-582..611) | 30 | 4.53 | 11.94 | MG-582 12.6 h (`231877ab94`) |
| R5 (MG-612..643) | 29 | 9.80 | 12.39 | MG-613 13.5 h (`a340866519`) |
| R3-R5 | 339 | 2.71 | 8.63 | MG-613 13.5 h (`a340866519`) |

Rounds 1-2 are left out because their starts predate the history (spec Edge Cases).

## Features reopened (pass to non-pass)

11 reopens. Every one was caused by a change of scope after the pass, not by a defect:

- MG-203, MG-222, MG-241..MG-245 (7): set back to pending after a restoration of removed features (`13fabc4cc4`); re-gated at `488c77c6e7`.
- MG-169, MG-172 (2): key-file amendment (`2b960d1189`).
- MG-173 (1): engine-id prompt fix during a merge (`f53267ebae`).
- MG-299 (1): owner-decision amendment (`4e2936d2c3`).
- MG-621 (1): owner chord_snap addendum changed spec and plan after the gate (`d1c783d4f7`). It is still in_progress.
- In the same family: one revert (`d119dc5bfe`, MG-202). It restored a recorded spec byte for byte, because editing that spec had made its gated evidence stale.

## Merge conflicts

The replay finds conflicts in 175 of 341 merges (e.g. `eeda94070b`, `dbdb4ccfcc`). 83 of them are main-into-branch merges (e.g. `3bd04dd368`). 25 conflict only on the two source-register files (e.g. `dbdb4ccfcc`).

| File (path at the time) | Conflicted merges | Examples |
|---|---|---|
| docs/research/sources.json (now docs/lab/engineering/research/) | 117 | `eeda94070b`, `4e2b305ca8` |
| docs/research/source-register.md | 91 | `eeda94070b`, `d824273235` |
| docs/round3/research/research-review.md | 68 | `e81fc8e571`, `c9b8f55c1b` |
| tests/CMakeLists.txt | 43 | `127f75a2c7`, `0f4f4b5114` |
| docs/round3/ux/inventory.md | 27 | `f15a9bb396`, `5625e4dc55` |
| docs/round3/ux/inventory.json | 25 | `f15a9bb396`, `a5c2db9e37` |
| src/gui/mainwindow.h | 11 | `62f4bd8762`, `1e403e937d` |
| scripts/research_check.py | 10 | `4c19f4cd0b`, `e9012ed947` |
| tests/fixtures/mcp/interop/legacy_2025-11-25.expected.jsonl | 10 | `00cc441b15`, `31e6fe1b04` |
| docs/round3/ux/capability-map.md | 9 | `8cb41434e0`, `18ea2adbdf` |

By area (a merge can count in more than one area): shared append-only registers 117 (`0365c824af`), other docs 61 (`040057d89a`), test code and CMake lists 52 (`066cb665c9`), product source 38 (`08c1c31b91`), goldens and fixtures 10 (`28a1369c8f`), ledger 3 (`a92c184b25`).

## Rework commit classes (engineering commits)

| Class | Count | Examples |
|---|---|---|
| Merge commits | 341 | `acf193b06c`, `fecbe5046a` |
| main merged into a feature branch | 158 | `5e5058dfd7`, `0c4c1a9310` |
| Checklist-review spec fix commits | 117 | `08f4655d47`, `a96b3dc7e1` |
| fix(MG-X) after the merge of MG-X (34 features) | 48 | `9d03c5dd04` MG-616, `70b684e738` MG-621 |
| Ledger bookkeeping commits | 43 | `7b5bb452b5`, `a340866519` |
| CI and test fix commits | 22 | `1ac8792feb`, `3502b6cd52` |
| Re-gate or re-record commits | 19 | `133d4efaa3`, `d1c783d4f7` |
| Re-pin of goldens or pins | 16 | `acc8b29192`, `89c570fc94` |
| Revert | 1 | `d119dc5bfe` |

Gate context only (RP-166 owns gate time): the final ledger cites 55 distinct gate runs. The largest covered 72 features (`20261130T154128Z`); the Round 5 re-gate covered 25 (`20261203T181655Z`).

## Top 5 time sinks (ranked by rework events)

1. **Merge friction on shared files: 175 conflicted merges and 158 main-into-branch merges** (`eeda94070b`, `5e5058dfd7`). Two append-only source registers alone caused conflicts in 117 merges (`dbdb4ccfcc`), and 25 merges conflicted on nothing else.
2. **Spec fixes after the gate from unticked checklists: 117 checklist-review commits and 23 second gates** (`7b5bb452b5`, `a340866519`, lesson `e2c9f37b`). Round 5 median start-to-pass was 10.4 h for these features, against 6.3 h for one-gate features.
3. **Fixes after merge: 48 fix(MG-X) commits on 34 features, plus 22 CI/test fixes** (`9d03c5dd04`, `1ac8792feb`). Defects or gaps were found after integration, not in the slot.
4. **Scope changes after pass: 11 reopens, 19 re-gate/re-record commits, 1 revert and 2 amendment re-records** (`13fabc4cc4`, `d1c783d4f7`, `d119dc5bfe`, MG-342 `8276f350f5`, MG-611 `133d4efaa3`).
5. **Generated and pinned artefacts: 16 re-pin commits, 10 conflicted merges on golden fixtures, 43 conflicts on tests/CMakeLists.txt and 27/25 on the generated UX inventory** (`acc8b29192`, `00cc441b15`, `127f75a2c7`, `f15a9bb396`).

Below the top 5: usage-limit stops (at least 3 agent restarts, `753a1b38`) and 43 ledger bookkeeping commits (`7b5bb452b5`).

## Process proposals

**P1 Pre-merge evidence freshness check.** Targets sinks 2 and 4 (23 second gates at `a340866519`, 11 reopens).
- Change: a lead-side script compares each feature's spec/plan/checklist blob hashes on the branch with those at its recorded `source_revision`. It refuses to merge when a recorded feature's spec changed, and it lists features whose checklists still contain `- [ ]`.
- Acceptance criteria: the script exits non-zero on a branch that edits a gated `specs/*/spec.md` (replay on `d119dc5bfe^` must fail) or that leaves an unticked checklist item. It runs in under 10 s. It is part of the lead merge step in CLAUDE.md.
- Expected effect: second gates caused by checklists drop from 23 per round (Round 5, `a340866519`) to 0. Reopens become deliberate decisions logged before the merge.

**P2 Ledger lint for transitions.** Targets sink 4 and the bookkeeping overhead (43 ledger commits, `7b5bb452b5`).
- Change: `ledger.py lint` (engineering to implement) flags any pass-to-non-pass transition without a `notes` reason, any attempts increase without a gate run id, and features in pass whose spec directory changed after `source_revision`. It also writes `started_utc` when a feature is bound.
- Acceptance criteria: replaying the lint over the 65 ledger commits reports the 11 known reopens (`13fabc4cc4` and later), and every one of them has a reason. `started_utc` is non-null for every newly bound feature.
- Expected effect: start-to-pass is measured directly instead of inferred from spec commits (now 339 of 339 rows, e.g. MG-613). Unexplained reopens: 0.

**P3 Conflict-free shared registers.** Targets sink 1 (117 conflicted merges on `sources.json`, 91 on `source-register.md`; e.g. `eeda94070b`).
- Change: split each append-only register into one file per entry (or per feature), with a generated index built in the gate. Alternatively, give both files `merge=union` in `.gitattributes`, together with a validator for duplicate ids.
- Acceptance criteria: replaying the 117 historic merges with the new layout gives 0 register conflicts. The register validator still passes.
- Expected effect: about 25 merges that conflicted only on registers (`dbdb4ccfcc`) become clean, and about 117 merges lose one conflicted file each.

**P4 Merge-order and generated-file rules.** Targets sinks 1 and 5 (43 on tests/CMakeLists.txt `127f75a2c7`, 27/25 on the UX inventory `f15a9bb396`, 10 on golden fixtures `00cc441b15`).
- Change: (a) each feature registers its tests in its own `tests/<area>/CMakeLists.txt` include, not in the top-level list. (b) Generated files (UX inventory, feature evidence, owner review, golden fixtures) are never resolved by hand: the lead regenerates them after the merge. (c) Within a batch, branches that touch goldens merge last and are re-pinned once.
- Acceptance criteria: in the next round, conflicts on tests/CMakeLists.txt and generated inventories are at most 2 per batch (measured with `rp167_mine.py`), and re-pin commits per round fall from 16.
- Expected effect: up to 80 conflicted-file occurrences (43 + 27 + 10; `127f75a2c7`, `f15a9bb396`, `00cc441b15`) disappear, and about half of the re-pin commits.

**P5 Freeze specs at the gate and amend through new tasks.** Targets sink 4 (MG-342, MG-621 amendments; revert `d119dc5bfe`).
- Change: after a feature's gate, owner amendments go into a new addendum file (`specs/<feature>/amendments/NNN.md`), which counts as a new attempt only when code changes. The recorded spec stays byte-identical.
- Acceptance criteria: 0 reverts of recorded specs. Every reopen has an addendum file referenced in ledger `notes`.
- Expected effect: no stale-evidence surprises in governance audits, and reopens drop to only those with code changes.

**P6 Slot-side integration check before handing back.** Targets sink 3 (48 fix-after-merge commits, e.g. `9d03c5dd04`; 22 CI fixes, e.g. `1ac8792feb`).
- Change: before reporting, the agent merges current main and runs, besides its own `ctest -R`, the tests of every area its diff touches (derived from changed paths), plus `governance|docs`.
- Acceptance criteria: fix(MG-X) commits after the merge of MG-X fall below 10 per round, measured by `rp167_mine.py` class "fix(MG-X) after the merge of MG-X".
- Expected effect: fewer extra lead cycles and fewer hosted CI red runs (22 CI/test fixes now, e.g. `3502b6cd52`).
