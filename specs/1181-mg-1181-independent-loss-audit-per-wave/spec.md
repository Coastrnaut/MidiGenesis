# Feature Specification: Independent loss audit per wave

**Feature Branch**: `specs/r8-1171-1182` (spec folder `specs/1181-mg-1181-independent-loss-audit-per-wave`)

**Created**: 2026-12-11

**Status**: Draft (PARKED: starts after rc.2; never deleted or archived; specified now, not implemented before then)

**Input**: MG-1181 (allocated in 155f0642d from the engineering allocation draft alloc-eng.md; phase "Parked
documentation (starts after rc.2; never deleted or archived)"; wave "all"; research table DV-12; predecessor MG-1180).
Scope as drafted: "Loss audit (DOCMOD AC-021) for every wave by a non-writer; the count check itself is MG-1126".
Acceptance as drafted: "each wave has a signed audit with 0 unmapped obligations". Sources:
`docs/lab/engineering/backlog.md` DV-12 note 11 and the wave plan (steer 11.8.4: the audit repeats before each
retirement and at release); `docs/lab/process/documentation-modernization.md` acceptance AC-021 ("No material
requirement or qualification lost") and AC-030 (independent reviewer separate from implementer); MG-1180 (retirement
catalog); MG-1086 amendment 001 (signed waves of at most 10 folders); MG-1125 (documentation retire and merge waves).

**Core rule**: the audit only reads and records. It never deletes, moves or edits the material it audits, and a wave
without a passing audit does not land.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Where are audit records kept and in what form? → A: One plain tab-separated file per wave,
  `tests/fixtures/wave_audits/<wave-id>.tsv`, with one row per obligation (source record, obligation id, kind,
  successor or disposition, meaning note) and a final signature block of `key<TAB>value` lines (auditor, time_est,
  wave_sha256, statement). The wave id is the wave list's file name without extension (for example `wave-03`, or
  `spec-wave-01` for spec retirement waves).
- Q: How does the check know who wrote a wave? → A: From the wave's own records: the owner and approver columns of
  MG-1125's `approvals.tsv` rows for documentation waves, and the approvals field of MG-1180's retirement catalog rows
  for spec waves, plus a writers file `tests/fixtures/wave_audits/<wave-id>.writers` the lead writes for each wave
  (one session per line), so MG-1125's wave file format stays unchanged.
- Q: Which program runs the check and is it a documentation-system step? → A: A new `wave-audit` subcommand of the
  existing Qt-free C++ repository checker (`mg_repo_check wave-audit --root DIR`), registered as CTest
  `governance.wave_loss_audit` with a negative companion `governance.wave_loss_audit_negative` over planted trees. It
  reads wave lists, spec folders and audit files, never `manual/`, so it is an engineering governance check, not a docs
  CI step.
- Q: How does the check know the audit listed every obligation? → A: For each spec folder the wave retires, the check
  reads its spec.md and takes every line starting `- **FR-` or `- **SC-` as an obligation id; each must appear in the
  audit. Limitations, qualifications and negative results cannot be found mechanically, so the auditor lists them by
  hand and the signature statement covers them.
- Q: How fast must the check be? → A: Under 30 seconds for 25 waves of 50 paths each on the Windows machine of record.

## User Scenarios & Testing *(mandatory)*

The users are the auditor (a session that wrote nothing in the wave), the engineering lead who runs the wave and may not
land it without a passing audit, and the owner, who relies on the audit to know that nothing material was lost.

### User Story 1 - Every obligation in a wave is accounted for (Priority: P1)

Before a wave lands, the auditor lists every obligation in the material the wave retires or merges (each functional
requirement, success criterion, limitation, qualification and negative or contrary result) and maps each one to a
successor record or to an explicit disposition. The audit passes only when 0 obligations are unmapped.

**Why this priority**: This is AC-021; a retirement that silently drops a requirement or a qualification loses meaning
that cannot be recovered by counting files.

**Independent Test**: plant a wave that retires a folder with three obligations; an audit that maps two of them fails
naming the third; mapping all three passes.

**Acceptance Scenarios**:

1. **Given** a planted wave and an audit that maps every obligation, **When** the audit check runs, **Then** it passes
   and prints the obligation count and 0 unmapped.
2. **Given** an audit that leaves one obligation without a successor or disposition, **When** the check runs, **Then**
   it fails naming the wave, the source record and the obligation id.
3. **Given** an audit that maps an obligation to a successor id that does not exist, **When** the check runs, **Then**
   it fails naming the missing successor.

---

### User Story 2 - The auditor is not a writer of the wave (Priority: P1)

The audit is signed by a session that did not write, approve or apply any part of the wave, so the check is independent
(AC-030).

**Why this priority**: An author auditing their own wave is the failure this audit exists to prevent.

**Independent Test**: plant an audit signed by the session named as the wave's writer; the check fails.

**Acceptance Scenarios**:

1. **Given** an audit whose auditor session is named among the wave's writers or approvers, **When** the check runs,
   **Then** it fails naming the auditor and the wave.
2. **Given** an audit with no signature block, **When** the check runs, **Then** it fails.
3. **Given** a signed audit whose recorded wave-list SHA-256 differs from the wave list as it is now, **When** the
   check runs, **Then** it fails (the wave changed after the audit).

---

### User Story 3 - No wave lands without its audit (Priority: P2)

Every wave list (spec retirement waves under MG-1086 and documentation retire and merge waves under MG-1125) has exactly
one audit, and the release audit at the end (wave 6) is held to the same rule.

**Why this priority**: Keeps the rule complete across both wave kinds and the release.

**Independent Test**: plant two wave lists and one audit; the check fails naming the wave without an audit.

**Acceptance Scenarios**:

1. **Given** a wave list with no audit, **When** the check runs, **Then** it fails naming the wave.
2. **Given** no wave lists at all, **When** the check runs, **Then** it passes with "0 waves".

### Edge Cases

- An obligation that is deliberately dropped (for example a superseded requirement) must be mapped to the disposition
  `superseded` with the superseding id, or `withdrawn` with the owner's words; "dropped" alone is not allowed.
- A negative or contrary result counts as an obligation and may never be mapped to `withdrawn` (AC-023).
- An obligation copied word for word into its successor and one reworded both need a successor id; a reworded one also
  needs a one-line meaning note (AC-022).
- A wave that only moves files without retiring content still needs an audit; its obligations map to the same records
  at their new paths.
- A rolled-back wave keeps its audit; the rollback needs no new audit.
- The check never reads `out/r6-holdout` or its backup.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each wave list MUST have exactly one audit record, `tests/fixtures/wave_audits/<wave-id>.tsv`, and one
  writers file, `tests/fixtures/wave_audits/<wave-id>.writers` (one session name per line, every session that edited
  the wave). Wave lists are MG-1125's documentation waves (under `tests/fixtures/r8_waves/`), MG-1086's spec retirement
  waves and the wave 6 release check; their own file formats are not changed.
- **FR-002**: An audit record MUST list every obligation in the material the wave retires, merges or moves (here "material" means exactly these kinds): each
  functional requirement, success criterion, limitation, qualification and negative or contrary result, with its
  source record and id. For every retired spec folder, each line of its spec.md starting `- **FR-` or `- **SC-` MUST
  appear as an obligation; other kinds are listed by the auditor.
- **FR-003**: Each obligation MUST be mapped to a successor record id that exists, or to one of the dispositions
  `superseded` (with the superseding id) or `withdrawn` (with the owner's words, time in EST and session); negative or
  contrary results MUST NOT be `withdrawn`. A successor id exists when it is an MG id in the ledger, or an FR/SC id
  (`specs/<folder>/spec.md:FR-NNN`) in a spec folder that is not retired; a manual record id (`manual:<id>`) is accepted
  by form here and its existence is checked by the docs CI job (MG-1173), because this check never reads `manual/`.
- **FR-004**: An audit MUST carry a signature block: auditor session, time in EST, the SHA-256 of the wave list
  audited and the statement "0 unmapped obligations".
- **FR-005**: The auditor session MUST NOT be named as a writer, approver or applier of the wave (the wave list's
  writers file, MG-1125's `approvals.tsv` owner and approver columns, and MG-1180's catalog approvals field).
- **FR-006**: An audit check (`mg_repo_check wave-audit`, CTest `governance.wave_loss_audit` with the negative companion
  `governance.wave_loss_audit_negative`) MUST fail on: a wave without an audit, an unmapped obligation, a successor id that does
  not exist, a disallowed disposition, a missing or incomplete signature, an auditor who is a writer, and a wave list
  whose SHA-256 differs from the signed one. Each failure carries its finding code from `data-model.md`.
- **FR-007**: Every failure MUST name the wave, the source record and the obligation (if any) in plain words; the check
  MUST use plain string steps (no regular expressions).
- **FR-008**: The audit check MUST exit 0 with no findings, 1 with findings and 2 on a bad option or unreadable input,
  MUST read only tracked files (never `manual/` or `out/r6-holdout`), and MUST finish in under 30 seconds for 25 waves of
  50 paths each on the Windows machine of record.
- **FR-009**: Counting documents stays with MG-1126; this feature MUST NOT duplicate the count check.
- **FR-010**: The feature MUST NOT delete, move or edit any audited material, wave list or spec folder.

### Key Entities

- **Wave list**: id, kind (spec retirement, documentation, release), paths, writers and approvers, SHA-256.
- **Obligation**: source record, obligation id, kind (requirement, success criterion, limitation, qualification,
  negative result), text.
- **Mapping**: obligation, successor id or disposition, meaning note (if reworded).
- **Audit record**: wave id, obligations with mappings, signature block.
- **Finding**: code, wave, source record, obligation (if any), plain message.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of wave lists have exactly one signed audit.
- **SC-002**: Every signed audit records 0 unmapped obligations.
- **SC-003**: Each planted negative case (FR-006, 7 cases) fails with its own finding.
- **SC-004**: 0 audits are signed by a writer of their wave.
- **SC-005**: 0 audited files are changed by the audit itself.

## Assumptions

- Parked: starts only after rc.2 and the owner's unpark; the first real audit is needed before the first signed
  retirement wave (backlog wave 3).
- MG-1180's catalog names the retired records; MG-1125's wave files name the documentation waves.
- Sessions are named consistently (lead, PM, research, named agents), so writer and auditor can be compared by name.
  Names compare as exact strings; a misspelled writer name could hide a writer, so the lead copies session names from
  the roster when writing a writers file.
