# Feature Specification: MG-612 Round 5 tooling bootstrap

**Feature Branch**: `feat/mg-612-round5-bootstrap` (spec directory `612-mg-612-round-5-tooling-bootstrap`)

**Created**: 2026-12-02

**Status**: Draft

**Input**: User description: "MG-612 Round 5 tooling bootstrap: Archive the Round 4 plan, make the Round 5 plan active, extend the ledger (`extend --round 5`), Spec Kit binding, migration audit, evidence index, owner review, handoff and final reconciliation scope to MG-612..MG-643. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: All 611 prior records unchanged; 32 new pending records; every governance check green. Preserve existing functionality and approved Round 4 decisions. Lead constraints: the agent never writes .autonomy/ledger.json (the lead serializes ledger writes); the extend command is implemented and tested against fixture copies only and must pass before (611 records) and after (643 records, simulated) the extend; do not touch CLAUDE.md, docs/round2-owner-review.md, docs/guides/feature-evidence.md."

## Background

The owner approved Round 5 (full songs and albums with Claude and Qwen) with the standalone plan
`docs/round5/round5-plan.md`: 32 features MG-612..MG-643 in the entry format of the earlier AutoCreator plans
(heading, one dependency/slug/scope/acceptance line, eight Spec Kit prompts, post-gate line). Round 4 ended with
611 ledger records (609 pass, 2 owner-held blocked: MG-010 and MG-135): the 29 original Round 4 records
(MG-582..MG-610, appended by `ledger.py extend --round 4`) plus the owner amendment MG-611 (appended by
`ledger.py amend-round4`). MG-582 performed the Round 4 migration as tooling (archive, active plan, extend command
with provenance manifest, migration audit, round-scoped checkers); this feature does the same for Round 5, so the
lead can apply the ledger extension with one command and every governance check stays green before and after it.
The ledger write itself is done by the lead, not by this feature.

## Clarifications

### Session 2026-12-02

Autonomous run (lead rule): documented reversible defaults, not owner approvals. No owner blocker identified; the
owner approved Round 5 in chat ("approve round 5") and the plan names `extend --round 5` in MG-612's scope.

- Q: In which order do the lead's steps happen? → A: As for Round 4: merge this feature into main (611 records, Round 5 planned), then run `ledger.py extend --round 5` on the committed repository ledger, regenerate the evidence index, owner review and final reconciliation report, commit, then gate and record MG-612 like any feature. Every check passes in both ledger states except generated-file freshness checks between the extend and the regeneration.
- Q: What is the Round 5 baseline? → A: The 611 records MG-001..MG-611 (Round 4 including its owner amendment). The round5 block declares baseline_count 611 and new_count 32 (cumulative 643); the MG-611 amendment is part of the baseline and no longer widens the declared scope once `round5` is declared.
- Q: Which plan documents do the Round 4 checks read after the activation? → A: The Round 4 plan moves byte-identical to `docs/archive/autocreator-round4.md`; every Round 4 check (Round 4 migration audit, Round 4 final reconciliation summary, Round 4 research checks) reads it there when it exists and reads the active `autocreator.md` otherwise (older fixtures). The ledger's existing `round4` block (which names `autocreator.md` as its plan, a historical fact) is never rewritten.
- Q: Which real-validation sub-gate does Round 5 declare? → A: MG-642 "Real song production check": a real Claude and local Qwen song (and album) production run within a new owner spend cap; it stays pending (and the lead may block it) until the owner sets the cap. Reversible lead default; the manifest and the constant change together.
- Q: What do the generated reports show before the extend? → A: Exactly what they show today: the owner review title, the evidence index layout and the final reconciliation change only once the ledger declares `round5`; before that, MG-612..MG-643 are reported as planned, not appended.
- Q: The Round 4 owner checks and handoff (docs/round4/handoff.md) — what scope? → A: The Round 4 handoff covers MG-582..MG-611; Round 5 records after it are information lines, as Round 4 records were for the Round 3 handoff. A Round 5 handoff document is MG-643's work, not this feature's.
- Q: May `ledger.py amend-round4` still append a Round 4 owner amendment once `round5` is declared? → A: No. Once `round5` is declared the Round 4 amendment list is frozen (MG-611 is in the Round 5 baseline); `amend-round4` is refused with a message naming `round5`. Round 5 owner amendments, if any, are a later feature's work.
- Q: Which revision is the archive's source, given the owner plan commit 37ce0575 landed after 9c033419? → A: 9c033419 (the plan revision named by the lead); `autocreator.md` is the same blob at 9c033419 and 37ce0575, so the archive check uses 9c033419. The active Round 5 entries are built from the owner plan at 37ce0575 or later (the version on this branch) and the Round 5 audit compares against whatever `docs/round5/round5-plan.md` holds, so later owner wording edits surface as audit failures until regenerated.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Round 5 becomes the active plan without losing Round 4 (Priority: P1)

The lead and every Round 5 agent read `autocreator.md` as the active specification. It must now describe Round 5
(owner decisions, baseline, design principles, the cumulative rules still in force, gate targets, the feature index
and the 32 executable entries), while the complete Round 4 plan (including the MG-611 amendment) stays available,
byte for byte, in the archive.

**Why this priority**: Every Round 5 feature reads the active plan; every Round 4 checker reads Round 4 text. If
either is lost or altered, later work loses its authority.

**Independent Test**: Compare the archive with the Round 4 plan at the plan revision (identical bytes); parse the
active plan and find exactly MG-612..MG-643 with entries equal to `docs/round5/round5-plan.md`.

**Acceptance Scenarios**:

1. **Given** the repository after this feature, **When** `docs/archive/autocreator-round4.md` is compared with `autocreator.md` at the Round 4 plan revision (9c033419), **Then** the bytes are identical.
2. **Given** the active `autocreator.md`, **When** its feature entries are parsed, **Then** it defines exactly 32 IDs MG-612..MG-643, each once, in order, each with a dependency/slug/scope/acceptance line and a prompt block, matching the owner's Round 5 plan entry by entry after heading-separator normalization.
3. **Given** the five plan documents (round 1..4 archives plus the active plan), **When** they are concatenated, **Then** they define MG-001..MG-643 exactly once each, each in its own document's range.

---

### User Story 2 - The lead extends the ledger with one safe command (Priority: P1)

The lead runs `ledger.py extend --round 5`, which appends the 32 Round 5 records as pending records, with
predecessors, slugs, spec paths and the real-validation sub-gate taken from the active plan, and declares a
`round5` block. It never alters an existing record and refuses to run twice. `extend --round 4` keeps its historical
behaviour for fixture ledgers.

**Why this priority**: The acceptance ("All 611 prior records unchanged; 32 new pending records") is delivered by
this command.

**Independent Test**: Run the command against a temporary copy of the live ledger: 611 → 643 records, the first 611
serialize identically, a second run is refused, planted defects are refused without writing.

**Acceptance Scenarios**:

1. **Given** a copy of the 611-record ledger, **When** the extend runs, **Then** the copy holds 643 records, the first 611 are canonically identical to before, the 32 new ones are `pending` with no checks, evidence or source revision, and the ledger declares `round5` with baseline 611 and new count 32.
2. **Given** an already-extended copy, **When** the extend runs again, **Then** it exits non-zero, writes nothing and says the round was already appended.
3. **Given** a plan with a duplicated, missing or out-of-order Round 5 ID, an unknown or later predecessor, a missing dependency line, or a record that differs from the committed manifest `docs/round5/ledger-append.json`, **When** the extend runs, **Then** it exits non-zero, names the problem and writes nothing.
4. **Given** a ledger without `round4` or without the MG-611 amendment record (prior ledger not MG-001..MG-611), **When** `extend --round 5` runs, **Then** it is refused.
5. **Given** `--dry-run`, **Then** it prints what it would append and writes nothing.

---

### User Story 3 - Every governance check stays green before and after the extend (Priority: P1)

The ledger validator, the Round 3, Round 4 and new Round 5 migration audits, the final reconciliation, the
handoff checker, the release readiness gate, the evidence index, the owner review and the research register pass
on the current 611-record ledger and on a 643-record ledger produced by the extend on a temporary copy.

**Independent Test**: Run each checker on the live repository; run the extend on a copy and run the checkers
against that copy.

**Acceptance Scenarios**:

1. **Given** the live 611-record ledger, **When** `ledger.py validate` runs, **Then** it passes and treats MG-612..MG-643 as planned but not appended.
2. **Given** the extended copy, **When** the validator, the Round 3/4/5 migration audits, the final reconciliation and the handoff check run against it, **Then** each passes; the final reconciliation reports scope MG-001..MG-643 with per-round counts (136, 165, 280, 30, 32).
3. **Given** a 611-record ledger declaring `round5`, or a 643-record ledger without it, **When** the validator runs, **Then** it fails.

---

### User Story 4 - Round 5 features bind to Spec Kit before and after the extend (Priority: P2)

`python -I scripts/speckit_feature.py MG-6xx` yields `specs/NNN-<slug>`, the path the extend writes into the record.

**Acceptance Scenarios**:

1. **Given** the 611-record ledger, **When** MG-613 is looked up, **Then** it resolves from the active plan to `specs/613-mg-613-song-craft-research-register`.
2. **Given** an ID in neither the ledger nor any plan, **Then** binding exits 2 and writes nothing.

---

### User Story 5 - Prior records stay provably unchanged after the extend (Priority: P2)

A Round 5 migration audit proves the first 611 records match the ledger at the extend's baseline revision (with
the earlier audits' allowances for legitimate later progress) and reproduce its digest, and the 32 appended
records match the manifest and active plan in their identity fields.

**Acceptance Scenarios**:

1. **Given** the extended copy, **When** the Round 5 audit runs, **Then** it reports 611 historical records unchanged and 32 Round 5 records matching manifest and plan.
2. **Given** an extended copy with a historical record's scope edited, a status reset, a re-appended record, Round 5 identity drift or a tampered round5 block, **When** the audit runs, **Then** it fails and names the ID or field.

### Edge Cases

- The lead records gates between this feature's merge and the extend: the extend works on whatever 611 records exist.
- The extend on an uncommitted repository ledger is refused; temporary copies name their baseline with `--baseline-rev`.
- The owner plan uses `#### MG-xxx - Title` headings; the active plan uses the cumulative em dash; the binding tool accepts both.
- The owner plan is edited (wording) after this feature merges: the Round 5 audit fails until the active plan and manifest are regenerated (drift is never silent); entries are compared verbatim after separator normalization.
- Round 4 checks run after the activation: they read the Round 4 archive and ignore Round 5 records (information only).
- Git history unavailable (shallow clone): audits fail naming the revision.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `docs/archive/autocreator-round4.md` MUST be byte-identical (after newline normalization) to `autocreator.md` at the Round 4 plan revision 9c033419.
- **FR-002**: The active `autocreator.md` MUST be the Round 5 specification in the cumulative format: title, revision line, intro with baseline counts (609 pass, 2 blocked of 611 at 9c033419) and links to the Round 1..4 archives; sections 1 mission and owner decisions, 2 baseline, 3 design principles, 4 cumulative rules in force (Round 4 list plus Round 4 additions), 5 gate targets and execution order, 6 ordered feature index with phase table, 7 the 32 entries.
- **FR-003**: The 32 entries (heading, dependency line, prompt block, post-gate line, phase) MUST equal `docs/round5/round5-plan.md` after normalizing the heading separator to the em dash.
- **FR-004**: `scripts/ledger.py` MUST read the cumulative plan from the round 1..4 archives plus the active plan (the Round 4 archive only when present).
- **FR-005**: The validator MUST accept a ledger whose IDs are exactly the plan's first N IDs where N is the cumulative count of its newest round block (owner amendments widen N only while `round4` is the newest block); records beyond or short of N fail.
- **FR-006**: `ledger.py extend --round 5` MUST append the 32 plan entries after MG-611 as pending records with the same field set as earlier appends, a real-validation sub-gate for MG-642, spec paths `specs/NNN-<slug>`, and a `round5` block (baseline revision, counts 611/32, plan, historical plan `docs/archive/autocreator-round4.md`, manifest `docs/round5/ledger-append.json`, owner plan, prior-record digest, scope note). `--dry-run`, `--baseline-rev`, `--manifest`, `--write-manifest` and `--check-manifest` work as for Round 4. `extend --round 4` keeps its behaviour; other rounds are refused (exit 2).
- **FR-007**: The extend MUST refuse (exit 1, nothing written) on an existing `round5` block or Round 5 ID, prior records not MG-001..MG-611, missing `round4` declaration, ID/predecessor/dependency-line defects, manifest drift, validator failure, or (repository ledger only) uncommitted ledger changes.
- **FR-007a**: `ledger.py amend-round4` MUST refuse once the ledger declares `round5`.
- **FR-008**: The extend MUST never alter any existing record (canonical JSON equal before and after) and writes atomically.
- **FR-009**: A Round 5 migration audit `scripts/round5_migration_check.py check` MUST verify FR-001..FR-003, the manifest against the plan, and the ledger pre-extend (611, no round5) and extended (round5 valid, prior records vs baseline revision with allowances, digest reproduced, Round 5 identity fields equal manifest and plan). Output ends `round5 migration: OK` or `round5 migration: FAILED (N problems)`; exit 0/1/2.
- **FR-010**: The Round 4 and Round 3 migration audits MUST keep passing: the Round 4 audit reads the Round 4 plan from the archive when present and audits MG-001..MG-611 only; records after MG-611 are accepted only when the ledger declares `round5`.
- **FR-011**: `scripts/final_reconcile.py` MUST take Round 4 definitions from the Round 4 archive when present and the active plan as the Round 5 plan; with `round5` declared the scope is MG-001..MG-643 with a round-5 spec-directory count; without it, Round 5 planned IDs are reported as planned, never as errors.
- **FR-012**: `scripts/handoff_check.py` MUST check the Round 4 handoff only for MG-582..MG-611; later records are information lines.
- **FR-013**: The owner review title MUST read "Rounds 1–4" until `round5` is declared and "Rounds 1–5" after; the evidence index per-round table includes Round 5 once declared (Round 4 counted 582..611). Neither generated file changes before the extend.
- **FR-014**: `release_readiness.py`, `research_check.py` and `speckit_feature.py` MUST be scoped so Round 5 IDs are known (research sources may inform MG-612..MG-643) and Round 4 areas keep MG-582..MG-611.
- **FR-015**: Negative tests registered in CTest MUST cover: extend round 5 never alters a record, refuses re-append, defects and manifest drift, dry-run writes nothing; validator scope with round5; Round 5 audit planted defects; Round 4 audit after activation; final reconciliation and handoff in both ledger states.
- **FR-016**: A migration note `docs/round5/migration.md` MUST describe the activation, the lead's command sequence and the audit.

### Non-Functional Requirements

- **NFR-001**: Standard library Python only; offline; no network or provider calls.
- **NFR-002**: This feature never writes `.autonomy/ledger.json`; the extend writes only the ledger it is pointed at.
- **NFR-003**: New tests finish within 600 s each; checkers within their existing CTest timeouts.
- **NFR-004**: No co-author or AI attribution and none of the repository's forbidden words.
- **NFR-005**: No user-profile paths, keys or e-mail addresses in new docs, logs or evidence (repository hygiene tests apply).

### Non-Goals

- Running the extend on the repository ledger (lead).
- Implementing any Round 5 product feature (MG-613..MG-643) or the Round 5 handoff document (MG-643).
- Editing CLAUDE.md, the owner review, the evidence index, prior specs, records or evidence.

### Key Entities

- **Plan document**: five markdown files owning ranges 1-136, 137-301, 302-581, 582-611, 612-643.
- **Ledger record**: identity fields (id, name, phase, predecessors, slug, spec_path, scope, acceptance) and progress fields; owned by the lead.
- **Round block**: `round2`..`round5` declarations: baseline, counts, plans, manifest, digest.
- **Provenance manifest**: immutable copy of the appended records as first written.

## Success Criteria *(mandatory)*

- **SC-001**: 611 of 611 prior records are canonically identical before and after the simulated extend.
- **SC-002**: The simulated extend appends exactly 32 pending records MG-612..MG-643; a second run appends 0.
- **SC-003**: 100% of the build-independent governance and docs checks pass on the repository; the ledger-dependent checkers also pass against the simulated 643-record ledger.
- **SC-004**: Every planted defect in the negative suites is detected (0 missed).
- **SC-005**: The archived Round 4 plan differs from its source in 0 bytes.

## Assumptions

- The owner's heading separator (`-`) is presentation; the active plan uses the em dash; `docs/round5/round5-plan.md` stays as written.
- MG-642 is the only Round 5 real-validation sub-gate (default, reversible by the lead before the extend).
- New records use `next_action` "bind feature and execute actual SpecKit workflow"; the extend leaves `current` unchanged.
- Each Round 5 entry's dependency names the previous ID (MG-612 depends on MG-611), so predecessors are known.
- Checks that need built binaries (docs.check, workspace oracles) are outside this feature; in a slot without built binaries they fail for environmental reasons only.
