# Feature Specification: MG-582 Round 4 tooling bootstrap

**Feature Branch**: `worktree-agent-ab4a9f448d2cc5386` (spec directory `582-mg-582-round-4-tooling-bootstrap`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-582 Round 4 tooling bootstrap: Archive the Round 3 plan, make the Round 4 plan active, extend the ledger, Spec Kit binding, migration audit, evidence index, owner review and final reconciliation scope to MG-582..MG-610. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: All 581 prior records unchanged; 29 new pending records; every governance check green. Preserve existing functionality and approved Round 3 decisions. Lead constraints: the agent never writes .autonomy/ledger.json (the lead serializes ledger writes); the extend command is implemented and tested against fixture copies only and must pass before (581 records) and after (610 records, simulated) the extend; do not touch CLAUDE.md, docs/round2-owner-review.md, docs/guides/feature-evidence.md."

## Background

The owner started Round 4 (AI-first studio) on 2026-12-01 with the standalone plan `docs/round4/round4-plan.md`:
29 features MG-582..MG-610 in the entry format of the Round 3 AutoCreator section 9 (heading, one
dependency/slug/scope/acceptance line, eight Spec Kit prompts, post-gate line). Round 3 ended with 581 ledger
records (579 pass, 2 owner-held blocked). The Round 3 activation (owner commit `e637254`) archived the previous plan,
replaced the root `autocreator.md` and appended records with a provenance manifest; MG-578 then audited that
migration with `scripts/round3_migration_check.py`. This feature performs the equivalent migration for Round 4
as tooling, so that the lead can apply the ledger extension with one command, and every governance check stays
green before and after that command. Unlike Round 3, the ledger write itself is done by the lead, not by this
feature.

## Clarifications

### Session 2026-12-01

Autonomous run (lead rule): documented reversible defaults, not owner approvals. No owner blocker identified; the
owner already authorized Round 4 and its ledger extension in chat on 2026-12-01.

- Q: In which order do the lead's steps happen, given that MG-582 can only be recorded once it is in the ledger? → A: Merge this feature into main (581 records, Round 4 planned), commit, then run `ledger.py extend --round 4` on the committed repository ledger, regenerate the evidence index, owner review and final reconciliation report, commit, then gate and record MG-582 like any feature. All checks pass at each step except the generated-file freshness checks between the extend and the regeneration.
- Q: What does the Round 4 audit compare the 581 prior records against after the extend? → A: The ledger at the `round4.baseline_revision` (HEAD when the extend ran; the extend refuses an uncommitted repository ledger), whose first 581 records must reproduce `round4.baseline_records_sha256`; later differences use the Round 3 audit's allowance rules (state change with strictly extended evidence, newer descending gate, annotation-only fields, MG-301 progress, owner re-freeze). Round 4 records are compared with the manifest and plan on identity fields only, so their progress is allowed.
- Q: How does the extend obtain its baseline revision for a temporary copy that is not the repository ledger? → A: `--baseline-rev REV` (default HEAD); the uncommitted-ledger refusal applies only when the target is the repository ledger. Tests pass a temporary copy through `MG_LEDGER_PATH`.
- Q: Which documents does the Round 3 audit read once Round 3 is archived? → A: The round 1, round 2 and round 3 archives only (MG-001..MG-581); the active plan belongs to the Round 4 audit. Its activation and manifest checks are unchanged.
- Q: What do the generated reports show before the extend? → A: Exactly what they show today (no regeneration needed when this feature merges): the owner review title and the evidence index layout change only once the ledger declares `round4`; the final reconciliation (MG-580 scope) reports MG-582..MG-610 as planned, not appended.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Round 4 becomes the active plan without losing Round 3 (Priority: P1)

The lead and every later Round 4 agent read `autocreator.md` as the active specification. It must now describe
Round 4 (owner decisions, baseline, design principles, the cumulative rules still in force, the feature index and
the 29 executable entries), while the complete Round 3 plan stays available, byte for byte, in the archive.

**Why this priority**: Every Round 4 feature reads the active plan; every Round 3 checker reads Round 3 text. If
either is lost or altered, all later work loses its authority.

**Independent Test**: Compare the archive with the Round 3 plan at the plan commit (identical bytes); parse the
active plan and find exactly MG-582..MG-610 with dependency lines equal to `docs/round4/round4-plan.md`.

**Acceptance Scenarios**:

1. **Given** the repository after this feature, **When** `docs/archive/autocreator-round3.md` is compared with `autocreator.md` at the Round 3 plan revision, **Then** the bytes are identical.
2. **Given** the active `autocreator.md`, **When** its feature entries are parsed, **Then** it defines exactly 29 IDs MG-582..MG-610, each once, in order, each with a dependency/slug/scope/acceptance line and a Spec Kit prompt block, matching the owner's Round 4 plan entry by entry.
3. **Given** the four plan documents (round 1, 2 and 3 archives plus the active plan), **When** they are concatenated, **Then** they define MG-001..MG-610 exactly once each, each in its own document's range.

---

### User Story 2 - The lead extends the ledger with one safe command (Priority: P1)

The lead runs one command that appends the 29 Round 4 records as pending records, with predecessors, slugs, spec
paths and real-validation sub-gates taken from the active plan, and declares a `round4` block like `round3`. The
command never alters an existing record and refuses to run twice.

**Why this priority**: The acceptance of MG-582 ("All 581 prior records unchanged; 29 new pending records") is
delivered by this command; the lead serializes ledger writes, so the command must be safe by construction.

**Independent Test**: Run the command against a temporary copy of the live ledger: the copy grows from 581 to 610
records, the first 581 records serialize identically, a second run is refused, and planted defects (duplicate or
unordered plan IDs, unknown predecessor, manifest drift, existing round4 block) are refused without writing.

**Acceptance Scenarios**:

1. **Given** a copy of the 581-record ledger, **When** the extend command runs, **Then** the copy holds 610 records, the first 581 are canonically identical to before, the 29 new ones are `pending` with no checks, evidence or source revision, and the ledger declares `round4` with baseline 581 and new count 29.
2. **Given** a copy that is already extended, **When** the extend command runs again, **Then** it exits non-zero, writes nothing and says the round was already appended.
3. **Given** a plan with a duplicated, missing or out-of-order Round 4 ID, an unknown or later predecessor, or a record that differs from the committed provenance manifest, **When** the extend command runs, **Then** it exits non-zero, names the ID and writes nothing.
4. **Given** the dry-run option, **When** the command runs, **Then** it prints what it would append and writes nothing.

---

### User Story 3 - Every governance check stays green before and after the extend (Priority: P1)

The ledger validator, the Round 3 migration audit, the new Round 4 migration audit, the final reconciliation,
the handoff checker, the release readiness gate, the evidence index and the owner review all pass on the current
581-record ledger (Round 4 planned but not yet appended) and on a 610-record ledger produced by the extend command
on a temporary copy.

**Why this priority**: The lead must be able to merge this feature and run the extend at any time; CI must stay
green in both states.

**Independent Test**: Run each checker on the live repository; run the extend on a temporary copy and run the
checkers against that copy.

**Acceptance Scenarios**:

1. **Given** the live 581-record ledger and the Round 4 active plan, **When** `ledger.py validate` runs, **Then** it passes and treats MG-582..MG-610 as planned but not yet appended.
2. **Given** the extended copy, **When** the validator, the Round 3 and Round 4 migration audits, the final reconciliation and the handoff check run against it, **Then** each passes; the final reconciliation reports scope MG-001..MG-610 with per-round counts (136, 165, 280, 29).
3. **Given** a 581-record ledger that declares `round4`, or a 610-record ledger that does not, **When** the validator runs, **Then** it fails.

---

### User Story 4 - Round 4 features can be bound to Spec Kit before and after the extend (Priority: P2)

A Round 4 agent runs `python -I scripts/speckit_feature.py MG-5xx` and gets the spec directory
`specs/NNN-<slug>` that the extend command also writes into the record.

**Why this priority**: MG-582 itself had to be bound before the extend; later features use the ledger record.

**Independent Test**: Resolve MG-583 from the plan (ledger lacks it) and from a ledger copy (record present):
same spec path; an unknown ID is refused.

**Acceptance Scenarios**:

1. **Given** the 581-record ledger, **When** MG-583 is looked up, **Then** it resolves from the plan to `specs/583-mg-583-ai-first-onboarding-research`.
2. **Given** an ID in neither the ledger nor any plan, **When** binding is requested, **Then** it exits 2 and writes nothing.

---

### User Story 5 - Prior records stay provably unchanged after the extend (Priority: P2)

After the extend, a Round 4 migration audit proves the first 581 records match the ledger at the extend's
baseline (with the same allowances Round 3 uses for legitimate later progress), the 29 appended records match
the provenance manifest and the active plan in their identity fields, and no record was re-appended.

**Independent Test**: Planted defects in temporary copies (edited historical record, status reset, re-appended
records, identity drift, tampered round4 block) are each detected with a message naming the ID.

**Acceptance Scenarios**:

1. **Given** the extended copy, **When** the Round 4 audit runs, **Then** it reports 581 historical records unchanged and 29 Round 4 records matching manifest and plan.
2. **Given** an extended copy with MG-200's scope edited, or MG-100 reset from pass to pending, **When** the audit runs, **Then** it fails and names the ID.

### Edge Cases

- The ledger is changed by the lead between this feature's merge and the extend (new gate records): the extend
  works on whatever 581 records exist; it never compares against a frozen snapshot of states.
- The extend is run while the ledger file has uncommitted changes: refused for the repository ledger (the baseline
  must be a committed revision so the audit can reproduce it); temporary copies name their baseline explicitly.
- The active plan contains Round 4 entries in heading style `#### MG-xxx - Title` (hyphen) as in the owner's plan:
  the active plan uses the em dash style of the earlier plans so every cumulative parser reads it; the binding
  tool accepts both.
- A Round 4 feature is later re-scoped by an owner wording edit: the audit accepts documented free-text edits only,
  as Round 3 does.
- The Round 3 handoff lists open Round 3 work: after the extend, the 29 pending Round 4 records are not Round 3 open
  work and must not make the handoff check fail; they are reported as information.
- Git history unavailable (shallow clone): the audits fail with a message naming the revision (no silent pass).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `docs/archive/autocreator-round3.md` MUST be byte-identical to `autocreator.md` at the Round 3 plan revision (the parent of this feature's archive commit, `04ae2f5c`).
- **FR-002**: The active `autocreator.md` MUST be the Round 4 specification: owner decisions, baseline, design principles, the cumulative rules still in force (with pointers to the archived detail), gate targets, an ID-range table, a feature index with one row per ID, and the 29 entries with their prompt blocks and post-gate lines, in the same entry format as the earlier plans.
- **FR-003**: The 29 entries' name, phase, dependency, slug, scope, acceptance and prompt blocks MUST equal `docs/round4/round4-plan.md` (the heading separator normalized to the em dash used by earlier plans).
- **FR-004**: `scripts/ledger.py` MUST read the cumulative plan from the round 1, 2 and 3 archives plus the active plan.
- **FR-005**: The ledger validator MUST accept a ledger whose IDs are exactly the plan's first N IDs, where N is the cumulative count declared by its newest round block (`round3`: 581, `round4`: 610); planned IDs beyond N are "planned, not appended". A ledger with more or fewer records than declared, or declaring more than the plan defines, MUST fail.
- **FR-006**: `ledger.py extend --round 4` MUST append exactly the plan entries after the last ledger record, as pending records with the same field set and defaults as the Round 3 append, real-validation sub-gates for the Round 4 features that need external validation, and spec paths `specs/NNN-<slug>`.
- **FR-007**: The extend MUST refuse (exit 1, nothing written) when: a `round4` block exists or any Round 4 ID is already in the ledger; the prior records are not exactly MG-001..MG-581 in plan order; plan Round 4 IDs are not contiguous, unique and ordered from MG-582; a predecessor is unknown or not earlier; a record lacks its dependency line; the new records differ from the committed manifest `docs/round4/ledger-append.json`; the result fails validation; or (repository ledger only) the ledger file differs from its committed version at HEAD.
- **FR-008**: The extend MUST never alter, reorder or reserialize differently any existing record: after the write, the canonical JSON of each of the first 581 records equals its value before the write; the extend verifies this before replacing the file atomically.
- **FR-009**: The extend MUST record a `round4` block: baseline revision, baseline count 581, new count 29, active plan, historical plan `docs/archive/autocreator-round3.md`, append manifest path, digest of the canonical prior records (`baseline_records_sha256`), scope note. It MUST support `--dry-run` and `--baseline-rev REV` (default HEAD).
- **FR-010**: A committed provenance manifest `docs/round4/ledger-append.json` MUST hold the 29 records the extend appends, with format `midigenesis.round4.ledger_append_provenance`, counts 581/29/610 and a "never re-append" warning; the extend can regenerate it from the plan with a check mode that fails on drift.
- **FR-011**: A Round 4 migration audit (`scripts/round4_migration_check.py check`) MUST verify FR-001..FR-003, the manifest against the plan, and the ledger in both states: before the extend (581 records, no round4 block, no Round 4 records); after the extend (round4 block valid, prior records equal to the ledger at the baseline revision with Round 3's allowances, its digest reproduced, Round 4 identity fields equal to manifest and plan, no duplicates). Output ends in `round4 migration: OK` or `round4 migration: FAILED (N problems)`; exit 0/1/2.
- **FR-012**: The Round 3 migration audit MUST keep passing: it reads the Round 3 plan from the archive and audits only MG-001..MG-581; ledger records after MG-581 are accepted only when the ledger declares `round4`.
- **FR-013**: `scripts/speckit_feature.py` MUST bind a planned ID that is not yet in the ledger from its plan entry, with the same spec path the extend writes, and refuse unknown IDs.
- **FR-014**: `scripts/final_reconcile.py` MUST, when the Round 3 archive exists, take Round 3 definitions from the archive and the active plan as the Round 4 plan; with a declared `round4` the scope is MG-001..MG-610 with per-round summaries (rounds 1..4) and round-4 spec directory counts; without it, Round 4 planned IDs are reported as planned and never as errors. Without the archive (older fixtures) behaviour is unchanged.
- **FR-015**: `scripts/handoff_check.py` MUST check open work and owner actions only for the round its handoff covers (MG-001..MG-581 for `docs/round3/handoff.md`); later records are information lines.
- **FR-016**: The owner review title MUST read "Rounds 1–3" while no `round4` block is declared and "Rounds 1–4" once it is; the evidence index MUST add a per-round summary once `round4` is declared. Neither generated file changes before the extend.
- **FR-017**: Every other governance or docs checker that reads Round 3 text from `autocreator.md` MUST read it from the archive; no check may count features with a hard-coded 581 where the cumulative count is meant.
- **FR-018**: Negative self-tests registered in CTest MUST cover every changed rule: extend never alters an existing record, refuses re-append, refuses duplicate/unordered/missing IDs and unknown predecessors, refuses manifest drift, dry-run writes nothing; validator scope rules; Round 4 audit planted defects; binding fallback; final reconciliation and handoff in both ledger states.

### Non-Functional Requirements

- **NFR-001**: Standard library Python only; offline; no network or provider calls.
- **NFR-002**: Read-only except the extend command (ledger file given by `MG_LEDGER_PATH` or the repository ledger) and generator write modes; this feature never writes `.autonomy/ledger.json`.
- **NFR-003**: Each checker finishes within its existing CTest timeout; new tests at most 600 s.
- **NFR-004**: No co-author or AI attribution and none of the repository's forbidden words in any file or commit.

### Non-Goals

- Running the extend on the repository ledger (the lead does it).
- Implementing any Round 4 product feature (MG-583..MG-610).
- Editing CLAUDE.md, the owner review, the evidence index or any prior spec, record or evidence.
- Changing Round 3 records, their manifest or their audit allowances.

### Key Entities

- **Plan document**: one of four markdown files; owns a contiguous ID range (1-136, 137-301, 302-581, 582-610).
- **Ledger record**: identity fields (id, name, phase, predecessors, slug, spec_path, scope, acceptance) and progress fields; owned by the lead.
- **Round block**: `round2`/`round3`/`round4` declaration in the ledger: baseline, counts, plans, manifest.
- **Provenance manifest**: immutable copy of the appended records as first written.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 581 of 581 prior records are canonically identical before and after the simulated extend.
- **SC-002**: The simulated extend appends exactly 29 pending records, MG-582..MG-610, and a second run appends 0.
- **SC-003**: 100% of the governance and docs CTest checks pass on the current repository; the ledger-dependent checkers also pass against the simulated 610-record ledger.
- **SC-004**: Every planted defect in the negative suites is detected (0 missed).
- **SC-005**: The archived Round 3 plan differs from its source in 0 bytes.

## Assumptions

- The owner's plan heading style (`-`) is presentation; normalizing to `—` in the active plan does not change any ID, slug or scope. `docs/round4/round4-plan.md` stays as the owner wrote it.
- Round 4 real-validation sub-gates (defaults, reversible by the lead): MG-607 approved real Claude and local Qwen connect run; MG-608 owner Narrator checks; MG-609 owner visual review of native screenshots.
- Records appended use `next_action` "bind feature and execute actual SpecKit workflow", as Round 3 did.
- The extend leaves `current` unchanged; the lead sets it.
