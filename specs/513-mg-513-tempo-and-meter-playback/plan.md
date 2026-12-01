# Implementation Plan: MG-513 Tempo and meter playback

**Branch**: worktree branch (spec dir `513-mg-513-tempo-and-meter-playback`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Dependency**: MG-512 (shared transport) is done in this branch. The phase divergence ahead of MG-497..MG-511 is recorded in the MG-512 plan.

## Summary

The new functions are additive and do not change existing behaviour:

- `mg::TimeMap` in `include/midigenesis/core/time.h` and `src/core/time.cpp` (mg_core, Qt-free) gets these members:
  - `Rational tickToMicros(Tick) const` (exact, `time.overflow` guard)
  - `Tick microsToTick(std::int64_t) const` (floor)
  - `MusicalPosition positionAt(Tick) const`
  - `Result<Tick> tickAt(const MusicalPosition&) const`
  - `MusicalPosition positionAtSeconds(double) const` (floor)
- Free functions are `formatPosition` (`"bar.beat.tick"`, 1-based bar and beat) and `parsePosition`.
- The reference fixture is `tests/fixtures/tempo_map/reference_v1.json`. It is checked by `tests/unit/test_tempo_position.cpp` (QtTest reading it with QJsonDocument), and its expected values are recomputed by the independent `tests/oracles/tempo_map_oracle.py` (Python `fractions`, CTest `oracle.tempo_map`). The Qt-free `tests/core_standalone/tempo_position_check.cpp` covers the core-only preset (`core.tempo_position_standalone`).
- The transport: `TransportService` stores the `TimeMap` of the loaded material at claim time. A new `musicalPosition()` returns the bar/beat/tick of the playhead, and `describe()` appends `bar.beat.tick`.
- Playback: `tests/unit/test_tempo_position.cpp::renderOnsetFollowsTempoMap` renders one note after a tempo change with the existing oscillator and checks the first non-zero sample against the exact time.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3.10+ for the oracle (standard library only)
**Primary Dependencies**: mg_core time map (MG-011), audio render (MG-097), TransportService (MG-512)
**Storage**: the fixture JSON (versioned `schema: "midigenesis.tempo_fixture"`, `version: 1`)
**Testing**: see the summary. Overflow uses checked multiply-add on int64 (MSVC has no `__int128`).
**Constraints**: no change to the existing `tickToSeconds`, `secondsToTick`, `tickToBar` or `barToTick` results (FR-005). There is no schema change, so the composition JSON and fixture hashes are untouched.

## Constitution Check

- II Qt-free core: the new conversions live in mg_core. Pass.
- IV Verified MIDI correctness: the reference fixtures are checked against an independent oracle. Pass.
- V Test-first: the red-phase log comes before the implementation. Planned.
- VI Honest claims: render onset is verified on offline buffers only, with no speaker claim. Pass.

Post-design: pass.

## Design

Exact time: with tempo changes (t_i, m_i) sorted and t_0 = 0, the elapsed microseconds at tick T are
`µs(T) = Σ_i (min(T, t_{i+1}) − t_i) · m_i / PPQ`, over the segments with t_i < T. This is accumulated as one int64 numerator over the common denominator PPQ (each term `Δt·m_i` is checked for overflow) and returned as `Rational(num, ppq)` (reduced).

Inverse: µs → tick finds the segment where the cumulative µs·PPQ numerator reaches `us·PPQ` and returns `t_i + floor((us·PPQ − cum_i) / m_i)`. This gives a round trip: for every tick T, `microsToTick(floor(µs(T)))` returns the largest tick whose time ≤ floor(µs(T)), and exact round trips hold whenever µs(T) is an integer. The oracle checks the floor semantics exactly. SC-002 is therefore stated over the rational value: `microsToTickExact(µs(T)) == T`, where `microsToTickExact(Rational)` is the floor on rationals.

Musical position: `positionAt(T)` uses `tickToBar` (existing), then `beat = tickInBar / ticksPerBeat(bar)` and `tick = tickInBar % ticksPerBeat(bar)`. `tickAt` validates `beat < numerator` and `0 ≤ tick < ticksPerBeat` (`time.bad_position`).

## Project Structure

```text
include/midigenesis/core/time.h, src/core/time.cpp      (extended)
include/midigenesis/qt/transport.h, src/qt/transport.cpp (musical position)
tests/fixtures/tempo_map/reference_v1.json              (new)
tests/oracles/tempo_map_oracle.py                       (new, independent)
tests/unit/test_tempo_position.cpp                      (new)
tests/core_standalone/tempo_position_check.cpp          (new)
tests/qt/test_transport_service.cpp                     (musicalPositionFollowsMap)
docs/round3/research/mg-513-tempo-and-meter-playback.md (S481, S085 bibliographic)
```
