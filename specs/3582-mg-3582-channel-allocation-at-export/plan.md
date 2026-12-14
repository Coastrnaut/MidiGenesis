# Implementation Plan: Channel allocation at export

**Branch**: `feat/mg-3580-3584-lane-identity` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

## Summary

A pure planning function in the export library gives every lane a port and a channel: drums on the GM drum channel, lanes keep their document channel when it is free or compatibly shared, then free channels, then compatible shares, then the next port. When more ports are needed than allowed it refuses with the exact number. A second function cuts the song into one song per port. Each track may carry an optional source route, saved only when set, which replay keeps exactly.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core only (export unit; core lanes module for labels)

**Storage**: one optional `source` object per track in the song JSON (absent when unset)

**Testing**: section MG-3582 of `lanes_check`; written and compiled, not run (BUILD-1000)

**Target Platform**: Windows x64, Linux, macOS alike

**Project Type**: library

**Performance Goals**: compatibility test per pair on a shared channel: notes sorted once per lane, linear merge per key; at most 32 lanes x 16 channels x ports

**Constraints**: songs without source routes saved byte for byte as before; no change to the MIDI writer or to existing export commands

**Scale/Scope**: one new file pair in src/export, one field in the core track model

## Constitution Check

- II Deterministic: lanes in stored order, channels in ascending order; no clock, no randomness. Pass.
- III Qt-free core: export unit and core model. Pass.
- Byte-identical outputs: the `source` field is written only when set (MG-438 precedent for `group`). Pass.
- V Tests written, run deferred. Pass with that note.

Checked again after the design: no change.

## Project Structure

```text
include/midigenesis/core/score.h          Track::sourcePort, Track::sourceChannel (-1 = none)
src/core/score.cpp                        "source": {"port", "channel"} written/read only when set
src/workspace/version_diff.cpp            "source" listed as a changed track field
include/midigenesis/export/channel_plan.h new: ChannelPlanOptions, LaneRoute, ChannelPlan, planChannels, portSongs
src/export/channel_plan.cpp               new
tests/core_standalone/lanes_check.cpp     section MG-3582
```

## Design

1. **Model** (FR-007). `int sourcePort = -1; int sourceChannel = -1;` after `group`. JSON: `"source": {"port": p, "channel": c}` only when both are set (a route is both or neither); on read, both present with port >= 0 and channel 0..15, or the song is refused (`schema.range`).
2. **Compatibility** (FR-003). Lanes A and B: same program; controls equal as lists; no pair (a in A, b in B) with a.pitch == b.pitch and [a.start, a.start + max(dur,1)) overlapping [b.start, ...). A group on one channel is compatible with a lane when every member is.
3. **Placement** (FR-001, FR-002, FR-004, FR-005). Ports grow on demand up to 32. For each lane in order (replayed lanes first): candidates = {9} for drums/percussion, else 0..15 without 9. Per port p from 0: (a) document channel if free; (b) first free candidate; (c) document channel if compatible; (d) first compatible candidate. First hit wins; otherwise next port. A replayed lane takes its source route as is (port grows to fit). After placement, ports used > allowed → `export.channels.needs_ports` with the count and the first lane placed on a port beyond the allowed ones (or the first replayed lane with a port beyond them).
4. **Shares**: one line per lane that joined an occupied channel: `'<a>' and '<b>' share port <p+1> channel <c+1>`, labels from laneLabel.
5. **Per-port songs** (FR-006). Copy the song; per port keep only its lanes in song order, set channel to the planned one. Everything else (sections, tempo, key, IDs, locks) unchanged.
6. **Range** (FR-008, edge case). A document channel outside 0..15 → `export.channels.invalid` before planning.

## Complexity Tracking

Nothing to justify.
