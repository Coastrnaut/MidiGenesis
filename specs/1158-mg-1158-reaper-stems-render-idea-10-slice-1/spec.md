# Feature Specification: REAPER stems render (IDEA-10 slice 1)

**Feature Branch**: `round8/specs-s45` (spec folder `specs/1158-mg-1158-reaper-stems-render-idea-10-slice-1`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1158 (engineering allocation draft alloc-eng.md, research table B11, origin IDEA-10 slice 1; priority
P2; batch S5). Scope as drafted: automated per-role stems from REAPER with an explicit renderer, gain and latency
policy. Acceptance as drafted: `daw.stems_render`: the stem set equals the pack roles; latency and gain are recorded; a
planted missing stem fails. Predecessors: MG-1156 (DAW sandbox and writer receipt), MG-1090 (scripted DAW edit, reimport
and delta compare). Research input (research/paper, input files, not ledger edges): RP-218 comparison C7
(`docs/lab/research-review-audit/after-t6/rp-218-reaper-comparisons.md`): stem set equals the pack roles (names and
count), latency and gain policy fields present, exact set, receipt from MG-1158; research review item 218-3 (major): C7
has no fixtures yet, so this feature defines them. The existing import script can already render one file once through
REAPER's built-in synth (ReaSynth). MG-1159 (linear-mix reconstruction) builds on this feature's policy. Owner rules: no
manual DAW steps; the REAPER install and licence are owner-gated (allocation table E); no listening or quality claims
(audio is measured, never judged).

## User Scenarios & Testing *(mandatory)*

The users are the lead (Windows operator) who runs the scripted render, research (RP-218 C7), and MG-1159, which needs
stems rendered under a stated policy to test mix reconstruction.

### User Story 1 - One stem per pack role, rendered by script (Priority: P1)

The operator runs one command on an exported MIDI pack; the scripted host step renders one audio stem per pack role
(for example drums, bass, chords, melody) plus the full mix, and a stems manifest lists each stem with its role, file
and sha256.

**Why this priority**: IDEA-10 slice 1; stems are what a producer takes into a mix.

**Independent Test**: render the stems fixture; the manifest's stem set equals the pack's role list exactly.

**Acceptance Scenarios**:

1. **Given** the stems fixture pack, **When** the scripted render runs, **Then** one stem per role and one full mix are
   written and the manifest's role set equals the pack's role set (names and count).
2. **Given** a planted manifest with one role's stem missing, **Then** `daw.stems_render` fails naming the role.
3. **Given** a planted manifest with an extra stem for a role not in the pack, **Then** the check fails naming it.

---

### User Story 2 - The render policy is explicit and recorded (Priority: P1)

Every render records its policy: renderer (host build and synth), sample rate, bit depth, channel count, per-stem gain,
master gain, the latency the host reports and how it was compensated, and the render start and length.

**Why this priority**: without the policy, stems from two runs cannot be compared and MG-1159 cannot reconstruct the
mix.

**Independent Test**: a manifest missing any policy field fails the check.

**Acceptance Scenarios**:

1. **Given** a render, **Then** the manifest has every policy field and the receipt names the manifest as a `host`
   output.
2. **Given** a planted manifest without the latency field, **Then** the check fails naming the field.

---

### User Story 3 - NOT RUN without a sandbox, and fixtures for C7 (Priority: P2)

Without a configured sandbox the check is NOT RUN (skipped); the stems fixture pack and planted manifests are written
by a fixture step with sha256 values, closing review item 218-3 for C7.

**Why this priority**: same host-claim rule as MG-1156; research needs the fixtures.

**Independent Test**: run without sandbox (skipped); fixture step writes the fixture pack and planted manifests.

**Acceptance Scenarios**:

1. **Given** no sandbox, **Then** the check prints NOT RUN, exits 77 and CTest shows skipped.
2. **Given** the fixture step, **Then** the stems fixture pack and the planted manifests are written with sha256 values.

### Edge Cases

- A role with no notes in the song: its stem is still rendered (silent) and listed, so the set stays equal to the pack.
- Two tracks sharing one role: rendered into one stem for that role; the manifest lists both source tracks.
- Host latency reported as zero: recorded as 0 with the compensation "none needed".
- A render that ends early (timeout): the manifest is incomplete and the row is not_run, never partial pass.
- Sample-rate mismatch between stems: a failure of the policy, reported by the check.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST provide one scripted command that renders one stem per pack role plus the full mix with
  no manual step.
- **FR-002**: A stems manifest MUST list, per stem: role, source tracks, file, sha256, length in samples.
- **FR-003**: The manifest MUST record the render policy: host build, synth, sample rate, bit depth, channels, per-stem
  gain, master gain, reported latency, compensation applied, render start and length.
- **FR-004**: `daw.stems_render` MUST fail when the stem role set differs from the pack role set (missing or extra) or
  any policy field is missing, naming each problem.
- **FR-005**: Every render MUST produce an MG-1156 receipt listing the stems and manifest as `host` outputs.
- **FR-006**: Without a sandbox the check MUST print NOT RUN and exit 77.
- **FR-007**: The fixture step MUST write a stems fixture pack and planted manifests (missing stem, extra stem, missing
  latency field) with sha256 values; a planted-manifest test MUST run without a host on every platform.
- **FR-008**: No report or help text MUST make a listening or quality claim about the stems.

### Key Entities

- **Stems manifest**: pack id and sha256, policy fields, list of stems.
- **Stem**: role, source tracks, file, sha256, length in samples.
- **Render policy**: host build, synth, sample rate, bit depth, channels, gains, latency and compensation, start and
  length.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The stems fixture renders with a stem set equal to the pack roles (names and count) in 100% of runs.
- **SC-002**: 100% of planted bad manifests are rejected with the right reason.
- **SC-003**: 100% of policy fields present in every real render's manifest.
- **SC-004**: 0 manual steps; without a sandbox the check is skipped in 100% of runs.

## Assumptions

- "Pack roles" are the roles in the exported MIDI pack's role map (the production export).
- REAPER's built-in synth is the default renderer because it needs no extra install; any other renderer is an owner
  decision.
- MG-1159 reads this manifest and policy to test reconstruction.
