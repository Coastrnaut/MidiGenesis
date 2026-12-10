# Implementation Plan: Rhythm guide, swing and kick/bass accents

**Branch**: `round8/mg-1063-1067-rhythm` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1063-mg-1063-rhythm-guide-swing-accents/spec.md`

## Summary

Add the smallest opt-in cross-role seam the master plan asks for (R8F18): an immutable value-type rhythm guide built
from actual kick notes over a half-open tick span, a guided bass operation `bi_kick_guided` version 1 that reads only
that guide plus the normal strategy input, deterministic eighth-pair swing, and a kick/bass relationship diagnostic
that emits MG-1054 finding records. composeSong gains one explicit flag (`coordinatedKickBass`, default false); with
the flag off the code path, random substreams and bytes are exactly today's (pinned by hashes captured before the
change). With the flag on, the Drums role is generated first, each section's bass is guided by that section's actual
kick, bass timing humanization is off, and the final events are checked by the test.

Caller audit (master plan §3.2, verified on this branch): `StrategyInput` carries no other-role events;
`bi_contrary_to_lead` builds `guideLead` (a pitched synthetic lead) and `contraryBass` needs a pitched lead, so drum
pitches are never fed into it. The only caller that holds both drum and bass notes at generation time is the
composeSong role loop, so the seam is a composition-level branch there (chosen over a registry-level adapter, which
would need a guide in every registry caller).

## Technical Context

**Language/Version**: C++20 (MSVC on the Windows platform of record; GCC/Clang/Apple Clang on the dev platforms)

**Primary Dependencies**: existing mg_core modules only: core (score, time), generators (bass_interaction helpers,
song engine, groove, humanize, drums), analysis (MG-1054 findings), midi (SMF writer for test hashes)

**Storage**: N/A

**Testing**: new CTest program `rhythm_guide_check` in the `mg_core_tests` runner (`core.rhythm_guide`), hand tick
tables and hand kick fixtures; default-route parity hashes pinned from this branch before the product change;
existing `core.*bass*`, song and engine golden tests as regression guard

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64 (dev); no platform code

**Project Type**: library (mg_core generators and analysis)

**Performance Goals**: linear in notes; guide lookup by binary search over sorted onsets

**Constraints**: Qt-free, network-free, deterministic; default outputs byte-identical (FR-008); no registry change
(FR-011), so strategy counts, catalogs and engine goldens are untouched

**Scale/Scope**: 2 new headers, 2 new sources, song.h/song.cpp edited (flag + branch), bass_interaction.h exposes two
existing pitch helpers through the new header (no behaviour change), 1 new test, 1 test cmake fragment

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | Plain C++20 in mg_core | PASS |
| II Offline deterministic core | No I/O, network or Qt; seeded substreams; value-type guide | PASS |
| III Modular engines | New operation beside the six bass strategies; old strategies unchanged and selectable | PASS |
| IV Verified MIDI correctness | Final events checked after groove/humanize; no negative ticks; durations >= 1 | PASS |
| V Test-first evidence | Hand tables and pinned default hashes written before the code | PASS |
| VI Honest quality | Relationship is reported as counts and findings; no preference or quality claim | PASS |
| VII Provenance | General groove concepts (swing ratio, kick-bass lock); original rules, no transcription | PASS |
| Studio durable composition | Pure generation; no workspace mutation | PASS |

Post-design re-check: PASS (no new dependency direction: analysis already includes generators headers).

## Project Structure

### Documentation (this feature)

```text
specs/1063-mg-1063-rhythm-guide-swing-accents/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/rhythm_guide.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/rhythm_guide.h      # new: RhythmGuide, makeRhythmGuide, GuidedBassControls,
                                                    #      guidedBass (bi_kick_guided/1), swingNotes
src/generators/textures/rhythm_guide.cpp            # new
include/midigenesis/analysis/rhythm_relationship.h  # new: KickBassRelationship, kickBassRelationship (findings)
src/analysis/rhythm_relationship.cpp                # new
include/midigenesis/generators/song.h               # + ComposeRequest::coordinatedKickBass (default false)
src/generators/song.cpp                             # coordinated branch (generation order, guided bass, no bass
                                                    #   timing humanize); default path unchanged
tests/core_standalone/rhythm_guide_check.cpp        # new
tests/rhythm_guide.cmake                            # new; included from tests/CMakeLists.txt
```

**Structure Decision**: the guide and guided bass live beside bass_interaction in `src/generators/textures`
(capability folder after MG-1030); the diagnostic is an analysis function so it can use the MG-1054 finding record.

## Complexity Tracking

No constitution violation; nothing to justify.
