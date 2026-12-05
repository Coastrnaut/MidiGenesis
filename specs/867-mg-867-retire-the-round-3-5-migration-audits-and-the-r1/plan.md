# Implementation Plan: Retire the round 3-5 migration audits and the R1/R2 frozen-history checks

**Branch**: `feat/mg-867-retire-migration-audits` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/867-mg-867-retire-the-round-3-5-migration-audits-and-the-r1/spec.md`
**MG / R6**: MG-867 (R6-291), theme T34, kind build, offline, 0 USD.

## Summary

Plan step 7 of the scripts consolidation (owner decision 2026-12-04, "Yes, retire them"): the seven frozen-history
scripts (scripts/round3_migration_check.py, round4_migration_check.py, round5_migration_check.py, benchmark_audit.py,
evidence_map.py, research_backlog.py, final_reconcile.py; about 5,300 lines with their harnesses) are retired with
their 17 CTest registrations, not ported. Their last verdicts are recorded first. The still-needed Round 6 migration
audit (scripts/round6_migration_check.py and its harness tests/scripts/test_round6_migration.py) is ported to the
`mg_repo_check round6-migration` subcommand under the unchanged CTest name `governance.round6_migration`. A new check
`governance.r6_retired_checks_recorded` (subcommand `retired-checks`) guards the record and the absence of references.

## Technical Context

**Language/Version**: C++20 (MSVC, portable standard library only), CMake 3.25+ script mode, CTest; Python only for the
remaining live scripts that are edited (ledger.py, round6_bootstrap.py, release_readiness.py, quality_gate.py, the
kept tests/scripts harnesses) and for the parity and recording helpers kept as evidence.
**Primary Dependencies**: mg_repo_check (tools/repo_check, links mg_core's Qt-free JSON reader) now also links
mg_ledger_lib (tools/ledger) for the ordered Python-semantics JSON (`mgledger::Value`, `canon`), the ported
round6_bootstrap functions (amendment scope, amended plan render, amended id map), `proposalNotes` and the in-process
ledger validator (`validateText`).
**Storage**: files only: `.autonomy/evidence/MG-867/` (retired/, parity.md, logs), the record page, the parity JSON.
**Testing**: CTest `governance.round6_migration`, `governance.r6_retired_checks_recorded`,
`governance.r6_repo_check_batch_parity`, full Release suite.
**Target Platform**: Windows x64 MSVC (portable code, no Windows-only header or call).
**Project Type**: repository tooling (no src/ change).
**Performance Goals**: governance.round6_migration within its 600 s timeout (Python took about 20 s live plus the
harness); retired-checks under 60 s.
**Constraints**: offline, Qt-free, no process start inside mg_repo_check (git runs through the CMake job driver),
no attribution, no home paths in committed evidence.
**Scale/Scope**: 7 scripts and 10 harnesses deleted, 17 CTest names retired, 1 audit ported (about 560 lines Python plus
480 lines harness), 1 new check.

## Constitution Check

- I Native Windows toolchain: MSVC + CMake presets; no WSL/MinGW. PASS.
- II Offline deterministic core: no network, no provider, mg_core untouched and Qt-free. PASS.
- V Test-first evidence: parity before deletion, planted negatives first (red), evidence under .autonomy/evidence/MG-867/. PASS.
- VI No unsupported claims: retired verdicts recorded as observed, never re-run to change. PASS.
- VII Provenance/privacy: home paths redacted, blob hashes and commit recorded. PASS.
- Governance: ledger, feature-evidence and owner review untouched. PASS.

## Design

### D1 Recording the retired checks (before deletion)

On the base commit (main 2ec72406d merged into the branch, Release build configured and built) each of the 17 retired
CTest names is run once with its registered command line (taken from `ctest --show-only=json-v1`, which records the
command, working directory and environment of each test), stdout and stderr captured together into
`.autonomy/evidence/MG-867/retired/<ctest name>.log`. The CTest verdict (pass when exit 0 and, if the test has a
PASS_REGULAR_EXPRESSION, the output matches it) is computed by the same recorder. Home paths (C:/Users/<name> in either
slash form) are replaced by `%USERPROFILE%` before the file is written; the sha256 is taken of the written bytes.
`git rev-parse <base>:scripts/<script>` gives the blob hash. The recorder (`record_retired.py`) is kept in the evidence
folder as provenance; it is not part of the tree's tooling.

The record page `docs/lab/engineering/rounds/round6/retired-checks.md` holds one markdown table row per CTest name:
`| CTest name | script | verdict | exit | output sha256 | output | commit | script blob |`.

### D2 Port of the Round 6 migration audit (`mg_repo_check round6-migration`)

`tools/repo_check/checks/round6_migration.cpp` mirrors round6_migration_check.py function by function (audit_archive,
audit_plans, audit_id_map, audit_round6_records, audit_manifest, audit_amend_manifest, audit_ledger, audit_paths,
amend_manifest_map, audit) on `mgledger::Value` documents, plus the helpers it imported from the retired audits
(round3: parse_plan, check_ids, audit_historical with regated/refrozen and OWNER_REFREEZES, IDENTITY, RESET_TARGETS,
ANNOTATION_FIELDS; round4: entry_blocks, plan_identity). Python regular expressions become hand-written matchers. The
Python dict iteration orders that shape the output (Counter order, sorted keys) are reproduced.

Process starts: mg_repo_check starts no process (MG-836 rule). The audit needs `git show <rev>:<path>` (Round 5 plan
source, baseline ledger) and `git merge-base --is-ancestor` (re-gated records). It asks for these through the batch
R6-277 job protocol (tools/repo_check/checks/r6_277_jobs.h; driver tests/repo_check/drivers/r6-277-jobs.cmake, reused
unchanged): round 0 queues the git reads, round 1 audits and queues the ancestry questions it needs, round 2 gives the
verdict. Without the job driver, `--round5-source FILE` and `--baseline-ledger FILE` replace the git reads; a re-gated
record whose ancestry cannot be asked is then not accepted (reported as a problem), and a missing source exits 2.

Options (same as the Python CLI): `--ledger --manifest --amend-manifest (repeatable) --id-map --proposal --experiments
--plans R1 R2 R3 R4 R5 ACTIVE --round6-plan --round5-source | --round5-source-rev --baseline-ledger --no-validators`,
plus `--no-paths` (the Python `audit(paths=None)` used by the amendment-sequence suite), `--git EXE` (program the jobs
run) and `--self-test`. Exit codes 0 / 1 / 2 as before; the job round exit 3 never reaches CTest.

Validators: the ledger validator runs in process (`mgledger::validateText`, the same text as `ledger.py validate`);
the Round 5 audit validator is retired, so the summary reads `validators: ledger validate ok`.

Self-test (`--self-test`): runs the live audit first (equivalent of test_live_repository_passes; must be
`round6 migration: OK`), then builds the fixture of the former harness in memory: `pre` = the repository ledger cut to
MG-001..MG-643 without the round6 blocks; `extended` = the repository ledger cut to MG-827 without
`round6_amendments`, with `round6.baseline_records_sha256` set to the digest of `pre`'s 643 records; `amended` = the
repository ledger with that digest; baseline = `pre`. (The former harness rebuilt the post-extend ledger with
`ledger.py plan_extend`; using the repository's own Round 6 records with progress is accepted by the audit's progress
rule and keeps the self-test independent of the ledger writer. Lead-style reversible decision, recorded here.) Each
former AuditTest case becomes a named case with the same mutation and the same expected needles; the CLI cases become
runs of the subcommand on files written to a temporary folder; the Round5ScopeTest cases are dropped with the retired
Round 5 audit. Prints `round6 migration selftest: all N cases passed` or the failing cases (exit 1).

`--parity DIR` (evidence only): writes, for the current tree and each planted case, `<case>.txt` with the exit code and
the problem lines, for the parity comparison against the Python audit driven by a scratch harness that applies the same
mutations.

### D3 Facade in mg_ledger_lib

`tools/ledger/round.h` gains three functions over the existing (anonymous namespace) ports in round.cpp:
`round6Scope(idMap, proposal)` (applied_amendments + resolve_amendments), `round6RenderAmended(root, proposal, idMap)`
(prepare_amended + render_section with amendment_intros; returns section text, entry count, deferred notes, errors) and
`round6AmendedIdMap(root, idMap, proposal, appliedNames)` (amended_id_map). No behaviour of mg_ledger changes.
tools/repo_check/CMakeLists.txt links mg_ledger_lib.

### D4 Retired-checks guard (`mg_repo_check retired-checks`, CTest governance.r6_retired_checks_recorded)

Reads the record page; defects: a row with an empty or malformed field (verdict pass|fail, integer exit, 64-hex sha256,
40-hex commit and blob, output path under `.autonomy/evidence/MG-867/retired/`), an output file missing or whose sha256
differs, the set of recorded names or scripts not matching the expected set (count 17 / 7 and the sha256 of the sorted
names, so the source code itself names no retired check), a retired script file still present, and every tracked file
(git file list from the driver) outside `docs/lab/`, `specs/` and `.autonomy/` containing a retired script stem or a
retired test name as a whole word. `--self-test` plants each defect in a temporary tree. Summary line:
`retired checks: 17 records, 7 scripts, 0 defects`.

### D5 Deletions and reference removal (one commit)

Deleted: the seven scripts; tests/scripts/test_round3_migration.py, test_round4_migration.py, test_round5_migration.py,
test_benchmark_audit.py, test_evidence_map.py, test_research_backlog.py, test_final_reconcile.py,
test_final_reconcile_round3.py, test_final_reconcile_round4.py, test_final_reconcile_round5.py; plus the ported
scripts/round6_migration_check.py and tests/scripts/test_round6_migration.py (replaced by D2, same commit as the
registration switch). Registrations removed from tests/governance/CMakeLists.txt, tests/catalog/CMakeLists.txt,
tests/regression/CMakeLists.txt, tests/round5_handoff.cmake and the PROCESSORS list in tests/CMakeLists.txt (pointer
comments added).

Remaining callers kept working:
- scripts/release_readiness.py: MOCK_WORD, MOCK_KEYS, MOCK_PROVIDERS, mock_marker and ROUND4_AMENDMENTS copied in (same
  values; committed report byte-identical, governance.release_readiness unchanged).
- tests/scripts/test_ledger_extend.py, test_ledger_extend_round5.py, test_ledger_extend_round6.py: the
  final-reconciliation cases and imports removed (they tested the retired script).
- tests/scripts/test_reconcile_no_side_effects.py: the final reconciliation and Round 5 audit runs removed; release
  readiness and the Round 5 handoff stay guarded.
- tests/scripts/test_round6_amend_sequence.py: the audit case runs `mg_repo_check round6-migration` (binary in
  MG_REPO_CHECK_EXE, set on the test) with file arguments; the pre-amend helper list drops the deleted modules.
- scripts/ledger.py, scripts/round6_bootstrap.py, tools/ledger/commands.cpp, round.cpp, round_amend6.cpp: the round
  `audit` field holds the next-step command text (Rounds 4/5: `python scripts/ledger.py validate`, the migration audits
  being retired; Round 6: `ctest --preset windows-msvc-release -R governance.round6_migration`), printed after
  extend/amend-round6; ledger.py and mg_ledger stay byte-identical (governance.round6_bootstrap round_diff).
- tools/repo_check/checks/handoff.cpp, round5_handoff.cpp: the resume-block requirement on the retired final
  reconciliation command is dropped (the historical handoff pages keep their text); comments reworded.
- scripts/quality_gate.py T05 drops the retired test name; scripts/release_regression.ps1 drops the evidence-map step.
- tests/r6/process/test-names-before-split.txt drops the 17 retired names.

### D6 Registrations and parity

`tests/repo_check/batches/r6-291.cmake`: `governance.round6_migration` through the job driver (TIMEOUT 600, PASS
`round6 migration selftest: all [0-9]+ cases passed`), `governance.r6_retired_checks_recorded` with mg_add_repo_check
(PASS `retired checks: 17 records, 7 scripts, 0 defects`). `tests/repo_check/parity/r6-291.json`: round6-migration
(tests [governance.round6_migration], replaces the two ported files, cases current-tree plus each planted case) and
retired-checks (no replaced file, no cases). `ctest -N` before and after recorded; diff = 17 removed, 1 added.

## Project Structure

```text
specs/867-mg-867-retire-the-round-3-5-migration-audits-and-the-r1/  spec, plan, research, data-model, contracts, quickstart, tasks
tools/repo_check/checks/round6_migration.cpp     # D2
tools/repo_check/checks/retired_checks.cpp       # D4
tools/repo_check/CMakeLists.txt                  # link mg_ledger_lib
tools/ledger/round.h, round.cpp                  # D3 facade; audit field text
tools/ledger/commands.cpp, round_amend6.cpp      # audit field text
tests/repo_check/batches/r6-291.cmake, parity/r6-291.json
docs/lab/engineering/rounds/round6/retired-checks.md
.autonomy/evidence/MG-867/                       # retired/, parity.md, logs
```

**Structure Decision**: one source file per subcommand in tools/repo_check/checks (registry pattern), batch-local list
and parity record; no shared file edited except the documented callers.

## Assumptions

- A1 The 17 names in spec FR-001 are exactly the CTest registrations that run the seven scripts or their harnesses;
  suites that only also touched a retired script are live (Recommended: keep them, remove the retired parts).
- A2 The final reconciliation report (docs/lab/engineering/release/final-reconciliation.json and .md) stays as the last
  written record and is no longer regenerated; the lead's helper stops running `final_reconcile.py write`.
- A3 The handoff resume requirement on the deleted command is dropped rather than replaced (historical pages unchanged,
  FR-008).
- A4 The self-test fixture uses the repository ledger's own Round 6 records (D2) instead of re-running the ledger writer.
- A5 Research-owned docs/lab files naming deleted scripts are not edited; engineering-owned docs/lab records are
  historical and also stay (Q1); both are listed in the final report.
- A6 Retired verdicts are recorded as observed on the base commit; a failing one is recorded as fail, not fixed.

## Known issues

- Analyze I1 (LOW): the facade's third function also takes the applied amendment names; wording only.

- The handoff checks no longer require the final reconciliation command in the historical resume blocks (A3).
- Without the CMake job driver the subcommand cannot ask git for re-gated ancestry; direct runs need
  `--round5-source` and `--baseline-ledger` and may reject re-gated records.
- Implementation notes (2026-12-05): mg_ledger_lib is linked link-only and its headers are included as
  `ledger/<name>.h` (its include folder holds a process.h that shadows the CRT header used by <thread>). The quality
  gate report (docs/lab/engineering/release/quality-gate.json and .md, a generated live report checked by
  governance.quality_gate, not a historical record) has its T05 criterion recomputed after the backlog check left T05.
  The release regression (cmake/release_regression.cmake, MG-857) drops its evidence-map step. The MG-857 merge moved
  release readiness to C++; the reconcile side-effect guard now runs `mg_repo_check release-readiness summary` natively.
  Five stored outputs held CR CR LF (a text-mode child behind a pipe); they are fully LF-normalized and rehashed.

## Complexity Tracking

| Violation | Why Needed | Simpler Alternative Rejected Because |
|-----------|------------|-------------------------------------|
| mg_repo_check links mg_ledger_lib | the audit renders the plan with the ported round6_bootstrap and needs Python-equal canonical JSON | re-porting render/amendment code a second time would duplicate 500 lines and drift |
