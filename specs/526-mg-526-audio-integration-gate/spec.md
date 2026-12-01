# Feature Specification: MG-526 Audio integration gate

**Feature Branch**: `526-mg-526-audio-integration-gate`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-526 Audio integration gate: Full-song playback, region audition, A/B, export and device loss. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Actual renderer evidence; listening/device checks pending unless observed. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-525 and closes the "Playback and instrument experience" phase
(MG-512..MG-526). It adds no new user-facing capability. It is the phase integration gate: an automated end-to-end
check that the phase's features work together on one song in one studio session: the single transport owner
(MG-512), tempo and metre playback (MG-513), instrument preview and browser (MG-514, MG-515), mixer and meters
(MG-516, MG-517), the render cache (MG-518), streaming preview (MG-519), key audition (MG-520), MIDI input, recording
and external output (MG-521..MG-523), the guided export (MG-524) and playback accessibility (MG-525). The song belongs
to the song workspace; rendered audio, meter readings and transport state are session view state; exported files
are derived copies. Nothing in this gate writes the song except the recording step, which goes through the normal
studio edit path.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found;
the real-validation items are owner-pending by design, not blockers of the automated gate.

- Q: Where does the gate run, studio level or core only? → A: Both. A Qt studio-level test (offscreen platform, one `MainWindow`, RUN_SERIAL because it starts the studio) drives the real transport, cache, streaming, meters, preview, key audition, guided export and the MIDI services with mock drivers; a Qt-free core check covers the pure parts (transport state rules, tempo-map bar boundaries, export plan, output schedule safe reset) in every preset, including the core-only build.
- Q: What exactly is the "actual renderer evidence"? → A: The offline oscillator renderer's real output buffer: frame count, sample rate, channels, peak, RMS and a SHA-256 of the 16-bit samples, printed to the test log and copied into the evidence. A FluidSynth render is attempted only if a SoundFont is configured on the host; otherwise the log records "SoundFont render: not run (none configured)".
- Q: How large is the allowed duration difference between rendered audio and the tempo map? → A: The renderer's own release tail as it reports it; the gate computes it from the renderer settings, not a hand-picked tolerance, and prints the measured difference.
- Q: Does the recording step change the song during device loss? → A: No. The take recorded before the input loss is kept for review and not applied; the gate checks the workspace revision and score hash are unchanged after the loss. Keeping a take is covered by MG-522's own tests.
- Q: How are device-loss outcomes labelled? → A: MOCK (simulated driver), never as real hardware. Real unplug, speaker listening and DAW import are listed in the evidence README as OWNER-PENDING with the exact steps for the owner.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Play the whole song and audition a region (Priority: P1)

The musician loads a multi-track song with a tempo change, presses Play, hears the whole song from start to end,
then loops the bridge (a bar range) to listen to it again and steps bar by bar with the keyboard while the status
text tells where the playhead is.

**Why this priority**: Full-song playback and region audition are the core listening journeys of the phase.

**Independent Test**: In the studio (offline platform, no audio device), the song transport renders the song with
the offline renderer; the rendered audio is non-silent, its length matches the song's tempo map, and the loop and
bar steps land on the exact bar boundaries of the tempo map. The status text names the state, bar and owner.

**Acceptance Scenarios**:

1. **Given** a song with a tempo change, **When** the song is played to the end, **Then** the audio duration equals the song's tempo-map duration (plus the renderer's documented release tail, if any) and the transport ends stopped or paused at the end, with an "ended" event.
2. **Given** the bridge range (bars N..M), **When** it is looped, **Then** the loop start and end equal the tempo-map times of those bar boundaries and seeking outside the range keeps the loop.
3. **Given** a playing song, **When** the user presses Next bar and Previous bar, **Then** the musical position moves by exactly one bar and the status text names the new bar.

---

### User Story 2 - A/B a candidate against the song without stale audio (Priority: P1)

The musician switches between the current song (A) and a candidate (B) several times. Each switch preempts the other
owner, already rendered audio is reused, and an edit to the song invalidates only the song audio so the next A plays
the edited song, never stale audio.

**Why this priority**: A/B comparison is how musicians decide; hearing stale audio would mislead the decision.

**Independent Test**: Switching A, B, A, B renders each version once and serves the rest from the render cache;
the PCM fingerprints of A and B differ; after an edit, A renders anew with a different fingerprint while B's is unchanged.

**Acceptance Scenarios**:

1. **Given** A and B rendered once, **When** the user switches A/B four more times, **Then** no further renders happen and each switch preempts the previous owner.
2. **Given** an edit to the song, **When** A is requested again, **Then** the transport refuses to play the stale A, re-renders, and the meters measure the new audio only.

---

### User Story 3 - Instrument preview and key audition share the one transport (Priority: P2)

While the song plays, the musician previews an instrument or clicks a piano key; the song stops for the preview and
no notes keep sounding afterwards, and the song can then resume.

**Independent Test**: Preview and key audition claim the transport or stop it as specified by MG-514/MG-520; after
each, no owner is left playing and the song plays again on request.

---

### User Story 4 - Export what was heard (Priority: P1)

The musician exports the song with the guided export (full-song MIDI, per-track MIDI and audio previews). The exported
MIDI re-imports with the same notes and duration, and the exported song audio preview is the same audio the
transport played for the same instrument source.

**Independent Test**: Run the guided export into a new folder; re-read the MIDI; compare the audio preview's samples
with the transport's rendered song audio (fingerprint and frame count).

---

### User Story 5 - Device loss never leaves sound running or corrupts the song (Priority: P1)

During external MIDI playback the output device disappears; during recording the input device disappears. Playback
stops with no further sends, the take recorded so far is kept for review, the song is unchanged, and the studio says
what happened. The in-app transport keeps working.

**Independent Test**: With the mock MIDI drivers, simulate output loss during playback and input loss during a
take: no message is sent after the loss, every sounding note had its note-off before the loss or the reset was
attempted, the song's revision is unchanged, and the status text reports the loss.

### Edge Cases

- The audio output device is absent (offscreen test host): playback is logical and labelled so; no device result is claimed.
- A song longer than the streaming threshold streams instead of rendering whole; the gate checks the streamed frames equal the whole render for the same content.
- Stop at any point leaves no owner playing and nothing sounding on the MIDI output.
- Export into a folder that already holds files only replaces them after confirmation (MG-524); the gate exports into a new empty folder.
- Exported metadata follows MG-524/MG-295 privacy rules: the gate checks the exported stem metadata contains no absolute path of the export folder.
- If MG-521..MG-525 are not present on the branch, the gate is not run and the feature stays pending (no partial pass).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The gate MUST play a full multi-track song with a tempo change through the studio's single transport and record the actual renderer output: frame count, duration, peak level and a fingerprint of the samples.
- **FR-002**: The gate MUST check the rendered duration against the song's tempo map and the end-of-song behaviour (ended event, no owner playing).
- **FR-003**: The gate MUST audition a bar range by loop and by bar steps and check positions against tempo-map bar boundaries, and the accessible status text after each step.
- **FR-004**: The gate MUST switch A/B between song and candidate at least four times and check render counts, cache hits, preemption events and differing fingerprints; and that an edit invalidates only the song audio.
- **FR-005**: The gate MUST check that meters read only the audio currently loaded and become invalid after invalidation.
- **FR-006**: The gate MUST check streaming of a long song produces the same samples as a whole render.
- **FR-007**: The gate MUST exercise instrument preview and key audition on the shared transport and check nothing is left playing.
- **FR-008**: The gate MUST run the guided export into a new folder and check MIDI round trip (notes, end tick, seconds) and that the song audio preview equals the transport's audio for the same source.
- **FR-009**: The gate MUST simulate MIDI output and input device loss with mock drivers and check: no sends after loss, safe reset attempted, take kept, song unchanged, loss reported.
- **FR-010**: The evidence MUST label each result as ACTUAL renderer output, MOCK device or LOGICAL playback, and MUST list real speaker, DAW import and hardware MIDI checks as owner-pending.
- **FR-011**: A Qt-free core check MUST cover the pure rules the gate relies on (transport ownership and staleness, bar boundaries of a tempo map with a tempo change, export plan paths, safe reset messages) and run in the core-only build.

### Non-functional requirements

- **NFR-001**: No network, no audio device and no MIDI hardware needed; runs on the offscreen platform.
- **NFR-002**: The gate is deterministic (fixed seed fixture); timings are printed as measurements only.
- **NFR-003**: No change to song data except the recording step through the normal edit path; the Qt-free core stays Qt-free.

### Key Entities

- **Render fingerprint**: frame count, sample rate, channels, peak, and a hash of the samples.
- **Gate record**: step, check, outcome and evidence label (ACTUAL / MOCK / LOGICAL / OWNER-PENDING).

### Non-goals

- Human listening, speaker or DAW validation, hardware MIDI devices, latency measurement on real hardware.
- New playback features or UI.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the gate's steps (play, region, A/B, preview, key audition, export, device loss) pass in one run.
- **SC-002**: Rendered song duration differs from the tempo-map duration by no more than the documented tail.
- **SC-003**: A/B switching after the first two renders causes 0 additional renders.
- **SC-004**: 0 MIDI messages sent after a simulated device loss; 0 changes to the song revision from device loss.
- **SC-005**: The exported song audio preview matches the transport audio exactly (same fingerprint).
- **SC-006**: The evidence lists every real-validation item as owner-pending and claims none.

## Assumptions

- The offline oscillator renderer is the "actual renderer" for this gate; a FluidSynth SoundFont render is used only if a SoundFont is configured on the host, otherwise recorded as not run.
- MIDI device loss is simulated with the mock drivers shipped by MG-521/MG-523; a real unplug is owner-pending.
- Region audition uses the existing transport loop and MG-525 bar steps; no new region UI.
