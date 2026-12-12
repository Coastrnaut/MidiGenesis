# Feature Specification: MG-1115 Reproduce rules source (F43-D1)

**Feature Branch**: `round8/specs-wave5` (Spec Kit through analyze; implement waits for the start condition)

**Created**: 2026-12-10

**Status**: Draft (pipelined: specify, clarify, plan, checklist, tasks, analyze; no implement, no converge yet)

**Input**: User description: "MG-1115 (F43-D1) Reproduce rules source. Source: round8-plan.md #### MG-1115 and count-record.md section 12 id D1. Scope: mg_evidence reproduce reads v2/reproduction-rules.md by a fixed path and records its sha256 (tools/evidence/reproduce_track.h, reproduce_track.cpp); give it a pinned commit-and-sha256 source, update tests/r6/r7/reproduce_check.py and the cite-only readers. Dependencies MG-1099, MG-1113. Start after the experiments end. Acceptance: reproduce reports a byte-identical rules sha256 before and after on dev fixtures; no reader opens the working-tree path; then the file may merge into topic 3; spec names the tests for each."

## Context

- `tools/evidence/reproduce_track.h:16` defines `kReproductionRules = "docs/lab/paper/v2/reproduction-rules.md"`. `mg_evidence reproduce --track A|B|C` (`reproduce_track.cpp`, about line 350) writes `rules: { path, sha256 }` into its track document, hashing the working-tree file under the given root; a missing file gives `sha256: null`.
- Tests: `evidence.r7_reproduce` and `evidence.r7_reproduce_tracks` (`tests/r6/r7/repro_harness.cpp --case tracks`, registered in `tests/evidence/CMakeLists.txt`) run reproduce on a planted root.
- Cite-only readers (comments, rule text and JSON `rule`/`why` strings that name the path but never open it): `tests/core/CMakeLists.txt`, `tests/core_standalone/r7_note_identity_check.cpp`, `tests/fixtures/pins-manifest.json`, `tests/fixtures/runtime-pins/*/runtime.json` and `stats-pins/crt.json`, `tests/fixtures/runtime-pins/record.cmake`, `tests/r6/stats/r7/*`, `tests/support/runtime_pins.h`, `tools/evidence/equiv_*.h`, `tools/evidence/reproduce.h`, `tests/governance/CMakeLists.txt`, and `tools/repo_check/checks/track_b_runbook.cpp` (which checks that the Track B runbook links a file ending in `reproduction-rules.md` that resolves).
- Research's merge map (MG-1121) merges `v2/reproduction-rules.md` into topic 3 only after this feature.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, a reversible agent decision reported in the hand-back.

- Q: Where is the pin kept? → A: As constants beside `kReproductionRules` in `tools/evidence/reproduce_track.h` (`kReproductionRulesCommit`, `kReproductionRulesSha256`), the commit being the last commit that changed the file before research's merge; one place, reviewed with the code.
- Q: How does reproduce read a git object? → A: By running `git -C <root> show <commit>:<path>` as a child process (offline, local repository only); when the root is not a repository (planted test roots), the caller passes `--rules-file FILE`, whose bytes must hash to the pinned sha256.
- Q: Does adding `commit` to the `rules` object change the track document schema id? → A: Yes: `kReproduceTrackSchema` moves to its next version and `repro_harness.cpp` expects it; old documents stay valid under their old id. Recorded track documents are not rewritten.
- Q: Which test proves "byte-identical rules sha256 before and after"? → A: `evidence.r7_reproduce_tracks` gets the base value recorded once on the base commit as a constant in `repro_harness.cpp` and compares the new output with it.
- Q: Is the Track B runbook link changed here? → A: Only if research's merge removes the file; until then the link resolves unchanged; after the merge it points at the topic-3 locator, in research's merge change, and `docs.track_b_runbook` must pass in that change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Same rules hash before and after (Priority: P1)

Reproduction verdicts cite the rules they were judged under; the recorded sha256 must not change when the file's home changes.

**Independent Test**: run reproduce on the dev fixtures before and after; compare the `rules.sha256` fields.

**Acceptance Scenarios**:

1. **Given** the base commit, **When** reproduce runs on the dev fixtures, **Then** `rules.sha256` is recorded.
2. **Given** the change's commit, **When** reproduce runs on the same fixtures, **Then** `rules.sha256` is byte-identical and `rules` also names the pinned commit.

---

### User Story 2 - No working-tree read (Priority: P1)

After the change, reproduce reads the rules from the pinned git object, so research can merge the file.

**Independent Test**: delete or alter the working-tree file in a test root; reproduce still reports the pinned sha256.

**Acceptance Scenarios**:

1. **Given** a test root without `docs/lab/paper/v2/reproduction-rules.md`, **When** reproduce runs, **Then** `rules.sha256` equals the pin and the run passes.
2. **Given** a pin whose git object hashes differently from the recorded sha256, **When** reproduce runs, **Then** it fails with a validation error naming the pin.

---

### User Story 3 - Cite-only readers follow (Priority: P2)

Comments and rule strings that name the old path must stay true after the merge.

**Independent Test**: path search for `v2/reproduction-rules.md` after the change.

**Acceptance Scenarios**:

1. **Given** the change's commit, **When** the path is searched, **Then** every remaining hit is a cite-only reader that names the pinned commit (or the topic-3 locator) and none opens the file.
2. **Given** the Track B runbook check, **When** it runs, **Then** it passes with the runbook's rules link updated to a link that resolves.

### Edge Cases

- Frozen records and pinned JSON (`pins-manifest.json`, runtime pins) whose `rule`/`why` strings name the path: their bytes are pinned elsewhere; they are not edited, and the reader check lists them as cite-only.
- The rules file changes in research's merge (content edited, not only moved): the pin keeps the old bytes; any later rule change is a new pin by a new feature.
- The pinned commit object is absent from the repository (for example a shallow CI clone): reproduce fails with `evidence.validation.rules_pin` and a message saying the commit is not in the repository and that `--rules-file` may be given; it never falls back to the working-tree file. CI tests use planted roots with `--rules-file`.
- The planted test root in `repro_harness.cpp` has no git history: the test supplies the pinned bytes through `--rules-file FILE`, whose bytes must hash to the pinned sha256 (Clarifications).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence reproduce` MUST read the rules from a pinned source `{commit, path, sha256}` (git object at the commit) instead of the working-tree path, and MUST verify the sha256 before use.
- **FR-002**: The track document's `rules` object MUST keep `path` and `sha256` with byte-identical values before and after on the dev fixtures, and MUST add `commit`; the track schema id moves to its next version (Clarifications).
- **FR-003**: A pin whose bytes do not hash to the recorded sha256 MUST fail with exit code `kExitValidation` and a message naming the pin.
- **FR-004**: `tests/r6/r7/repro_harness.cpp --case tracks` MUST cover the pinned source (pass, mismatch fail, working-tree file absent).
- **FR-005**: No engineering reader MAY open `docs/lab/paper/v2/reproduction-rules.md` from the working tree after the change; cite-only readers are listed in a reader table.
- **FR-006**: Frozen and pinned files MUST NOT be edited; their cite-only path strings are listed, not rewritten.
- **FR-007**: The feature MUST NOT edit the rules text; research merges it into topic 3 after this feature.
- **FR-008**: All checks MUST run offline and never read `out/` or the sealed holdout.
- **FR-009**: The spec and tasks MUST name the test for each acceptance item.

### Test map

| Acceptance item | Test |
|---|---|
| Rules sha256 byte-identical (SC-001) | `evidence.r7_reproduce_tracks` (compares `rules.sha256` with the recorded base value) |
| Pinned source, mismatch and absent-file cases (SC-002) | `evidence.r7_reproduce_tracks` (new cases), `evidence.r7_reproduce` unchanged |
| No working-tree read (SC-003) | new `governance.r8_reproduce_rules_readers` (path search; only cite-only readers remain) |
| Runbook link resolves (SC-004) | `docs.track_b_runbook` |

### Key Entities

- **Rules pin**: `{ commit, path, sha256 }` for `reproduction-rules.md`.
- **Cite-only reader**: a file naming the path without opening it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `rules.sha256` differs by 0 bytes before and after on the dev fixtures.
- **SC-002**: The 3 pin cases (pass, mismatch, absent file) behave as specified.
- **SC-003**: 0 working-tree opens of the rules path.
- **SC-004**: The Track B runbook check passes.

## Assumptions

- MG-1113's resource-move procedure (pins and reader tables) is recorded before implement.
- Order: this feature lands and is gated first; only then may research's merge (MG-1121) move `v2/reproduction-rules.md` into topic 3 (plan entry: "then the file may merge into topic 3").
- Dev fixtures only; no run of record is touched.
- Ledger binding and status for Round 8 ids live on `round8/integ`; this spec edits no ledger.
