# Research: Lossless decompile of same-pitch overlapping notes (MG-665)

## R1 Where the loss happens
- Decision: the only overlap drop in decompile is the per-track `busyUntil` check in src/mgl/decompiler.cpp (report
  kind `mgl.decompile.overlap`); `roundtripProjection` drops the same notes, so existing roundtrip tests could not see
  the loss.
- Rationale: X8 (docs/lab/paper/exp/x8-results.md) attributes all 8 lost events in 2 of 183 plans to this warning.
- Alternatives: none needed.

## R2 Representation of overlapping notes
- Decision: sibling overflow lane TRACK (same role, channel, program), named `<track>_overlap`.
- Rationale: same-pitch overlap on one track is ambiguous as MIDI note on/off pairs and the MGL PATCH validator
  refuses it (`mgl.patch.overlap`); a sibling track needs no new language construct (Clarification Q1).
- Alternatives considered: (a) shorten the earlier note (lossy for durations); (b) new MGL `LANE` construct (rejected:
  new language construct, out of scope); (c) a separate track per overlapping note (more tracks than needed).

## R3 Lane placement in the plan
- Decision: lanes after all original tracks.
- Rationale: compiled track i stays original track i, `trackNames` stays aligned; inputs without overlaps unchanged.
- Alternatives: interleave lanes next to their track (nicer reading, shifts indices; rejected).

## R4 Comparison for tests
- Decision: lossless projection option (keep every note, full sort key) plus a fold helper mapping lanes back by name.
- Rationale: the default projection hides overlaps by design; keeping it unchanged keeps other tests stable (FR-010).

## R5 Fixtures
- Decision: copy the two X8 plans byte-for-byte from MG-286 recorded Qwen evidence with sha256 in SOURCES.md; planted
  fixture as a composition JSON (hand-written, readable by `compositionFromJson`).
- Rationale: plans are small (1.1 KB, 1.5 KB) and compile offline; no provider call.
