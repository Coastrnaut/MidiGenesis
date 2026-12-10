# Feature Specification: MG-1124 Registration file fold after closeout (F43-E2)

**Feature Branch**: `round8/specs-wave5` (Spec Kit through analyze; implement waits for X06 and MG-1123)

**Created**: 2026-12-10

**Status**: Draft (pipelined: specify, clarify, plan, checklist, tasks, analyze; no implement, no converge yet)

**Input**: User description: "MG-1124 (F43-E2) Registration file fold after closeout. Source: round8-plan.md #### MG-1124 and count-record.md section 12 id E. Owner 2026-12-10 09:42 EST (PM session), verbatim: 'Fold after closeout': the 5 engineering registration files fold after X06, with a tools/ledger/repath.cpp change and a locator table, in one signed wave. Separate from MG-1123, which keeps the registration files byte-unchanged. Dependency MG-1123. Start: X06. Acceptance: each of the 5 files resolves through the locator table from git objects (commit, path, sha256 equal to the recorded bytes); mg_ledger registration-unchanged and the repath tests pass with the new paths; one signed wave with the owner's approval recorded; the spec names the tests for each."

## Context

- The 5 files, all under `docs/lab/engineering/rounds/round6/`: `claim-table-rules.md`, `contracts/order-profiles.md`, `contracts/order-profiles.frozen.json`, `contracts/seam-metrics.md`, `contracts/seam-metrics.frozen.json`.
- They are registration files: `tools/ledger/repath.cpp` lists `claim-table-rules.md` in `kRegistrationFixed` and marks every `*frozen.json` (and the paths it names) as registration; `mg_ledger registration-unchanged --base --head` fails when any registration path is changed, added or removed between two commits.
- `scripts/experiments/frozen.json` (experiment registration, owner 2026-12-07 "dont touch the experiment regrestration") records the path and sha256 of `claim-table-rules.md`; it stays byte-unchanged here, and its recorded path stays the historical path.
- Readers today: `tests/harness/entry_root.h` (`kRules`), `tools/evidence/{claims.cpp, entries.h, freeze.h, reproduce.cpp}` and `scripts/experiments/freeze.py` (rules hash), `tests/evidence/freeze/freeze.cmake` (synthetic fixture copy), `tests/r6/album_arc/order_profiles_frozen.cmake` (order profiles hash check), `tests/core/CMakeLists.txt` (seam frozen json), `tools/repo_check/checks/migration_audit.cpp`; `src/analysis/metric_seam.cpp` and `src/cli/studio_album_arc.cpp` name the contracts in comments and one diagnostic message.
- MG-1123 supplies `mg_repo_check locator-rows` (`governance.r8_locator_rows`) and the fold-readers check.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, a reversible agent decision reported in the hand-back.

- Q: How do readers get the frozen bytes after the fold? → A: Tools that already run git (the ledger, `mg_evidence freeze|claims|reproduce`, `freeze.py`) resolve an absent registration path through its locator row and read `git cat-file` at the row's commit. Tests that run without git use a byte-identical fixture copy under `tests/fixtures/registration/` named with a `.frozen` suffix (for example `claim-table-rules.md.frozen`). A `.md` or `.txt` copy would count as a document under counting rule v1. Each copy is pinned by sha256 and listed with `-text` in .gitattributes.
- Q: Does `kRegistrationFixed` in `repath.cpp` change its paths? → A: No. The historical paths stay the registration identity, so frozen records and the ledger keep matching them. Only the comparison changes: absent at the head plus a resolving locator row counts as unchanged.
- Q: Do the source comments and the seam diagnostic message that name the contract path change? → A: No. They name the historical contract, which still resolves through its locator row. Changing the message would break Windows byte-identity. Each one is listed in the fold-readers allow file with that reason.
- Q: Where does `registration-unchanged` find the locator rows? → A: In the same tables `mg_repo_check locator-rows` reads (MG-1100's engineering manual history section). Both use one parser shared through `tools/repo_check`'s locator code, which the ledger links as a small source file, with no new library.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The registration stays provable after the fold (Priority: P1)

**Independent Test**: on a branch, fold the 5 files and run `mg_ledger registration-unchanged` between the pre-fold base and the wave commit.

**Acceptance Scenarios**:

1. **Given** the wave commit, **When** `registration-unchanged --base <pre-fold> --head <wave>` runs, **Then** it passes: each folded registration path is absent at the head and has a locator row whose blob at the recorded commit equals the base blob; it reports the path as "folded (locator)", never as "removed".
2. **Given** a folded path without a locator row, or a row whose sha256 differs, **When** the check runs, **Then** it fails naming the path.
3. **Given** any other registration path changed, **When** the check runs, **Then** it fails as before.

---

### User Story 2 - Readers still get the frozen bytes (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the fold, **When** the evidence freeze check, the order-profiles check and the seam tests run, **Then** they read the frozen bytes (from git objects at the locator row's commit, or from a byte-identical fixture copy with the same sha256) and pass with unchanged outputs.
2. **Given** `scripts/experiments/frozen.json`, **When** the fold lands, **Then** it is byte-unchanged and its rules sha256 still matches the bytes the locator resolves.

---

### User Story 3 - One signed wave (Priority: P2)

**Acceptance Scenarios**:

1. **Given** the wave, **When** it lands, **Then** the owner's approval for each of the 5 paths is recorded verbatim with time, a new count record is written on the wave commit, and the repath tests pass.

### Edge Cases

- A checkout without the locator row's commit (shallow): the check fails naming the row (MG-1123 FR-014 rule).
- A row whose commit is not an ancestor of the head (for example on an unmerged branch): not accepted (FR-009).
- The wave fails after landing: revert commit, retry as a new wave (FR-010).
- Comments and the diagnostic message naming the historical contract path: they stay byte-unchanged (Windows outputs byte-identical) and are listed in the fold-readers allow file with that reason.
- `tests/evidence/freeze/fixture/` already holds synthetic copies; they are not the registration files and are untouched.
- The holdout: no holdout path is listed or read; name lists are filtered with `grep -iv holdout`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The fold MUST start only after X06 closeout and MG-1123's locator verifier is green on main.
- **FR-002**: `tools/ledger/repath.cpp` MUST treat a registration path that is absent at the head as unchanged only when a locator row for it resolves from git objects to the base blob; every other change still fails.
- **FR-003**: Each of the 5 files MUST have a locator row (path, commit, blob, sha256, new home) in MG-1100's engineering manual history section, checked by `governance.r8_locator_rows`.
- **FR-004**: Every reader MUST be repointed before the fold, to the bytes from git objects at the row's commit or to a byte-identical fixture copy under `tests/fixtures/registration/` (`.frozen` suffix so it is out of the document count, `-text`, pinned by sha256); outputs stay byte-identical.
- **FR-005**: `scripts/experiments/frozen.json`, `multiplicity_registry.json` and the deviation logs MUST stay byte-unchanged.
- **FR-006**: The 5 files MUST fold in one wave with the owner's approval per path recorded verbatim with time; a new count record follows on the wave commit.
- **FR-007**: The repath and registration tests MUST gain cases for a folded path with a resolving row (pass), without a row (fail) and with a wrong sha256 (fail).
- **FR-008**: The spec and tasks MUST name the test for each acceptance item; the holdout rule holds for every listing.
- **FR-009**: A locator row counts only if its commit is an ancestor of the head being checked (ancestor test through the existing git helper); otherwise the path is reported as removed.
- **FR-010**: If the wave's checks fail after its commit, the wave is undone with a revert commit (no history rewrite), no count record is written, and the recorded approvals stay for the retry.

### Test map

| Acceptance item | Test |
|---|---|
| Each file resolves from git objects (SC-001) | `governance.r8_locator_rows` |
| registration-unchanged passes with folded paths (SC-002) | `mg_ledger registration-unchanged` on the wave; new cases in the ledger repath tests (`governance.ledger_registration_fold`) |
| Readers unchanged in output (SC-003) | `evidence.r7_freeze`, `governance.r7_freeze_parity`, the album-arc order-profiles test, the seam core tests, `governance.r8_fold_readers` |
| One signed wave (SC-004) | wave record in the implement notes; MG-1126 count check on the wave commit |

### Key Entities

- **Locator row**: as MG-1123 (path, commit, blob, sha256, new home).
- **Fold status** in `registration-unchanged` output: `folded (locator <commit10>)`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 rows resolve; sha256 equal to the base bytes.
- **SC-002**: `registration-unchanged` passes on the wave and fails on 2 of 2 planted bad rows.
- **SC-003**: 0 output changes in the reader tests; `scripts/experiments/frozen.json` byte-unchanged.
- **SC-004**: 5 approvals recorded; 1 new count record.

## Assumptions

- MG-1100's engineering volume has its history section; MG-1123 has landed the verifier.
- Ledger binding for Round 8 lives on `round8/integ`; this spec edits no ledger.
