# Feature Specification: MG-296 VisualCore/projectM interchange

**Feature Branch**: `worktree-agent-ae2b2a78c18120107` (spec directory `296-mg-296-visualcore-projectm-interchange`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-296 VisualCore/projectM interchange: Preserve existing visual metadata export and validate optional real integration with local projects. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Timestamp alignment test and observed integration separate. Use existing MidiGenesis code and preserve historical gates. Context: MG-130/MG-131 already export `midigenesis.visual-events` v1 (byte-stable fixture) and an audiovisual package (composition.mid, preview.wav, visual_events.json, av_manifest.json). MG-296 adds a documented, versioned visualiser feed `midigenesis.visual-feed` v1 (frame clock, per-frame audio sample ranges, section cues for preset changes, beat/downbeat cues with energy, file hashes), an independent timestamp alignment oracle, a stub-testable projectM driver, and a runtime loader that loads libprojectM 4.x from a user-configured absolute path (no link-time dependency, no download, no network), renders frames offscreen and reports frame counts, timings and checksums. Owner approval 2026-11-30: the owner approved installing projectM (LGPL-2.1) from its official source into a directory outside the repository; nothing is distributed or committed. The observed real integration (opt-in test label real-projectm, evidence under .autonomy/evidence/MG-130/real-projectm/ and .autonomy/evidence/MG-296/) is recorded separately from the timestamp alignment test; no visual-quality claims. VisualCore is not available on this host. Default build and all default tests must pass without projectM."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. The only approval relied on is the owner's
2026-11-30 approval to install projectM (LGPL) from its official source outside the repository. Genuine blocker
recorded, not worked around: VisualCore is not available on this host, so no VisualCore integration is run.

- Q: Where does the feed live and how is it produced? → A: A separate file `visual_feed.json` written next to an existing audiovisual package (`exportVisualFeed(avDir, fps)`); the package's four files and its manifest stay untouched, and the feed is not listed in `av_manifest.json` (it lists their hashes instead). Default frame rate 30 fps; accepted 1..240.
- Q: What exactly does the alignment test compare, and what tolerance applies? → A: An independent standard-library checker re-derives every frame range from the WAV header (rate, frame count) and every cue from `visual_events.json` (section `startSeconds`, beat `seconds`) with exact integer arithmetic; tolerance is zero samples and zero frames. It also confirms each section cue sample equals the `av_manifest.json` alignment point sample.
- Q: How is the library path configured and what is refused? → A: Command line `--projectm <absolute path>` of the host tool, and the CMake cache path `MIDIGENESIS_PROJECTM_LIBRARY` (empty by default) that alone registers the `real-projectm` test. Relative paths, missing files and directories are refused; the loader uses an explicit-path load restricted to the library's own directory plus system directories (needed for its runtime dependency), never the current directory or PATH.
- Q: How are presets chosen for the observed run? → A: User-supplied preset file paths (`--preset`, repeatable); section `k` uses `presets[k mod count]`; with no presets projectM's built-in idle preset is used. The evidence run uses the minimal test presets shipped in the official projectM 4.1.8 source release, referenced in place (never copied into the repository).
- Q: What counts as a pass for the observed integration and how are frames checked? → A: Library loaded and version read, all requested frames rendered (host default 240 at 640x360; the opt-in test and evidence run request every frame of the piece so every section cue is exercised), every sampled frame (every 30th and the last) hashed with SHA-256 over RGBA pixels, at least one sampled frame non-blank (a pixel differing from the first pixel), and at least two distinct sampled checksums. Timings are reported (min/median/p95/max per frame) but are not budgets. No quality judgement is made.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Versioned visualiser feed with proven timestamp alignment (Priority: P1)

A user who has exported an audiovisual package wants a single, documented, versioned feed file that tells any
visualiser, frame by frame, which audio samples belong to that frame, where sections start (so the visualiser
can change scene or preset there), and where beats and downbeats fall with their energy. Every time in the feed
must agree with the existing visual events document and with the rendered audio file.

**Why this priority**: The acceptance names a timestamp alignment test first; the feed is the interchange that
both the sample adapter and the real projectM run consume. It is useful without projectM installed.

**Independent Test**: export a reference package, write its feed, and have an independent checker (not the
product code) re-derive every frame range and cue from the visual events document and the audio file header;
zero mismatches are allowed.

**Acceptance Scenarios**:

1. **Given** an audiovisual package, **When** the feed is written at 30 frames per second, **Then** frame `f` covers audio samples `[floor(f * rate / fps), floor((f + 1) * rate / fps))`, the frames tile the whole audio without gaps or overlap, and the last frame ends exactly at the audio length.
2. **Given** a section starting at `t` seconds in the visual events document, **Then** its cue has `sample = round(t * rate)` and `frame = floor(((sample + 1) * fps - 1) / rate)` (the frame f with `start(f) <= sample < start(f + 1)`) and lies inside that frame's sample range.
3. **Given** a beat with energy `e`, **Then** the beat cue carries the same tick, seconds, downbeat flag and energy, and the same frame/sample mapping.
4. **Given** the feed, **Then** it records the SHA-256 of `preview.wav` and `visual_events.json`; a changed file makes validation fail.
5. **Given** the existing visual events fixture and audiovisual export, **When** MG-296 is built, **Then** the fixture and export are byte-identical to before (historical gates preserved).

---

### User Story 2 - Drive projectM from the feed without projectM installed (Priority: P1)

A developer wants the logic that feeds audio to projectM and switches presets at section cues to be testable
on any machine, including continuous-integration hosts with no projectM and no graphics adapter.

**Why this priority**: The default build and every default test must pass without projectM; the driving logic
still needs proof.

**Independent Test**: run the driver against a stub library (a test-only library exposing the same entry
points) and check the recorded calls: audio per frame equals the feed's sample range, preset loads happen on
exactly the cue frames, the instance is always released.

**Acceptance Scenarios**:

1. **Given** a stub library, **When** the driver runs N frames, **Then** it submits exactly the feed's samples for each frame before rendering it, in order, and renders N frames.
2. **Given** a preset list and section cues, **Then** the preset for section `k` (`presets[k mod count]`) is loaded on the cue frame of section `k`, and only then.
3. **Given** a library lacking a required entry point, **When** loading, **Then** loading fails with a typed error naming the missing entry points and nothing is called.
4. **Given** a path that is relative, missing, or not a library, **Then** loading fails with a typed error and no fallback location is searched.

---

### User Story 3 - Observed real projectM integration, recorded separately (Priority: P2)

The owner wants evidence that a real, locally installed libprojectM can consume a MidiGenesis piece: the library
is loaded from the configured path, the rendered audio of a generated piece is fed to it, frames are rendered
offscreen, and frame counts, timings and checksums are recorded together with the library version and hash.

**Why this priority**: It is the separate real-validation item of MG-296 and of round-1 MG-130; it depends on
an owner-approved local install and a graphics adapter, so it is opt-in and never part of the default gate.

**Independent Test**: with the opt-in configuration pointing at the installed library, run the labelled test;
the report lists library version, library SHA-256, frames rendered, per-frame timing statistics and checksums of
sampled frames, and at least one sampled frame is non-blank.

**Acceptance Scenarios**:

1. **Given** the opt-in path is not configured, **Then** the real-integration test is not registered and the default suite does not mention it as passed.
2. **Given** the installed library, **When** the real run renders frames, **Then** the report states counts, timings and checksums only; it makes no claim about visual quality.
3. **Given** the real run, **Then** its evidence is stored under `.autonomy/evidence/MG-130/real-projectm/` and `.autonomy/evidence/MG-296/` separately from the timestamp alignment test results.

### Edge Cases

- Audio shorter than one frame: the feed has exactly one frame covering all samples; zero-length audio is refused.
- Frame rate outside 1..240 or a sample rate outside 8000..192000: refused with a typed error.
- A section that starts at the very last sample, or several cues in the same frame: cues keep their order; the last section cue in a frame selects the preset for that frame.
- Visual events document of an unknown version, or with mismatched audio rate: refused (no partial feed is written).
- Feed target file already exists: refused; nothing is overwritten.
- The driver is asked for more frames than the feed has: it stops at the feed's frame count.
- The real library loads but cannot create an instance (no graphics context): typed error, instance never used, library unloaded.
- No graphics adapter offers the required OpenGL 3.3 context: the host tool exits with a graphics error (exit 5), renders nothing and reports no pass; the default suite never needs a graphics adapter.
- The renderer produces only blank frames: the real test fails (non-blank is required for a pass), and the report says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST keep the `midigenesis.visual-events` v1 output, its checked-in fixture and the audiovisual package format byte-identical; existing tests and oracles keep passing unchanged.
- **FR-002**: The system MUST produce a feed document `midigenesis.visual-feed`, version 1, from an audiovisual package (visual events document + rendered audio), containing: frame rate, sample rate, channels, total audio samples, frame count, the frame-clock rule, file references with SHA-256, section cues and beat cues (each with tick, seconds, sample, frame).
- **FR-003**: The frame/sample mapping MUST use integer arithmetic only: frame `f` starts at `floor(f * rate / fps)`; cue sample `= round(seconds * rate)` clamped to the audio; cue frame `= floor(sample * fps / rate)`.
- **FR-004**: The system MUST validate a feed: schema id and exact version (unknown versions refused), ranges, ordering, cue/frame consistency, and optionally the referenced file hashes.
- **FR-005**: Writing a feed MUST be atomic and MUST refuse to overwrite an existing feed file.
- **FR-006**: An independent checker (standard-library script, no product code) MUST re-derive every frame range and cue from the visual events document and audio header and report zero mismatches for the reference package (the timestamp alignment test).
- **FR-007**: The projectM driver MUST operate only through a table of entry points (create, destroy, window size, audio submission, preset load, render, version), so a stub can stand in for the real library.
- **FR-008**: The driver MUST submit each frame's audio before rendering that frame, load the section preset on its cue frame, honour a frame limit, and always release the instance, including on error.
- **FR-009**: The runtime loader MUST load the library only from an explicit absolute path supplied by the user (command-line option or opt-in build configuration), MUST NOT search other locations for it (its own runtime dependencies resolve only from the library's directory and System32, never the current directory or PATH), MUST resolve all required entry points or fail listing the missing names, and MUST record the library file's SHA-256 and reported version. A file that is not a `.dll` PE image MUST be refused with a typed error before the operating-system loader sees it, and system error dialogs MUST be suppressed while loading, so no test or user action can raise a modal dialog (lead requirement 2026-11-30).
- **FR-010**: The product MUST have no link-time dependency on projectM; building and running the default tests MUST NOT require projectM, its headers or a graphics adapter.
- **FR-011**: The real-integration host MUST render frames offscreen and report: library path, SHA-256 and version, frame size, frames rendered, per-frame render time (min, median, p95, max), total time, and SHA-256 plus non-blank pixel counts of sampled frames.
- **FR-012**: The real-integration test MUST be opt-in (registered only when the library path is configured) and labelled `real-projectm`; its pass requires all requested frames rendered, at least one non-blank sampled frame and at least two distinct sampled-frame checksums.
- **FR-013**: The product MUST make no network connections and MUST NOT download anything; projectM, its dependencies and any presets are installed by the user outside the repository and are never committed or distributed.
- **FR-014**: Documentation MUST describe the feed format, the loader configuration, the separation between the alignment test and the observed integration, and that VisualCore integration was not performed.
- **FR-015**: The license register MUST record projectM (LGPL-2.1) and its required runtime dependency as optional, user-installed, dynamically loaded and not distributed.

### Key Entities

- **Visual feed (v1)**: frame clock, audio facts, file references with hashes, section cues, beat cues.
- **Cue**: kind (section or beat), label/index, tick, seconds, sample, frame, energy and downbeat (beats), preset slot (sections).
- **Entry-point table**: the set of library functions the driver needs; filled by the stub or the runtime loader.
- **Drive report**: frames rendered, samples submitted, preset loads (frame, preset), version string.
- **Real-run report**: library identity (path, hash, version), frame size, timings, sampled-frame checksums and non-blank counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The independent alignment checker reports 0 mismatches over every frame and cue of the reference package (timestamp alignment test).
- **SC-002**: 100% of the pre-existing visual tests and oracles pass with byte-identical fixtures.
- **SC-003**: Stub-driven runs show 100% agreement between submitted audio and the feed's per-frame sample ranges, and preset loads on exactly the cue frames.
- **SC-004**: The full default test suite passes on a machine without projectM, and the core-only build and tests pass.
- **SC-005**: On this development host, an observed real run renders at least 120 frames offscreen with at least one non-blank sampled frame, and the evidence records library version, library SHA-256, frame count, timing statistics and frame checksums.
- **SC-006**: No visual-quality claim appears in documentation or evidence.

## Assumptions

- The approved projectM version is the latest official release (4.1.8) built from its official source tarball with the native compiler; on Windows it needs the GLEW runtime (permissive license) from its official release. Both live under `%LOCALAPPDATA%\MidiGenesis\third_party\`.
- Presets for the real run are the minimal test presets shipped inside the official projectM source release (same license); none are copied into the repository.
- VisualCore is not installed and is not available; its integration remains `not_performed`.
- The feed is derived from the existing audiovisual package; no new audio renderer or MIDI semantics are introduced.
- The `integrations` block of `av_manifest.json` describes only what the package export itself performed, so it stays `not_performed` (byte-stable v1); the observed projectM run is recorded in the host report and the evidence directories, and the guide states the observed status.
- The feed, driver and host only read packages; they never modify compositions, so track/chord/note locks are unaffected.
- No GUI control is added in this feature; configuration is by command-line option and opt-in build setting.
