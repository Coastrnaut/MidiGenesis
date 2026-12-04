# Feature Specification: MG-650 Claims-code alignment: README, guides and spec text

**Feature Branch**: `feat/mg-650-claims-alignment` (spec directory `650-mg-650-claims-code-alignment-readme-guides-and-spec-tex`)

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-650 (R6-247) Claims-code alignment: README, guides and spec text. Why: theme T32 (Claims-code alignment); informs paper reasons C16-R1, C20-R1, C10-R1 (inventory.md; moves no claim reason). Who: the engineering lead, feature agents and the research lead. Behaviour: the README, the engine guide and the genre-specialist spec say what main does, and the README status cannot drift from the ledger unnoticed. Acceptance: governance.r6_readme_status fails on a planted README with a stale round or count and passes on the updated one; the README loopback sentence names only the triggers probeAllowed allows; engines.md no longer says platform-independent without the same-build scope; spec 215 carries the soft-range amendment with commit a7b6f391; tests named here pass. Failure that must be detectable: a listed statement still disagrees with the code, or the README status check misses a planted stale count."

## Background

The RP-168 claims-versus-code audit (docs/lab/eng-support/claims-code-delta.md) found four user-facing statements
that no longer match what main does:

- **N6** - the README status paragraph still names Round 4 as the active, pending round with 610 cumulative records,
  while the ledger holds 643 records and Round 5 is complete.
- **N8** - the README says networking is off until a mode is chosen, while the studio runs a loopback-only probe for
  a local model server when the AI settings open, before any acceptance.
- **N5** - the engines guide calls the randomness "platform-independent" and the MIDI byte-identical, while several
  generators use floating-point library functions whose results can differ between compilers.
- **Mismatch item 5** - the genre-specialist spec (MG-215) still defines the tempo target as met or missed by a hard
  range, while the code has used soft ranges with a graded penalty since commit a7b6f391.

The audit rows belong to inventory gap G13 (paper text vs code drift; docs/lab/round6/inventory.md).
This feature corrects the four statements and adds one automated check per statement, so a future change to the code
or the ledger that makes a statement false again fails a named test.

## Clarifications

### Session 2026-12-04

- Q: Should a cross-compiler test replace scoping the determinism claim? → A: Scoping now; the cross-compiler hash comparison is mismatch item 16 and stays with the E01 census, so this feature changes no build.
- Q: May a historical (gated) spec be edited? → A: Only an appended amendment note with the commit; the original text stays readable. Under the Round 6 process rules the note is the appended file `specs/215-mg-215-genre-specialist/amendments/001.md`, and the gated `spec.md` stays byte-identical.
- Q: Who owns the README wording? → A: This feature; the paper text is the research lead's.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - README round status cannot drift from the ledger (Priority: P1)

A reader of the README (owner, research lead, outside visitor) sees the active round and the cumulative record count
that the execution ledger actually holds. When a later round is activated or records are appended and the README is
not updated, the governance suite fails and names the stale value.

**Why this priority**: the README is the first page anyone reads; a stale round status misreports the state of the
whole project (N6), and it already drifted once unnoticed.

**Independent Test**: run `governance.r6_readme_status` on the repository (passes) and on planted README copies with a
stale round name or a stale record count (each fails and names the stale value).

**Acceptance Scenarios**:

1. **Given** the updated README and the current ledger, **When** `governance.r6_readme_status` runs, **Then** it exits
   0 and reports the round name and record count it compared.
2. **Given** a planted README copy whose status names an earlier round (for example "Round 4"), **When** the check
   runs on it, **Then** it exits non-zero and names the expected and the found round.
3. **Given** a planted README copy whose status states a stale record count (for example 610), **When** the check runs
   on it, **Then** it exits non-zero and names the expected and the found count.
4. **Given** a planted README copy whose machine-readable status markers are missing, **When** the check runs on it,
   **Then** it exits non-zero (a missing status never passes).
5. **Given** a planted ledger copy with one more round or more records than the README states, **When** the check runs
   against the real README, **Then** it exits non-zero.

---

### User Story 2 - README network sentence matches the local-detection policy (Priority: P1)

A privacy-conscious user reads in the README exactly when the studio may contact anything: a plain launch contacts
nothing, opening the AI settings checks only this computer (a loopback probe for a local model server), and nothing
leaves the computer without an explicit choice. The sentence names only the triggers the studio's local-detection
policy allows.

**Why this priority**: an overstated privacy promise (N8) is a user-visible inaccuracy about network behaviour.

**Independent Test**: run `docs.r6_readme_loopback_wording` on the repository (passes), on a planted README with the
old "networking is off until you choose a mode" sentence (fails), and on a planted policy source that allows a probe
on a plain launch (fails).

**Acceptance Scenarios**:

1. **Given** the updated README and the current local-detection policy, **When** `docs.r6_readme_loopback_wording`
   runs, **Then** it exits 0 and lists each trigger with its policy class (never, always, after acceptance) and the
   README phrase that states it.
2. **Given** a README that still says networking is off until a mode is chosen, **When** the check runs, **Then** it
   exits non-zero naming the stale phrase.
3. **Given** a policy source in which a plain launch is allowed to probe, **When** the check runs against the README
   that says a plain launch contacts nothing, **Then** it exits non-zero naming the trigger.
4. **Given** a policy source with a trigger the README does not state, **When** the check runs, **Then** it exits
   non-zero naming the unstated trigger.
5. **Given** a README that drops the "no outbound connection" statement, **When** the check runs, **Then** it exits
   non-zero.

---

### User Story 3 - Engine guide scopes determinism to the same build (Priority: P2)

A developer or researcher reading the engines guide learns that the same request and seed give byte-identical MIDI
with the same build (compiler version, flags, floating-point mode), that MIDI from a different build is not claimed
identical because some generators use floating-point library functions, and where cross-compiler results are
tracked (the Round 6 E01 determinism census and mismatch item 16).

**Why this priority**: the claim feeds paper reason C20-R1 and the Round 6 cross-compiler work (N5); it is a wording
scope, not a behaviour change.

**Independent Test**: run `docs.r6_engines_determinism_scope` on the repository (passes) and on a planted guide that
still says "platform-independent" without the same-build scope (fails).

**Acceptance Scenarios**:

1. **Given** the updated engines guide and generators that use floating-point library functions, **When**
   `docs.r6_engines_determinism_scope` runs, **Then** it exits 0 and reports the number of generator files that use
   such functions.
2. **Given** a planted guide whose determinism section says "platform-independent" in a bullet without the same-build
   scope, **When** the check runs, **Then** it exits non-zero.
3. **Given** a planted guide that drops the pointer to the E01 census or to mismatch item 16, **When** the check runs,
   **Then** it exits non-zero.
4. **Given** a planted guide whose byte-identical claim is not scoped to the same build, **When** the check runs,
   **Then** it exits non-zero.

---

### User Story 4 - Genre-specialist spec records the soft ranges (Priority: P2)

A reader of the MG-215 specification finds, next to the original hard-range definition (kept unchanged and readable),
an appended amendment that states the soft ranges as main implements them since commit a7b6f391: the deviation
outside a range, the graded penalty that reaches a full target at 25% outside, the info-versus-warning band at 10%,
and the ranking credit a missed range target keeps.

**Why this priority**: mismatch item 5 (paper reason C16-R1); the code is already fixed, only the specification lags.

**Independent Test**: run `docs.r6_spec215_soft_tempo` on the repository (passes), on a planted amendment without the
commit (fails), and on a planted amendment whose stated thresholds differ from the code constants (fails).

**Acceptance Scenarios**:

1. **Given** the amendment and the current code constants, **When** `docs.r6_spec215_soft_tempo` runs, **Then** it
   exits 0 and reports the commit and the two thresholds it matched.
2. **Given** an amendment that omits commit a7b6f391, **When** the check runs, **Then** it exits non-zero.
3. **Given** an amendment whose stated penalty or warning threshold differs from the code, **When** the check runs,
   **Then** it exits non-zero naming the threshold.
4. **Given** a specification whose original tempo definition was removed or rewritten, **When** the check runs,
   **Then** it exits non-zero (the historical text stays readable).
5. **Given** no amendment file, **When** the check runs, **Then** it exits non-zero.

### Edge Cases

- A ledger that declares no `roundN` section beyond Round 1: the expected round is Round 1.
- Round 6 activation (MG-644) appends records and a `round6` section: the README check then fails until the README
  status is updated; this is the intended drift signal, stated in the plan's Known issues for the lead.
- The README mentions earlier rounds by name elsewhere (feature list, history): only the marked status values and the
  per-round breakdown inside the Status section are compared, so mentions outside the Status section never fail the
  check.
- The policy source changes formatting (comments, ordering of cases): the check classifies each trigger by its case
  result, not by line number.
- Pass counts change with every recorded feature: the README status check compares only the round name and the record
  count, so recording a feature never breaks it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The README status paragraph MUST state the active (latest declared) round and the cumulative record
  count of `.autonomy/ledger.json`, each behind a machine-readable status marker, plus the per-round breakdown.
- **FR-002**: `governance.r6_readme_status` MUST compare the README round name and record count with the ledger and
  exit non-zero, naming expected and found values, on any mismatch or missing marker.
- **FR-003**: The check MUST include a self-test that plants a stale round, a stale count, missing markers and a
  ledger with an extra round into temporary copies and confirms that each is rejected; the registered test passes only
  when the real check passes and every planted case is rejected.
- **FR-004**: The README "not done" table MUST no longer list Round 4 as still being implemented; it states the Round 5
  completion and that Round 6 is planned but not active until its bootstrap.
- **FR-005**: The README network sentence MUST state that no outbound connection is made by default, that a plain
  launch contacts nothing, and that opening the AI settings checks only this computer; the stale "networking is off
  until you choose a mode" phrase MUST be gone.
- **FR-006**: `docs.r6_readme_loopback_wording` MUST read the local-detection trigger policy from the studio source,
  classify every trigger (never, always, after acceptance) and fail when the README states a class the policy does not
  have, when a trigger is unstated, or when the stale phrase or the "no outbound connection" statement is wrong;
  it MUST include planted negative cases.
- **FR-007**: The engines guide MUST scope byte-identical MIDI to the same build (compiler version, flags,
  floating-point mode), MUST NOT call the randomness or output "platform-independent" without that scope, and MUST
  point to the E01 determinism census and to mismatch item 16 for cross-compiler results.
- **FR-008**: `docs.r6_engines_determinism_scope` MUST fail on any of the FR-007 violations whenever generator sources
  use floating-point library functions, and MUST include planted negative cases.
- **FR-009**: The MG-215 specification MUST gain an appended amendment, in its spec directory as
  `amendments/001.md` (Round 6 rule: a gated spec stays byte-identical), that states the soft ranges with commit
  a7b6f391; `spec.md` itself stays unchanged.
- **FR-010**: `docs.r6_spec215_soft_tempo` MUST check that the amendment exists, names the commit, states the penalty
  and warning thresholds equal to the code constants, and that the original tempo definition is still present; it MUST
  include planted negative cases.
- **FR-011**: All four checks MUST run offline, read files only, use `python -I`, and be registered as CTests in the
  Release suite; no product source, C++ or build-target change is made, so the Qt-free core is untouched.
- **FR-012**: An evidence file `.autonomy/evidence/MG-650/claims-docs-check.json` MUST record, per check, the command,
  exit code, log sha256 and the revision.
- **FR-013**: The feature MUST NOT contact any provider, change offline or network behaviour, change any build
  configuration or spend money (0 USD); cross-compiler hash comparison stays with the E01 census (mismatch item 16).
- **FR-014**: The README wording is owned by this feature; nothing under docs/lab/paper/ is edited.

### Key Entities

- **README status markers**: the round name and record count values the check compares with the ledger.
- **Trigger policy class**: for each local-detection trigger, never / always / after acceptance, with the README
  phrase that states it.
- **Determinism scope statement**: the guide bullet that ties byte-identical MIDI to the same build and points to E01
  and mismatch item 16.
- **Spec amendment**: an appended, dated file in a spec directory that states a later change with its commit, leaving
  the gated spec readable and unchanged.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 named tests pass on the feature branch, and `ctest -N` with the feature's regex lists exactly 4
  tests.
- **SC-002**: Every planted negative case of each check (at least 4 for the README status, 4 for the loopback wording,
  3 for the determinism scope, 4 for the spec amendment) is rejected: 0 planted cases accepted.
- **SC-003**: The four RP-168 statements (N5, N6, N8, item 5) each have 0 remaining disagreements with the code or
  ledger, as reported by the four checks.
- **SC-004**: The existing governance and docs suites stay green (0 new failures).
- **SC-005**: 0 product source files and 0 outbound connections; each check finishes in under 10 seconds.

## Assumptions

- The latest declared round is the highest `roundN` section of the ledger (Round 1 when none); the record count is
  the number of ledger feature records, whatever their state (pass, pending, blocked).
- Round 6 is planned (docs/lab/engineering/rounds/round6/round6-plan.md) but not declared in the ledger at the time of
  this feature; its bootstrap (MG-644) updates the README status when it declares Round 6.
- The paper text (docs/lab/paper/) is out of scope; the research lead owns it.
- Spec 215 is gated; under the Round 6 process rules its amendment goes into `specs/215-mg-215-genre-specialist/amendments/001.md`.
