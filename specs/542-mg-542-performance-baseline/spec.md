# Feature Specification: MG-542 Performance baseline

**Feature Branch**: `worktree-agent-a2e7e24cc65b3bdef` (spec directory `542-mg-542-performance-baseline`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-542 Performance baseline: Measure existing Windows studio paint, edit, open, save, generation and playback. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Repeatable machine/build metadata, p50/p95 and memory baseline. Preserve existing functionality and approved Round 3 decisions."

**Context**: The performance phase (MG-542..MG-551) needs a reference point before anything is optimized. Round 2
measured Qt-free core workloads (MG-289 `profile_tool`: compose, MGL compile, metrics, MIDI round trip). Nothing yet
measures what a musician does in the Studio 2.0 window: painting the layered roll, making an edit, opening the song's
workspace, saving it durably, generating a song with the native engine and rendering playback audio. This feature
measures those six journeys on this Windows host, with enough machine and build description that a later run can be
compared fairly, and records the result as the baseline. It changes no product behaviour.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. Owner blocker: no "documented reference host" is
designated; the baseline describes this host only.

- Q: How many repetitions does a baseline run use? → A: 3 warm-ups and 30 timed repetitions per journey (the MG-289 convention); a journey whose probe repetition exceeds 1 s uses 2 warm-ups and 10 repetitions; the CTest smoke uses 1 warm-up and 3 repetitions.
- Q: Where exactly do the edit and save timings start and stop? → A: Edit = from applying one velocity change through the studio document until the change is visible in the document and the roll has repainted (no durable write); save = forcing the pending edit's durable workspace commit until the commit returns; open = attaching an existing workspace directory until its head song is loaded into the document.
- Q: Where is the baseline stored and in what form? → A: Two raw JSON reports (schema `mg.studio.baseline.v1`) and a comparison text under `.autonomy/evidence/MG-542/`, summarized in `docs/round3/research/performance-baseline.md`; it is evidence, not a product file, and nothing reads it at run time.
- Q: When is the host considered loaded? → A: When total CPU load sampled over one second just before or just after the run is above 50%; the report is labelled "loaded host" and still kept, never presented as an idle-host result.
- Q: What does a failed journey produce? → A: The journey entry carries status "failed" with the error code and no timings; the tool exits 1; the other journeys still run.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A baseline of the six studio journeys (Priority: P1)

The owner (or a later performance feature) runs one command on a Release build and gets, for each journey - paint,
edit, open, save, generate, playback - the number of timed repetitions, median (p50), p95, maximum and mean wall time,
and the peak memory of a process that ran only that journey, plus a one-line description of what the journey did.

**Why this priority**: It is the acceptance ("p50/p95 and memory baseline").

**Independent Test**: Run the baseline command with a small repetition count; the report lists all six journeys with
positive timings and memory, and each journey's output hash is identical across its repetitions.

**Acceptance Scenarios**:

1. **Given** a Release build, **When** the baseline command runs, **Then** the report has one entry per journey with
   n, p50, p95, max, mean (milliseconds) and peak working set and peak private bytes (bytes).
2. **Given** a journey whose repetitions do not produce the same result (hash), **When** it runs, **Then** the run
   fails for that journey and says so instead of reporting a timing.

---

### User Story 2 - Repeatable machine and build metadata (Priority: P1)

Every report states the CPU, logical processor count, installed memory, Windows version and build, compiler, Qt
version, build configuration, platform plugin, source revision, timestamp and the host CPU load just before and after
the run, so two reports can be compared and a loaded host is visible.

**Why this priority**: It is the acceptance ("repeatable machine/build metadata").

**Independent Test**: A checker validates a report: every metadata field present and non-empty, configuration
"Release" for a baseline, timestamps in UTC ISO 8601.

**Acceptance Scenarios**:

1. **Given** a report, **When** the checker reads it, **Then** it passes only if all metadata fields and all six
   journeys are present and the statistics are internally consistent (p50 <= p95 <= max, n >= 1).
2. **Given** a report produced by a Debug build, **When** it is offered as a baseline, **Then** the checker refuses it
   as a baseline (timings of unoptimized builds are not a baseline).

---

### User Story 3 - Variance is reported, not hidden (Priority: P2)

The baseline is recorded from at least two complete runs; the evidence states the spread between them per journey
so a reader knows how much of a later difference is noise.

**Independent Test**: The evidence file contains two raw reports and a comparison listing, per journey, both p50
values and their relative difference.

### Edge Cases

- Host busy with other work: the load before/after is recorded and a load above 50% is flagged in the report as
  "loaded host"; numbers are still reported but labelled.
- No writable temporary directory, or the workspace cannot be created: the open/save/edit journeys fail with the
  storage error code; the other journeys still report.
- Audio rendering unavailable (no synthesizer): playback uses the built-in offline renderer that is always present;
  an optional external synthesizer is not used by the baseline.
- No display / offscreen platform: paint still runs (offscreen raster); the platform plugin name is recorded.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The baseline MUST time six journeys: paint (one full repaint of the layered piano roll showing a
  seven-track, 160-bar song), edit (one note change applied through the studio document's edit path, visible
  immediately), save (the durable workspace commit of pending edits), open (attaching an existing workspace and
  loading its head version), generate (a native, offline song generation of a fixed request and seed) and playback
  (rendering one second of preview audio of the song with the built-in offline renderer).
- **FR-002**: Each journey MUST run in its own process (one process per journey) after warm-up repetitions (3 warm-ups
  and 30 timed repetitions by default, 2 and 10 when one repetition exceeds 1 s), so its peak memory belongs to that
  journey only; the report records warm-up and timed repetition counts. A failed journey has status "failed", its
  error code and no timings, and the tool exits 1.
- **FR-003**: For each journey the report MUST give n, p50, p95 (nearest-rank), max and mean wall time in
  milliseconds, peak working set and peak private bytes, and the output hash; repetitions with differing hashes fail
  the journey.
- **FR-004**: The report MUST carry the metadata of User Story 2 and a schema identifier; it MUST NOT contain user
  names, personal paths, account e-mail or keys.
- **FR-005**: A checker MUST validate reports (fields, consistency, Release for a baseline) and is run by CTest.
- **FR-006**: The baseline MUST be offline: no network access, no provider calls, no external synthesizer.
- **FR-007**: All workspace files the journeys create MUST live in a temporary directory removed afterwards; the
  user's projects are never touched.
- **FR-008**: The recorded baseline (two runs, variance comparison, hardware) MUST be stored as evidence and the
  numbers summarized in a design note with their limits.

### Key Entities

- **Journey**: name, description, warm-ups, repetitions, timings, peak memory, output hash, status (ok / failed with
  error code).
- **Baseline report**: schema id, metadata (machine, OS, build, source revision, time, load), journeys.

## Success Criteria *(mandatory)*

- **SC-001**: One command produces a report with all six journeys measured on this host, p50 <= p95 <= max for each.
- **SC-002**: 100% of metadata fields listed in User Story 2 are present in the recorded baseline.
- **SC-003**: The recorded baseline contains two complete runs and a per-journey spread.
- **SC-004**: The checker accepts the recorded baseline and rejects a report with a missing journey, a missing
  metadata field, an inconsistent statistic or a non-Release configuration (negative fixtures).
- **SC-005**: Existing tests remain green; no product behaviour changes.

## Assumptions

- The song for paint/edit/save/open is the deterministic MG-430 stress generator at the MG-431 gate size (7 tracks,
  160 bars, 7,000 notes); larger cases belong to MG-543..MG-545.
- Design targets in AutoCreator section 7 are not asserted here; the baseline only reports.
- This host is not a designated reference host; numbers describe this host only.
- Non-goals: optimization, budgets/gates on timings, GPU paths (MG-544), input latency (MG-545), database scale (MG-546).
