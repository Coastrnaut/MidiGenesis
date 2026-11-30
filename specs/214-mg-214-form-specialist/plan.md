# Implementation Plan: MG-214 Form specialist

**Branch**: `worktree-agent-aa2f7586cc1d8077c` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

This feature adds `include/midigenesis/orchestration/form_specialist.h` and the Qt-free
`src/orchestration/form_specialist.cpp`, following the MG-213 pattern. It reuses:

- `specialist_util` for transaction dry runs (`detail::dryRun`) and plan-revision dry runs (`detail::planDryRun`);
- `gen::GeneratorRegistry` (contrast strategies by role; the MG-244 `af_*` algorithmic-form strategies for development);
- the metric registry (`form.*`, `longform.*` values reported after a dry run);
- MGL plan nodes (themes, section overrides, section energies).

Parts:

- **Shared measurement** (internal; the review, constraint checks and candidate confirmations all use it):
  - `sectionEvents(track, section, bars)` and `similarity(...)` (transposition-invariant Jaccard over shared bars);
  - `sectionSimilarity(c, a, b)` (mean over pitched tracks with notes in both);
  - `internalReturn(track, section)` (an exact bar recurring later in the section);
  - `climaxOf(c)` (single highest declared energy).
- **`analyseForm(snapshot, options, ctx)`**: per-section profile, roles, scheme, climax, recurrence constraints (scheme
  from a `form` intent constraint plus request constraints), findings, form metrics; optional provider commentary.
- **`proposeForm(snapshot, request, ctx)`**: validates the request, builds per device:
  - return: a revised plan (theme from the reference notes, engine overrides elsewhere) -> `planDryRun`;
  - contrast / development: `adjust_track` engine + `regenerate_phrase` section + engine restored -> `dryRun`;
  - climax: a revised plan with minimal energy changes -> `planDryRun`;
  then checks the allowed region, confirms the device, keeps distinct candidates and ranks them.
- **`formProposal(snapshot, candidate)`**: MG-202 transaction or plan-revision request authored by `form_specialist`.
- **`builtinRoleProfiles()`** gains `form_specialist`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only (MG-202 state, MG-203 role contract, generator registry, MGL compiler and
transactions, metric registry, `specialist_util`).

**Storage**: none

**Testing**: QtTest `test_orch_form`:

- **MGL fixture**: an original inline plan in C major, PPQ 96, 4/4, sections A (6 bars, energy 0.4), B (6, 0.6),
  A2 (6, 0.5), C (6, 0.7); tracks LEAD (`contour_arch`, REGISTER C5..C6), BASS (`bass_root_fifth`), DRUMS.
- **Hand-built scores** (notes placed directly) for return, development, contrast, empty sections and schemes.
- **Independent oracle** in the test: recomputes Jaccard similarity from note lists and checks that no note outside
  the allowed region changed.
- Lock scenarios, a scripted mock provider, a standalone step in `orchestration_core_check`.

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: at most 4 x candidates (<= 32) dry runs; one dry run for return and climax

**Constraints**: deterministic; no Qt, no transport; no copied themes or forms

**Scale/Scope**: 1 header, 1 source, 1 suite, 1 standalone step, docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: no provider needed; commentary optional |
| III Modular engines, safe integrations | Pass: registry strategies only; MGL transactions and plan revisions through MG-202 |
| IV MIDI correctness | Pass: compiler-validated plans; theme durations exact in ticks or the candidate is dropped |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-214/red-phase-build.log` |
| VI Honest quality | Pass: roles are measured similarity classes; metrics reported as estimates, never quality |
| VII Provenance | Pass: S017, S028, S062 (register mapping for MG-214) |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/form_specialist.h  # new
src/orchestration/form_specialist.cpp                # new
src/orchestration/role.cpp                           # + form_specialist profile
tests/unit/test_orch_form.cpp                        # new
tests/core_standalone/orchestration_check.cpp        # + form step
docs/orchestration/form-specialist.md                # new
docs/research/round2-musical-intelligence.md         # + MG-214 note
```

## Complexity Tracking

None.
