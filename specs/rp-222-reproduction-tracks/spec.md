# Feature Specification: Reproduction tracks (RP-222, R19-11)

**Feature Directory**: `specs/rp-222-reproduction-tracks`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-222 (P3; bound 2026-12-10 from `C:/GIT/MidiGenesis-tmp/alloc-research.md`, owner 18:05 EST
"Draft and bind tonight"; steer.md 844e3741f). Folds RP-H (REV-13, `docs/lab/research-review-audit/rev13-reproduction-plan.md`);
cites done RP-033 (Replication). Engineering partner: MG-1162 (B10, reproduction labels; predecessor MG-954
`mg_evidence reproduce`). Acceptance: "Each leg has SHA, label and log; reproduction labels from MG-1162 used (each leg
exactly one of exact / tolerance / unavailable, b148 A2-5)".

## Context

The exploratory RC1 runs were made on Windows from the frozen commit 3190b5597. REV-13 fixed the reproduction order
(owner 2026-12-09: Windows first, then Linux, then macOS) and the legs: W (same-host recomputation on the frozen
Windows binaries), A-L1 to A-L3 (Linux under WSL2 on the same machine, same commit, no patch) and M-L1 to M-L3 (macOS
arm64, independent host, same project team). Its comparison rules and tolerances live in
`docs/lab/paper/v2/reproduction-rules.md`. MG-1162 adds a machine-emitted label per leg: an origin label (same-host W;
WSL host and toolchain change; independent macOS only if verified; patched and not_run kept separate) and exactly one
outcome label (exact / tolerance / unavailable). A patched build is never "same-commit".

This feature fixes, before any reproduction output is seen, how every leg is receipted and labelled with MG-1162's
labels beside REV-13's rules. It changes neither REV-13 nor reproduction-rules.md.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: How do MG-1162's outcome labels relate to the reproduction-rules §4 verdicts? → A: Consistency rule: `exact` only
  when every compared entry is `reproduced` with exact equality; `tolerance` only when every entry is `reproduced` or
  `reproduced within tolerance` and at least one is within tolerance; `unavailable` when the leg did not run, needed a
  patch, or lacked its inputs. A leg with any `failed` or `not reproduced` entry fits none of exact or tolerance: until
  MG-1162 states its label for that case, research records the emitted label, flags the leg `label conflict`, and asks
  engineering (handoff).
- Q: What makes the macOS leg "independent"? → A: Verified only with a build log and a host record from the macOS
  machine showing a separate build of 3190b5597 with no patch; same project team is always stated. Otherwise the origin
  label is `same-team cross-platform (independence not verified)`.
- Q: Which commit and binaries count as "the SHA" of a leg? → A: The source commit (3190b5597 for all legs) plus the
  sha256 of the leg's binary manifest; W uses the frozen bin-root manifest (cddd8b152, 46 files).
- Q: Where do logs live? → A: Outside this repository in the reproduction output folders named by REV-13 §2; the
  receipt holds the path and sha256 only.
- Q: Does W count toward "reproduced"? → A: W is reported as same-host recomputation and never called independent; its
  outcome label is filled like any other leg.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Leg receipts fixed before any reproduction output (Priority: P1)

**Why this priority**: the labels must be fixed blind; reproduction follows X06.

**Independent Test**: The protocol lists the 7 legs with a receipt shell each (SHA, origin label, outcome label, log)
and the mapping between MG-1162 outcome labels and the reproduction-rules §4 verdicts; it holds no reproduction value.

**Acceptance Scenarios**:

1. **Given** each leg, **Then** its receipt has a slot for commit SHA, binary manifest, OS and toolchain, patch status,
   inputs, log path and sha256, origin label and exactly one outcome label.
2. **Given** a leg built with any patch, **Then** its origin label is `patched`, its outcome is `unavailable`, and it
   is never called same-commit.
3. **Given** the protocol, **Then** it holds no number from any reproduction or run.

### User Story 2 - Fill receipts after X06 (Priority: P2)

**Why this priority**: needs X06 and MG-1162.

**Independent Test**: each run leg's receipt has its SHA, label and log; the labels are those MG-1162 emitted, checked
against the consistency rules.

**Acceptance Scenarios**:

1. **Given** MG-1162's label for a leg, **When** it contradicts the per-entry verdicts (for example `exact` with an
   entry within tolerance only), **Then** the conflict is reported as a finding and the label is not edited by research.
2. **Given** a leg that did not run, **Then** its outcome is `unavailable` with the reason.

### Edge Cases

- macOS independence not verified: origin label `same-team cross-platform (independence not verified)`, never
  `independent`.
- A leg with an entry that fails its tolerance: per-entry verdict `failed (cause)`; the leg can be neither `exact` nor
  `tolerance` (see Clarifications).
- Holdout entries (E43, E63): "not run in the record; nothing to reproduce"; nothing under a holdout path is opened.
- Legs are never pooled with each other or with the record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The protocol MUST be in `docs/lab/research-review-audit/after-t6/rp-222-reproduction-tracks.md`.
- **FR-002**: It MUST list exactly the REV-13 legs W, A-L1, A-L2, A-L3, M-L1, M-L2, M-L3, each at commit 3190b5597.
- **FR-003**: Each leg MUST have one receipt with: SHA, binary manifest sha256, OS, toolchain, patch status, input set,
  log path and sha256, origin label, outcome label, per-entry verdict counts, research reviewer line.
- **FR-004**: Origin labels MUST be MG-1162's: same-host (W), WSL host and toolchain change (A-L*), independent macOS
  only if verified (M-L*), `patched`, `not_run`; a patched build is never same-commit.
- **FR-005**: Each leg MUST carry exactly one outcome label: `exact`, `tolerance` or `unavailable`, as MG-1162 emits it.
- **FR-006**: The protocol MUST state the consistency rule between the outcome label and the reproduction-rules §4
  per-entry verdicts, and treat any conflict as a finding.
- **FR-007**: Tolerances, causes and verdict names MUST be cited from reproduction-rules.md and REV-13 without edit.
- **FR-009**: A leg whose emitted label conflicts with its per-entry verdicts MUST be flagged `label conflict` and the
  label left as emitted.
- **FR-010**: Receipts MUST follow REV-13's step order: no Linux receipt before W is filled and reviewed by research,
  no macOS receipt before A-L1..A-L3 are; a receipt is never pooled with another leg or with the record.
- **FR-008**: Outcome blind; holdout pruned and never opened; 0 USD; no build, binary run, token or commit by this
  agent; asks to `specs/rp-222-reproduction-tracks/handoff.md`.

### Key Entities

- **Leg**: id, step (W / Linux / macOS), input set, commit.
- **Receipt**: the FR-003 fields for one leg.
- **Label pair**: origin label, outcome label.

## Success Criteria *(mandatory)*

- **SC-001**: 7 of 7 legs have a receipt shell with every FR-003 field.
- **SC-002**: 0 legs with more or fewer than one outcome label once filled.
- **SC-003**: 0 patched legs labelled same-commit, `exact` or `tolerance`.
- **SC-004**: 0 reproduction values in the protocol before X06.

## Assumptions

- MG-1162 ships before the legs are receipted; until then the label slots stay empty.
- REV-13 and reproduction-rules.md are the governing rules; this feature only receipts and labels.
- Times EST. $0.
