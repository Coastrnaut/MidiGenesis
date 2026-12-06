# Implementation Plan: Paper v2 claim table with Holm computed once per family

**Branch**: `feat/mg-795-820-provenance` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/820-mg-820-paper-v2-claim-table-with-holm-computed-once-per/spec.md`

## Summary

Two new commands of the MG-786 orchestrator: `python -I scripts/experiments/evidence.py claims holm [--root DIR]
[--out DIR]` writes family-table.json (Holm once per family over the preregistered members, plus the round-level Holm
over all registered primaries), and `claims table [--root DIR] [--out DIR]` writes claim-table.md and claim-table.json
from the family table, the frozen claim-table rules and the inventory. Both refuse when the rules hash differs from the
frozen one or the results registry (MG-679) reports a problem. Pre-built before MG-769: tests on synthetic planted
roots only; the files of record are written by the release (MG-826).

## Technical Context

**Language/Version**: Python 3 (`python -I`, standard library only: json, re, hashlib)
**Primary Dependencies**: scripts/experiments/stats.py (`holm`, the one implementation), scripts/experiments/freeze.py
(`load`, `rules_sha256`, `read_frozen`), evidence.py `results_build` (MG-679 registry rows and problems)
**Storage**: default output docs/lab/engineering/rounds/round6/evidence-release/ (family-table.json, claim-table.md,
claim-table.json); results are read from docs/lab/engineering/rounds/round6/results/E-NN/ and never written
**Testing**: CTest, four Python governance tests in tests/r6/paper/claims/ on planted roots built by a shared helper
(claims_common.py): synthetic experiments file, results, inventory, rules file and frozen.json
**Target Platform**: native Windows x64
**Project Type**: research tooling in a desktop application repository
**Performance Goals**: each named test under 60 s
**Constraints**: offline, 0 USD, R6-061 exit classes only (0, 2, 3, 5), deterministic bytes (sorted keys, LF, p
printed with `repr` of the float), docs/lab/paper/ never written, mg_core untouched
**Scale/Scope**: one script extended (about 250 lines), four tests, one helper module

## Constitution Check

- I Native Windows toolchain: Python is the owner's experiment-pipeline exception. PASS
- II Local-first, offline, deterministic: no socket; fixed orders (entry order, reason order). PASS
- III Safe optional integrations: not touched. PASS
- V Test-first: the four named tests are written and seen failing before the commands exist. PASS
- VI Honest quality: a reason is newly backed only with a rule-holding contrast member of its family; unrun members
  are named, null/contrary/not_estimable rows are shown with the same columns. PASS
- VII Provenance: the rules hash is checked against frozen.json; the family table records it. PASS
- Round 6: no new exit code; verdicts in `outcome`; docs/lab/paper/ read-only. PASS

## Design

See [contracts/claims.md](contracts/claims.md) and [data-model.md](data-model.md).

1. Inputs: `freeze.load(root)` entries (weight, family, moves, support_rule), `results_build(root)` rows (outcome,
   p_raw, reason) and problems, `freeze.rules_sha256(root)` vs `read_frozen(root)["claim_table_rules"]["sha256"]`.
   A rules mismatch, a missing rules file or frozen.json, or any registry problem: exit 5, nothing written.
2. Families: every reason that is the family of at least one `contrast` entry. Members: those contrast entries in entry
   order. p used: `p_raw` when the outcome is support/null/contrary and p_raw is a number; otherwise None (stats.holm
   counts it as p = 1 and `run: false`). One `stats.holm` call per family, m = len(members).
3. Threshold: `holm_p < X` (or `<=`) parsed from the support predicate; 0.05 when none. Rule holds: outcome `support`
   and adjusted p < threshold.
4. Round level: one `stats.holm` call over all members of all families (entry order), threshold 6 (R4).
5. Claim table: inventory reasons parsed from `### CNN - title` sections and `| RN | ... |` rows, column (e) as the
   before status. Per reason: every entry whose `moves` lists it (role `family member` when its family is the reason and
   weight contrast; `description or check` otherwise); after status by R2 from the family members only. Unknown reasons
   (in some entry's moves or family but not in the inventory) listed apart.
6. Round-level count: reasons whose family has a member whose rule holds on the round-level adjusted p and no contrary;
   printed with the threshold and `met`.
7. Output: JSON with `indent 2, sort_keys`, Markdown from the JSON only; atomic writes; stdout one JSON summary with
   `outcome` (`family_table_written` / `claim_table_written`).

## Files

- scripts/experiments/evidence.py (`claims holm|table`), scripts/experiments/README.md
- tests/r6/paper/claims/: claims_common.py, test_family_holm_once.py, test_claim_table_rules.py,
  test_claim_table_no_instrument_backing.py, test_claim_table_weights.py
- tests/r6/experiments.cmake (registration), tests/r6/end_user_paths/honesty-reasons.json,
  tests/fixtures/pins-manifest.json (pins regenerated)
- Evidence: `.autonomy/evidence/MG-820/` (test command, exit code, log sha256, revision)

## Assumptions

- Reversible lead decision: commands of evidence.py instead of family_holm.py and claim_table.py (owner 2026-12-05
  few-files rule); the prompt's script names are historical.
- Reversible lead decision: the before status is the inventory's column (e) gap type.
- Reversible lead decision: the after-status precedence is contrary > newly backed > null > not backed after Holm >
  untested (spec Definitions).
- Reversible lead decision: the predicate's effect condition is taken from the recorded outcome (`support` means the
  runner found the effect condition held on the raw data, R1); only the p part is re-evaluated on the adjusted p.

## Known issues

- Pass needs the frozen-build run after MG-769 (divergence note in spec.md); the files of record are MG-826's.
- /speckit-analyze 2026-12-06: 0 CRITICAL, 0 HIGH; 8 FR and 4 SC all covered by tasks. MEDIUM U1 (applied): the
  registry-problem refusal is planted in test_claim_table_rules.py (a result whose family differs from its entry).
- The regex of SC-004 (`^governance\.r6_claim_table_rules` without `$`) also matches the MG-666 test
  `governance.r6_claim_table_rules_frozen`; the count check uses an anchored regex (Total Tests: 4).
