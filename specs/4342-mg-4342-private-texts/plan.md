# Implementation Plan: Public texts say what is true about private parts (MG-4342)

**Branch**: `spec/mg-4303-private-marks` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4342-mg-4342-private-texts/spec.md`

Shared documents, not repeated here: [research](../4303-mg-4303-private-marks/research.md), [data model](../4303-mg-4303-private-marks/data-model.md),
[marks](../4303-mg-4303-private-marks/contracts/private-marks.md), [send gate](../4303-mg-4303-private-marks/contracts/send-gate.md),
[tests and planted faults](../4303-mg-4303-private-marks/contracts/route-tests.md), [the person's way](../4303-mg-4303-private-marks/quickstart.md).

## Summary

The pages of the table are changed after the routes obey, in the same batch. A check over all public pages fails when a page returns to the old promise or
announces stage 2. The unused library parts for private bars stay for the open item MG-3941; their headers say what they are not.

## Technical Context

As in the [plan of MG-4303](../4303-mg-4303-private-marks/plan.md): C++20, Qt 6 for window and provider chain, CTest, no new dependency, no database table. Generated lists are made again, never edited by hand.

## Constitution Check

Checked before and after the design; no violation. I and II: no new toolchain, core parts without Qt or network. III and VII: less leaves the program, and a
refusal starts nothing else. IV: MIDI bytes don't change. V: each test has a planted fault with a named log, stand-in providers only. VI: public texts change with
MG-4342 in the same batch.

## Project Structure

| File | Change |
|---|---|
| `docs/guides/privacy-security.md`, `docs/guides/ai-composer.md`, `docs/mcp/README.md`, `docs/cli/README.md` | what a mark does and its limits |
| `docs/architecture/threat-register.json` | the named defence is the gate |
| `src/ai/consent/privacy_summary.cpp`, `src/qt/consent.cpp`, introduction of both servers | the same words |
| `src/ai/consent/context_scope.cpp`, `excluded_bars.cpp`, `src/ai/bar_diff_request.cpp` | stay (MG-3941); a sentence in each header |
| `tests/core_standalone/private_docs_check.cpp` | the check |

## Complexity Tracking

Nothing to justify.
