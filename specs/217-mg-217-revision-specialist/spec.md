# Feature Specification: MG-217 Revision specialist

**Feature Branch**: `worktree-agent-aa2f7586cc1d8077c` (spec directory `217-mg-217-revision-specialist`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-217 Revision specialist: Propose minimal patches, compare variants and protect user intent. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Locked data untouched; reject score regressions per constraints. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (symbolic, offline, deterministic, bounded; no provider use).

- Q: Which findings are worked on and which track does a bar finding patch? → A: the requested finding ids (each must exist, else `orch.revision.bad_request`), otherwise the critique's findings with a bar window in its severity order, cut to `maxFindings` (1..16, default 4); track-wide findings are skipped ("no bar window") and listed before the bound applies, so they do not use it up (convergence T012); a bar or phrase finding patches the track holding most of its supporting notes (score order breaks ties); none -> skipped.
- Q: What exactly is a patch and how are seeds chosen? → A: one MGL `regenerate_phrase` of that track over the finding's bars (MGL bars mapped through the plan section containing the window), without changing the engine; seeds ctx.seed + 1000 x the finding's position in the critique + k (independent of which findings are selected) for k = 0 .. 4 x candidatesPerFinding - 1; at most `candidatesPerFinding` (1..8, default 2) kept per finding. Skips: protected track, locked track, locked section, region of only locked material, window crossing a section boundary, no planned engine in the section.
- Q: How is "the deviation decreased" measured? → A: the finding's metric is localized again (MG-272, same slice kind) on the dry-run result; the slice with the same bars must be known and |deviation after| < |deviation before| (the critic's value). Windows must differ from the current window and every kept variant by a Jaccard distance >= 0.1 over (onset, pitch).
- Q: What are the guarded objectives and what is a regression? → A: default: for every metric the critic evaluated, a Target objective on its registry advisory band [targetLow, targetHigh] (MG-274 objective scale 0..1); or the caller's objectives (registered metrics; Target bands with 0 <= low <= high <= 1; weights finite >= 0). Tolerance `maxRegression` >= 0 (default 0.02). A patch is rejected when an objective known before is unknown after, or after < before - maxRegression; the reason names the objective, both values and the limit.
- Q: How are kept patches compared and reported? → A: MG-274 `rankCandidates` over the objectives' after-values (as "more" on the common scale): front ascending, then preference score descending, then |deviation after| ascending. Each candidate reports the MGL `diffProjects` counts (notes added, removed, modified), objective values before and after, and a rationale naming the finding, window, seed, deviation change and counts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Minimal patches for critic findings (Priority: P1)

The producer hands the independent critic's findings (MG-216) to the revision specialist. For each bar-localized
finding, the specialist proposes small patches: only the finding's track, only the finding's bars, regenerated with
the track's planned generator and a new seed. A patch is kept only when:

- nothing outside its window changes;
- the finding's own deviation becomes smaller when the same metric is measured again;
- the window actually changes and differs from other kept variants.

Each patch reports exactly what it changed (notes added, removed, modified) and why, and becomes an MG-202 proposal
the user must approve.

**Why this priority**: The scope is "propose minimal patches".

**Independent Test**: on a compiled fixture, every kept patch changes only its window (independent recount), reduces
the finding's deviation (independent re-measurement) and reports the same change counts as an independent diff.

**Acceptance Scenarios**:

1. **Given** the same critique, seed and request, **Then** the patches are identical.
2. **Given** an empty critique, **Then** the result is `orch.revision.no_findings`; a failed critique, an unknown finding id or out-of-range limits give `orch.revision.bad_request`.

---

### User Story 2 - Reject score regressions per constraints (Priority: P1)

The producer states guarded objectives (by default: every metric the critic evaluated, kept inside its registry
advisory band) and a tolerance. A patch that lowers any guarded objective by more than the tolerance, or makes a known
objective unknown, is rejected with the objective, the values and the limit.

**Why this priority**: The acceptance names "reject score regressions per constraints".

**Independent Test**: pinning a metric that an otherwise accepted patch changes (a band of exactly its current value,
tolerance 0) makes that patch rejected with a "regresses <metric>" reason, and every remaining patch keeps the pinned
metric unchanged.

---

### User Story 3 - Compare variants (Priority: P2)

Kept patches are compared by Pareto fronts over the guarded objectives (MG-274 ranking), then by preference score,
then by remaining deviation; each patch carries its front and preference.

### User Story 4 - Protect user intent (Priority: P1)

Locked notes, tracks and sections are never changed: findings on locked tracks or sections or on regions holding only
locked material are skipped with the reason; locked notes inside a window survive every patch, staging and approval
(MG-202 lock invariant on every dry run). Tracks the user protects are skipped. Track-wide findings (no bar window) are
skipped as not minimal. The plan (generators, tempo, key, form) is not changed: a patch only regenerates notes.

**Why this priority**: The acceptance names "locked data untouched".

**Independent Test**: a note locked inside a patched window survives every patch and the approved result; findings on a
locked track yield no patch for that track; protecting every track yields `orch.revision.infeasible` with "protected"
reasons.

### Edge Cases

- A window crossing a section boundary, or a track without a planned generator in the section, is skipped with the reason.
- If every attempt is rejected, the result is `orch.revision.infeasible` with all skip and rejection reasons.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Patches MUST regenerate only the finding's track over only the finding's bars with the planned generator and a new seed, through an MGL transaction.
- **FR-002**: A patch MUST be kept only when nothing outside its window changed, the finding's deviation decreased on re-measurement and the window differs from the current material and kept variants.
- **FR-003**: Guarded objectives MUST be checked for every patch; a drop beyond the tolerance or a loss of a known value MUST reject the patch with its reason.
- **FR-004**: Kept patches MUST be ranked by Pareto front over the guarded objectives, then preference, then remaining deviation.
- **FR-005**: Locked material, protected tracks, locked sections and track-wide findings MUST never be patched; the MG-202 lock invariant MUST hold on every dry run.
- **FR-006**: Every patch MUST report its notes added, removed and modified and become an MG-202 transaction proposal authored by `revision_specialist`.
- **FR-007**: The specialist MUST be deterministic and bounded (at most 16 findings, at most 8 kept patches per finding, at most 4 x as many attempts).

### Key Entities

- **Revision constraints**: guarded objectives, tolerance, protected tracks.
- **Revision request**: finding ids, finding bound, patches per finding, constraints.
- **Revision candidate**: finding, metric, track, window, seed, deviation before and after, objective values before and after, notes added/removed/modified, front, preference, rationale, transaction.
- **Revision result**: candidates, skipped findings, rejected attempts (with reasons), objectives used, error.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of kept patches in the tests change nothing outside their window and reduce the finding's deviation in an independent re-measurement.
- **SC-002**: A deliberately pinned objective rejects the patch that would move it, and 0 kept patches move it.
- **SC-003**: 0 locked notes change across all patches and approvals in the tests.
- **SC-004**: Reported change counts equal an independent diff; existing Debug, Release and core-only suites keep passing.

## Assumptions

- Findings come from the MG-216 independent critic (`CriticReport`); patches use the project's typed MGL transactions
  (MG-159 `regenerate_phrase`) and the MG-274 ranking (S111, Deb et al., as cited there). The register records that no
  external source is needed for the revision policy (MG-217).
- Objectives and tolerance are user constraints, not quality judgements; "regression" means a lower value on the
  stated objective scale.
- Non-goals: rewriting plans, changing generators, merging patches into one change, applying anything without approval.
