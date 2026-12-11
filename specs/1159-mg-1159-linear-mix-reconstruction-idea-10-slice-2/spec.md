# Feature Specification: Linear-mix reconstruction (IDEA-10 slice 2)

**Feature Branch**: `round8/specs-s45` (spec folder `specs/1159-mg-1159-linear-mix-reconstruction-idea-10-slice-2`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1159 (engineering allocation draft alloc-eng.md, research table B11, origin IDEA-10 slice 2; priority
P2; batch S5). Scope as drafted: the sum of the stems reconstructs the mix within a stated tolerance under the MG-1158
policy. Acceptance as drafted: `daw.mix_reconstruction`: the residual is below tolerance on fixtures; a planted gain
error fails. Predecessor: MG-1158 (REAPER stems render with an explicit policy: 48 kHz, 32-bit float, stereo, 0 dB gains,
no master-bus effects, dither or normalisation, each stem rendered alone with the mix's exact settings, `stems.json`
manifest beside the MG-1156 receipt). The comparison reads stem and mix audio files only; it measures, it never judges
or claims anything about how the mix sounds. Without receipt evidence from a sandbox run the host part is NOT RUN
(MG-1142 semantics). Owner rules: no manual DAW steps; REAPER is owner-gated (allocation table E).

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: What is the tolerance? → A: The mix reconstructs when the residual RMS is at least 60 dB below the mix RMS and the
  residual peak is at or below -60 dBFS, per channel. For scale: a +1 dB error on one of four equal stems leaves a
  residual about 24 dB below the mix, and a one-sample shift of a 100 Hz tone about 38 dB below, so both fail clearly.
  The value is fixed now, before any host run.
- Q: How are the synthetic planted cases made? → A: Generated at test time from fixed tones and seeded noise (fixed seed
  recorded in the test), 48 kHz 32-bit float stereo, four stems plus their exact sum as the mix; no audio file is
  committed.
- Q: Which audio files are accepted? → A: Only uncompressed WAV with 32-bit floating-point samples, as the MG-1158 policy
  requires; any other format gives `not_run (policy: format)`.
- Q: How is the "largest contributor" named? → A: The stem whose samples are most strongly correlated with the residual
  (absolute normalised correlation at zero lag), reported with that value; it is a pointer for the reader, not a
  verdict.

## User Scenarios & Testing *(mandatory)*

The users are the lead and research, who need evidence that the stems MidiGenesis asks the host to render add up to
the full mix (so a producer can rebuild the mix from them), and the reviewer who checks that the test catches gain or
timing errors.

### User Story 1 - Stems add up to the mix (Priority: P1)

A reconstruction command reads a stems manifest, sums the stems sample by sample, subtracts the full mix and reports
the residual (peak and RMS, in dBFS and relative to the mix) against the stated tolerance.

**Why this priority**: IDEA-10 slice 2; stems that do not add up to the mix are not usable for remixing.

**Independent Test**: run the command on a synthetic stems set whose sum equals the mix exactly; residual is at the
numerical floor and the verdict is `reconstructs`.

**Acceptance Scenarios**:

1. **Given** a stems manifest whose stems sum to the mix, **When** the reconstruction runs, **Then** it reports the
   residual and the verdict `reconstructs`.
2. **Given** a planted stem with +1 dB gain error, **Then** the residual exceeds the tolerance and the verdict is
   `does not reconstruct`, naming the largest contributing stem.
3. **Given** a planted stem shifted by one sample, **Then** the verdict is `does not reconstruct`.

---

### User Story 2 - Policy checks before summing (Priority: P1)

Before summing, the command checks the manifest's policy: equal sample rate, channel count, length and start for all
stems and the mix, floating-point format, no master-bus processing. Any difference stops the comparison with the reason.

**Why this priority**: a sum under a broken policy is meaningless.

**Independent Test**: planted manifests with mismatched sample rate or length stop with the reason.

**Acceptance Scenarios**:

1. **Given** a stem at 44.1 kHz in a 48 kHz set, **Then** the result is `not_run (policy: sample rate)`.
2. **Given** a manifest whose policy says master effects were on, **Then** the result is `not_run (policy: master
   processing)`.

---

### User Story 3 - NOT RUN without host evidence (Priority: P2)

`daw.mix_reconstruction` runs the synthetic planted cases everywhere; its host part reads the latest MG-1158 render in a
named operator evidence folder, and without one it is NOT RUN (skipped), never passed.

**Why this priority**: same host-claim rule as MG-1156/1158.

**Independent Test**: no evidence folder gives skipped for the host part; synthetic cases always run.

**Acceptance Scenarios**:

1. **Given** no evidence folder, **Then** the host test prints NOT RUN, exits 77 and CTest shows skipped.
2. **Given** an evidence folder with a valid MG-1158 render, **Then** the host test reports the residual and passes or
   fails against the tolerance.

### Edge Cases

- A silent stem (role with no notes): contributes zeros; never a reason to fail.
- A mix longer than the stems by the tail: lengths must be equal under the MG-1158 policy; a difference is a policy stop.
- Clipping in the mix file: impossible in floating point under the policy; if any sample exceeds full scale the result
  is reported with a note, not hidden.
- Stereo stems: summed per channel; the residual is reported per channel and as the maximum.
- Host-added latency differences between stems: show up as a residual failure and are reported with the stem's
  recorded latency.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A reconstruction command MUST read a stems manifest, sum the stems per channel and sample, subtract the
  mix and report peak and RMS residual in dBFS and relative to the mix's RMS.
- **FR-002**: The verdict MUST be `reconstructs` when the residual is within the stated tolerance and
  `does not reconstruct` otherwise, naming the largest contributor (FR-011).
- **FR-003**: The tolerance MUST be stated in the report and fixed before any host run; it MUST NOT be changed after a
  run value is seen.
- **FR-004**: Policy checks (sample rate, channels, length, start, floating-point format, no master processing) MUST run
  before summing; a failed check MUST give `not_run (policy: <field>)`.
- **FR-005**: Synthetic planted cases (exact sum, +1 dB gain error, one-sample shift, policy mismatch) MUST run on every
  platform with no host.
- **FR-006**: The host part MUST read the latest MG-1158 render in a named evidence folder; without one it MUST print
  NOT RUN and exit 77.
- **FR-007**: Reports MUST contain measurements only, with no listening or quality claims.

- **FR-008**: The tolerance MUST be: residual RMS at least 60 dB below the mix RMS and residual peak at or below
  -60 dBFS, per channel, fixed before any host run.
- **FR-009**: Synthetic planted cases MUST be generated at test time from fixed tones and seeded noise (seed recorded),
  four stems plus their exact sum, with no committed audio files.
- **FR-010**: Only uncompressed 32-bit float WAV MUST be accepted; other formats MUST give
  `not_run (policy: format)`.
- **FR-011**: The largest contributor MUST be the stem with the highest absolute normalised zero-lag correlation with
  the residual, reported with its value.

### Key Entities

- **Reconstruction report**: manifest sha256, policy check results, residual per channel (peak, RMS), tolerance,
  verdict, largest contributor.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The exact-sum synthetic case gives `reconstructs` in 100% of runs.
- **SC-002**: The +1 dB gain and one-sample shift planted cases give `does not reconstruct` in 100% of runs.
- **SC-003**: 100% of planted policy mismatches stop with the right reason.
- **SC-004**: Without host evidence the host part is skipped in 100% of runs, never passed.

## Assumptions

- MG-1158's policy (floating point, no master processing, equal settings) makes the mix a plain sum of the stems in
  principle; this feature measures how close the host gets.
- The tolerance value is fixed in FR-008 before the first host run.
- Audio files are read with the project's existing audio reading code; no new dependency is downloaded.
