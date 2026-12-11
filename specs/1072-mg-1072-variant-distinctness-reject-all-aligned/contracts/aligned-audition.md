# Contract: aligned audition plan (mg_core, namespace `mg::exporter`, ab_audition.h)

```cpp
inline constexpr int kMaxAlignedVariants = 8;
struct AlignedAudition { int bar = 1; std::vector<Tick> originTick; std::vector<double> originSeconds; };
// 2..8 variants (else ab.align.count); bar >= 1 and the origin tick before the end of every variant's last note
// (else ab.align.bar). Pure.
Result<AlignedAudition> planAlignedAudition(const std::vector<const Composition*>& variants, int bar);

struct NoteRelease { int variant = 0, channel = 0, pitch = 0; bool operator==(const NoteRelease&) const = default; };
struct AlignedSwitch { double toSeconds = 0; bool resume = false; std::string text; std::vector<NoteRelease> release; };
// Same musical position in `to` (planAbSwitch rule), never before its origin; release = notes of `from` with
// origin <= start <= tick < end at the position, sorted (channel, pitch), unique. from == to: empty release, same
// position. Index out of range: ab.align.index.
Result<AlignedSwitch> planAlignedSwitch(const AlignedAudition& plan, const std::vector<const Composition*>& variants,
                                        int from, int to, double positionSeconds, bool playing);

struct AlignedStop { std::vector<NoteRelease> release; std::vector<int> allNotesOff; bool cleared = true; double resetSeconds = 0; };
// Stop and cancel: releases of `current` at the position, all-notes-off on every channel of every variant (ascending),
// preview cleared, position back to the current variant's origin.
Result<AlignedStop> planAlignedStop(const AlignedAudition& plan, const std::vector<const Composition*>& variants,
                                    int current, double positionSeconds);
```

Test: `core.audition_align` (AC03 core): recording transport stub plays from the origin, switches, stops and cancels;
asserts common bar/beat, 0 stuck notes, cleared state, refusal codes.
