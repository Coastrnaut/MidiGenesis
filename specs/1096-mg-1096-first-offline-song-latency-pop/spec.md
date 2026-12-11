# Feature Specification: First offline song and latency on the pop slice

**Feature Branch**: `specs/r8-next2` (doc-only Spec Kit branch; spec folder
`specs/1096-mg-1096-first-offline-song-latency-pop`, the ledger `spec_path`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: MG-1096 (Round 8, handle F20-c, group G22, wave 5, start WIN). Plan entry "MG-1096 — F20-c" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; planning note
`docs/lab/engineering/rounds/round8/planning/F20-audition-alternatives-offline.md` §1 (R8F20-AC01, R8F20-AC06), §3
item 6 and §9 (F20-C). Scope: "first offline song and latency on the pop slice; human task or 'not evaluated'; runs
with F41-C". Files: journey assertions only. Predecessors: MG-1073 (audition panels, refusal journey), MG-1066
(eight-bar source to song), MG-1056 (hook checks on actual notes, POP-01). Runs together with MG-1097 (F41-C
preliminary qualification), which consumes this feature's records.

## Clarifications

### Session 2026-12-11

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Which surface does the automated first-song journey drive? → A: The studio in offscreen mode, extending the
  existing first-song and offline pre-acceptance journeys; the owner's human task covers a real window.
- Q: How is "networking blocked" established for the automated journey? → A: With the existing offline
  pre-acceptance mechanism, named in the journey result; if that mechanism cannot be applied on the host, the journey
  refuses to run ("network block unavailable").
- Q: How many timing samples are taken and how are they reported? → A: One cold first sample recorded separately, then
  5 warm samples (or the F06 manifest's count); each sample is listed, with median and maximum per phase; failed
  samples stay in the list.
- Q: What does the preview phase measure? → A: From the play command to the first note-on delivered to the output
  (a null or recording output when no audio device exists); the record states which output was used.
- Q: Where is the combined record kept? → A: As one machine-readable record per candidate SHA in the feature's
  evidence folder, which MG-1097 reads for its offline first-song and speed rows.

## User Scenarios & Testing *(mandatory)*

The users are: a first-time person who installs MidiGenesis with no API key and no network and wants a short pop
sketch they can hear; the owner, who may run that task by hand and record what happened; and the reviewer (QA,
MG-1097) who reads the journey result and the timing record on the exact candidate.

### User Story 1 - First offline song with zero outbound calls (Priority: P1)

On a clean profile, with no provider key stored and the network blocked, the person starts the studio, chooses the
offline path, picks the pop recipe, generates a short sketch, auditions it and exports it as MIDI. Nothing is sent
anywhere; a transport spy counts every attempted outbound call and the count stays zero. The exported file is a
playable MIDI file whose notes match the sketch that was auditioned.

**Why this priority**: the offline default is a constitution rule and the first song is the product's first promise
(R8F20-AC01). Without it the qualification checklist (MG-1097) has no offline first-song row.

**Independent Test**: one automated journey on a temporary clean profile with networking blocked and the transport
spy attached; it reads the exit result, the spy count and the exported file.

**Acceptance Scenarios**:

1. **Given** a clean profile, no stored key and networking blocked, **When** the journey runs quick start, pop recipe,
   generate, audition and export, **Then** it ends successfully, the transport spy count is 0, and the exported MIDI
   file parses with the independent SMF reader and holds at least one note on every track the recipe defines.
2. **Given** the same journey, **When** a planted outbound call is injected into any step, **Then** the spy count is
   at least 1 and the journey assertion fails, naming the step.
3. **Given** the journey, **When** the AI offer appears on the start screen, **Then** the person's offline choice is
   explicit, the offline path is announced in visible text, and no provider is contacted.
4. **Given** the exported file, **When** its note events are compared with the auditioned sketch, **Then** they are
   equal event for event (track, pitch, start, end, velocity, channel).

---

### User Story 2 - Generation, render and preview timed apart (Priority: P2)

On the measurement host, inside a released quiet window, the same pop journey is timed with generation, render and
preview measured as three separate phases. The record states the host, candidate SHA, sample count and the observed
figures against the 60 s first-sketch target, which is a target to measure and never a claim. Outside a quiet window
or off the measurement host the record says "not measured" and gives the reason.

**Why this priority**: R8F20-AC06 needs real figures before any speed wording is written; a wrong or unmeasured
claim is worse than none.

**Independent Test**: a timing record produced by one timed run (or "not measured"), checked for its fields, its
three separate phase figures and the byte identity of the timed output with an untimed reference run.

**Acceptance Scenarios**:

1. **Given** a released quiet window on the measurement host, **When** the timed journey runs N samples, **Then** the
   record lists generation, render and preview separately per sample, plus the host, the candidate SHA and N.
2. **Given** any timed run, **When** its output is compared with an untimed reference run of the same brief and seed,
   **Then** the canonical note events are identical (no duplicate, skipped or corrupt result was traded for speed).
3. **Given** no released quiet window or a different host, **When** the timing step is asked to run, **Then** it does
   not run and the record says "not measured" with the reason.
4. **Given** measured figures above the 60 s target, **When** the record is written, **Then** it reports the figures
   as observed and makes no pass/fail product claim.

---

### User Story 3 - Owner task record or "not evaluated" (Priority: P3)

Where a human task applies (the owner composing a first song by hand), the owner's own record (time, help needed,
kept material, frustration, next change) is attached. When the owner has not run it, the row says "not evaluated";
the tool never infers or invents a human result.

**Why this priority**: human evidence is scarce and optional; its honest absence is enough for qualification, its
fabrication would break the no-fabricated-evidence rule.

**Independent Test**: the record check reads the human-task row and accepts only an owner record with the candidate
SHA or the literal "not evaluated".

**Acceptance Scenarios**:

1. **Given** no owner session, **When** the record is built, **Then** the human-task row is "not evaluated".
2. **Given** an owner record for another SHA, **When** the record is checked, **Then** the row is marked stale, never
   counted as observed.

### Edge Cases

- The pop recipe or a predecessor seam (MG-1066, MG-1056, MG-1073) is missing on the candidate: the journey reports
  "not run: predecessor missing" and fails the qualification row, never a silent skip.
- A provider key exists in the profile from an earlier run: the clean-profile precondition fails before the journey
  starts.
- The network cannot be blocked on the host: the journey refuses to run and reports "network block unavailable"; the
  spy alone is not taken as proof of offline.
- Audio output is unavailable on the test host: preview is exercised through the offline render path and the record
  states that no audio device was used.
- A timed sample crashes or times out: the sample is recorded as failed with its reason; it is not dropped or rerun
  silently.
- The quiet window ends mid-run: samples after the end are discarded and the record says how many were kept.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The first-song journey MUST run in offscreen studio mode on a clean profile with no stored provider key
  and with outbound networking blocked by the existing offline pre-acceptance mechanism (named in the result), and
  MUST refuse to start when either precondition does not hold.
- **FR-002**: The journey MUST cover quick start, the offline choice, the pop recipe, generation of a short sketch
  (at most 8 bars), audition and MIDI export, in that order.
- **FR-003**: Zero outbound MUST be proven twice: inside the process, a transport spy counts every attempted outbound
  call, host lookup and network object; outside it, the offline probe's verdict covers the process tree. The journey
  MUST fail when any spy count is above 0 or the probe reports a violation, and MUST name the step.
- **FR-004**: The offline choice MUST be explicit and announced in visible text; no provider MUST be contacted and no
  silent fallback or retry MUST occur.
- **FR-005**: The exported MIDI MUST be read by the independent SMF reader, and its note events MUST equal the
  auditioned sketch event for event.
- **FR-006**: A planted outbound call MUST make the journey fail (negative test).
- **FR-007**: The timing step MUST time generation, render and preview as three separate phases on the same host, per
  sample, and MUST record host id, candidate SHA, sample count and each figure. It MUST take one cold first sample,
  reported separately, then 5 warm samples (or the F06 manifest's count), and report median and maximum per phase
  with failed samples kept in the list. Preview is measured from the play command to the first note-on delivered to
  the output, and the record names the output used.
- **FR-008**: The timing step MUST run only on the measurement host inside a released quiet window; otherwise it MUST
  write "not measured" with the reason and MUST NOT start any timed work.
- **FR-009**: A timed run's canonical note events MUST equal those of an untimed reference run of the same brief and
  seed; a difference MUST fail the timing record.
- **FR-010**: The 60 s first-sketch figure MUST be reported only as a target beside observed figures; no record or
  document produced by this feature MUST state it as achieved.
- **FR-011**: The human-task row MUST hold either an owner record bound to the candidate SHA or the literal
  "not evaluated"; a record for another SHA MUST be marked stale.
- **FR-012**: The feature MUST add journey assertions and record data only; it MUST NOT change generators, the export
  pack, consent or provider code, or CMake presets (owned by F14/F19, F11/F22, F10/F39, F27).
- **FR-013**: The journey, timing and human-task results MUST be written as one machine-readable record per candidate
  SHA in the feature's evidence folder, which MG-1097 reads for its offline first-song and speed rows.

### Key Entities

- **First-song journey result**: steps run, offline-choice text seen, spy count, export path, event-equality verdict,
  candidate SHA.
- **Timing record**: host id, candidate SHA, quiet-window id or "not measured" reason, per-sample generation, render
  and preview figures, failed samples with reasons, the 60 s target as a separate field.
- **Human-task row**: owner record fields (time, help, kept material, frustration, next change) with SHA, or
  "not evaluated", or "stale".

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The first-song journey completes with 0 outbound calls on a clean, network-blocked profile in 100% of
  its runs on the candidate.
- **SC-002**: A planted outbound call is caught in 100% of negative runs.
- **SC-003**: The exported song matches the auditioned sketch for 100% of note events.
- **SC-004**: Every timing record holds three separate phase figures per sample, or "not measured" with a reason; 0
  records state the 60 s target as achieved.
- **SC-005**: Timed and untimed outputs are identical in 100% of compared samples.
- **SC-006**: The human-task row is never filled by the tool: 0 inferred human results.

## Assumptions

- MG-1066 (eight-bar source to song), MG-1056 (hook checks) and MG-1073 (refusal journey and audition stop) are done
  on the candidate before implement; this spec may run specify..tasks earlier (schedule rule 2).
- The pop recipe is the F19 initial recipe on the candidate; "short sketch" means at most 8 bars.
- The transport spy is the existing transport counter seam; MG-1078 (F39 transport spy) is reused when present, and
  this feature adds only assertions.
- The measurement host and quiet windows are those released by the PM; F06's sample manifest names the sample count
  (default 1 cold plus 5 warm samples when the manifest gives none).
- Start WIN: no timed work and no human task before Sat Dec 12 23:59 EST.
