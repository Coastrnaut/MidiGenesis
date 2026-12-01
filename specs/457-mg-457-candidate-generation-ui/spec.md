# Feature Specification: MG-457 Candidate generation UI

**Feature Branch**: `worktree-agent-a7f7444ad5f4fe8bf` (spec directory `457-mg-457-candidate-generation-ui`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-457 Candidate generation UI: Generate N variants with budget and seed options. Define
prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and
acceptance: Persistent job and candidate results; limits visible. Preserve existing functionality and approved Round 3
decisions."

**Design basis**: autocreator.md section 5 (commit protocol: "Before a request, commit user brief, immutable task
assignment, base revision ... and budget reservation"; "Commit candidate ... before showing available"; "If response
incomplete/unvalidated or commit failed, do not claim saved"; "no automatic network on reopen"), section 6 ("rate/cost/
token budget persisted across restart"; "Unknown provider costs/usage labeled unknown"; "A/B audition, accept/reject/
revise, saved status") and section 4 ("Show actual task counts and statuses, not invented progress/ETA"). Builds on the
MG-359 session and tasks, MG-360 task assignment (role, scope, base revision, provider profile), MG-362 result ingestion
(scope, locks, footprint), MG-363 candidate storage, MG-373 shared budget and MG-113 selective regeneration (the native
offline engine).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker. No real provider call in this feature (mock generators only for the provider path).

- Q: Where are the job and its variant results kept so they survive a restart? → A: As append-only records on the
  task in the workspace (one job record, one start record per variant run, one result record per variant), with the
  job identified by its job record id; candidates stay in the existing candidate storage. No new tables.
- Q: How is a variant that was running when the application stopped shown, and may it run again? → A: A start record
  without a result reads "interrupted". Continuing runs it again only for the offline engine (no charge possible); for
  a provider-backed engine it runs again only when the person acknowledges that the earlier request may already have
  been charged; otherwise it stays interrupted (no automatic resend of uncertain requests).
- Q: Do limits restart when a job is continued after reopening? → A: No. Requests, tokens and elapsed seconds are summed
  over every stored variant result of the job and count against the job's limits on every run (no reset by restart).
- Q: How is unknown token usage counted against the token limit? → A: At its worst-case reservation (shown as
  "unknown, counted at the reservation"), never as zero.
- Q: What happens when two variants produce identical notes? → A: The candidate store keeps one candidate; the later
  variant's result names the same candidate record and says "same as variant k".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ask for several alternatives of one task (Priority: P1)

The musician selects an unfinished task of the song session (for example "bass, verse, bars 5-12"), chooses how many
alternatives they want (1 to 8), a starting seed, and the tracks to vary inside the task scope, then presses Generate.
The request is saved before any work starts. Each alternative that passes the musical checks (scope, locks, valid
notes) is saved as a candidate of that task and appears in the results list with its seed, its note changes and its
saved state. Nothing changes the accepted song: candidates stay proposals until a person approves one elsewhere.

**Why this priority**: Generating and keeping alternatives is the core of the feature ("Generate N variants").

**Independent Test**: Over a song session with an offline engine, request 3 variants with seed 11: the job record is
saved before the first variant runs, 3 results are listed with seeds 11, 12, 13, every accepted variant is a stored
candidate of the task, and the main branch head is unchanged.

**Acceptance Scenarios**:

1. **Given** a queued task with scope bars 5-12 on track Bass, **When** the musician requests 3 variants from seed 11,
   **Then** a job record naming task, count, seeds, tracks, engine and limits is stored before the first variant runs,
   and each variant uses seed 11 + its index.
2. **Given** a variant whose notes leave the task scope or touch locked notes, **When** it is checked, **Then** it is
   not stored as a candidate and its result row says "refused" with the check code.
3. **Given** two seeds that produce identical notes, **When** the second is stored, **Then** it is reported as the same
   candidate as the earlier variant (no duplicate stored).
4. **Given** any job, **When** it ends, **Then** the accepted song (main branch head) is unchanged.

---

### User Story 2 - Limits are visible and respected (Priority: P1)

Before pressing Generate the musician sees the limits that apply to the job: the number of variants, the maximum
provider requests, the maximum tokens, the maximum elapsed time, and the engine (offline native engine or a provider
profile). While and after the job runs the panel shows the actual use against each limit (requests made, tokens
counted, elapsed seconds) and, when a limit stops the job, which limit stopped it and which variants were therefore not
generated. Unknown usage is shown as unknown, never as zero.

**Why this priority**: The acceptance criterion "limits visible" and the constitution's budget rules.

**Independent Test**: Run a job of 4 variants with a provider-like generator and a request limit of 2: two variants run,
the job stops with reason "request limit", variants 3 and 4 are recorded as "not run: request limit", and the limits
text shows "requests 2 of 2".

**Acceptance Scenarios**:

1. **Given** a job with a request limit of 2 and 4 variants that each need one request, **When** it runs, **Then** two
   variants run and the other two are recorded "not run (request limit)".
2. **Given** an offline native engine, **When** the limits are shown, **Then** the text states that no provider request
   is made and the provider limits do not apply.
3. **Given** a generator that reports no token usage, **When** usage is shown, **Then** tokens read "unknown" for that
   variant, not 0.

---

### User Story 3 - Jobs survive closing and reopening (Priority: P1)

The musician closes MidiGenesis (or it crashes) during or after a job. On reopen the job and its results are listed
again exactly as saved: finished variants with their candidates (loadable and hash-verified), variants that did not run
and the reason, and variants that were in progress when the application stopped, shown as interrupted. Nothing runs by
itself on reopen; the musician may explicitly continue the job, which runs only the variants that have no result yet.

**Why this priority**: The acceptance criterion "persistent job and candidate results".

**Independent Test**: Over a real project file, run 2 of 4 variants, stop, reopen in a new process instance: the job
lists 2 stored candidates and 2 variants without result, no generator call happens on reopen, and continuing runs
exactly variants 3 and 4.

**Acceptance Scenarios**:

1. **Given** a finished job, **When** the project is reopened, **Then** the job, its variant rows and its candidates are
   listed identically and every candidate loads with verified hashes.
2. **Given** a job interrupted after variant 2, **When** the project is reopened, **Then** variants 3..N are shown
   "not run yet", the job reads "interrupted", and no generation starts until the musician presses Continue.
3. **Given** the musician presses Continue, **When** the job runs again, **Then** only variants without a result run;
   finished variants are never generated again.

---

### User Story 4 - Keyboard and screen-reader use (Priority: P2)

Every control (count, seed, tracks, engine, limits, Generate, Continue, results list) is reachable with the keyboard,
has an accessible name and description, and the status line announces in words what happened (saved job, variants
stored, stopped by which limit, refused variants). States are never shown by color alone.

**Why this priority**: Section 4 accessibility; required by MG-465 later but cheap to build in now.

**Independent Test**: Offscreen widget test walks the tab chain and reads names, descriptions and status text.

### Edge Cases

- Count outside 1..8, seed outside 0..2^53-1, empty or unknown track list, tracks outside the task scope: refused
  before anything is stored, with a message naming the field.
- Task already final (succeeded or cancelled) or session closed, paused or cancelled: generation refused.
- Read-only project (second instance): the panel shows existing jobs and results but generation is disabled with the
  reason.
- Locked track in the selection: refused before the job is stored (selective regeneration never touches locked tracks).
- Agents cannot request jobs: only the person starts or continues a job.
- Storage failure while saving a candidate or its result: nothing is claimed saved, the variant stays interrupted (its
  start record has no result), the job stops and the panel shows the storage error; continuing later reruns it under
  the interrupted-variant rule.
- Base revision moved since the task was assigned: variants are generated against the task's assigned base revision
  (the candidate records that base), so later approval follows the existing stale-base checks.
- Cancel during a job: the remaining variants are recorded "not run (cancelled)"; finished candidates stay.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to request a variant job for one task: count 1..8, base seed, tracks (1..8, each
  an existing, unlocked track inside the task scope), engine (offline native, the default) and limits (maximum provider
  requests, maximum tokens, maximum elapsed seconds; 0 = no limit for tokens and time; requests limit 0 means no
  provider request may be made).
- **FR-002**: Variant i (0-based) MUST use seed base + i; seeds are listed in the job record.
- **FR-003**: The job record MUST be stored durably before the first variant runs; if it cannot be stored nothing runs.
- **FR-004**: Every variant result MUST pass the existing result checks (scope, locks, valid notes) before it is
  stored; accepted variants MUST be stored as candidates of the task (never on main) before they are listed.
- **FR-005**: Every variant MUST get exactly one durable result row: stored (with candidate record hash and whether it
  was new or identical to an earlier one), refused (check code; a result without any note change is refused with
  "no change"), failed (error code), or not run (reason: request
  limit, token limit, time limit, cancelled).
- **FR-006**: The limits and actual use (requests, tokens or unknown, elapsed seconds) MUST be visible before, during
  and after the job, together with which limit stopped it, if any.
- **FR-007**: Reopening MUST rebuild the job list, variant rows and candidates from durable records only and MUST NOT
  run any variant; a job with variants lacking a result reads "interrupted" (if it had started) or "requested".
- **FR-008**: Continuing a job MUST be the person's explicit action and MUST run only variants without a result row.
  An interrupted variant of a provider-backed job runs again only with the person's acknowledgement that the earlier
  request may already have been charged.
- **FR-008a**: Limits MUST be cumulative over every run of a job (stored usage is summed; restart never resets them);
  unknown token usage counts at its worst-case reservation.
- **FR-009**: Only the person may request or continue a job; agents and the system are refused.
- **FR-010**: Generation MUST be refused for final tasks, for closed, paused or cancelled sessions and on read-only
  projects, with a reason the panel shows.
- **FR-011**: The panel MUST NOT change the accepted song or any session task state; approval stays with the existing
  approval paths.
- **FR-012**: Every control MUST have an accessible name and description and be keyboard reachable; result states MUST
  be stated in text.

### Key Entities

- **Variant job**: task, count, base seed, seeds, tracks, engine label, provider profile, limits, requesting person,
  time; identified by the id of its job record; stored as an append-only record on the task.
- **Variant start**: job, index, seed, time; written before the variant runs (a start without a result = interrupted).
- **Variant result**: job, index, seed, outcome (stored, refused, failed, not run), candidate record hash, new or
  identical, check or error code, reported tokens (or unknown), requests used.
- **Candidate**: the existing MG-363 candidate record of the task (score version on its own candidate branch, patch,
  provenance with role, provider profile, model label, mock flag).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A 3-variant offline job stores 1 job record before any variant runs and exactly 3 result rows; every
  stored variant is loadable with verified hashes after reopen in a new instance.
- **SC-002**: With a request limit of 2 and 4 variants needing one request each, exactly 2 provider calls are made and
  2 variants read "not run (request limit)".
- **SC-003**: Reopening a project with an interrupted job makes 0 generator calls; continuing runs exactly the missing
  variants.
- **SC-004**: The main branch head is byte-identical before and after every job in the tests.
- **SC-005**: The limits text names every limit and the actual use; unknown token usage never reads as 0.

## Assumptions

- The default engine is the offline native selective regeneration engine (MG-113) applied to the chosen tracks in the
  task region with each variant's seed; a provider-backed generator can be plugged in by the host through the same job
  service, with its own consent and budget path (MG-482/485); this feature tests that path with mocks only.
- Count limit 8 matches existing proposal limits (workbench kMaxProposals, bass candidates).
- The panel is a standalone widget driven by the workspace and session services; placing it in the Studio 2.0 shell
  belongs to the composer journey integration (MG-466).
- No real provider call is made in this feature's tests.

## Non-goals

- Approving, rejecting or comparing candidates (MG-454/455, MG-497..511).
- Audio audition of variants.
- New provider routing, consent or budget storage (reused as they are).
