# Implementation Plan: MG-1331 Pin certified only by a matching reply; loopback-bypass proof for the local plan call

**Branch**: `feat/spec-ahead-3` (spec ahead) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Three parts, about 2.5 h in all, no split:
- **A (now, independent, about 1 h)**: one-line core fix in `RecordingProvider::send`: an accepted reply that names no model
  no longer records `pin_held` true; a Qt-free check with two listed models and three scripted replies.
- **B (after MG-1329 is built, about 0.5 h)**: MG-1329's served-model stop gets two codes, `connect.served_model_mismatch`
  and `connect.served_model_not_reported`; the ring-only case is added to MG-1329's check. If MG-1329 is not yet built when
  this is scheduled, the lead may fold B into MG-1329's T004 (ruling needed, see research).
- **C (now, independent, about 1 h)**: the loopback-bypass proof added to the existing local critique check.

## Technical Context

**Language/Version**: C++20; A and B in mg_core (`mg::ai`, Qt-free); C is a Qt test program driving the released
`midigenesis_ws` host (as MG-1459 does)
**Testing**: `mg_core_tests r6_pin_model_check` (tests/core/CMakeLists.txt:317-321), MG-1329's
`cap_0043_key_ring_connect_check` (B), `mg_qt_tests studio_critique_local_ws_check` (tests/cli/studio/critique/critique.cmake)
**Constraints**: stored audits replay unchanged (`pin_held` is read from JSON, audit.cpp:244; `model_reported` absent reads
true, audit.cpp:227); only new recordings change; 0 USD, loopback stand-in only

## Code facts (read 2026-12-22)

- src/ai/consent/audit.cpp:348-359: `rec.model = r.model.empty() ? req.model : r.model;` then
  `rec.modelReported = !(r.ok && r.model.empty())` (MG-3798) and, under a pin, `rec.pinHeld = req.model == pin &&
  rec.model == pin`. An accepted reply with no model therefore gets the pin as `model` and `pin_held` true: the false
  certification of AC-1.
- include/midigenesis/ai/audit.h:119-124 (MG-657): `pinHeld` is "false only when a pin exists and the requested or served
  id differs"; 99-101 `modelReported`.
- include/midigenesis/ai/claude_connect.h:184-195 `ConnectResult` (`pinned`, `statusText` "Connected: <name>"): a list
  check; it writes no call record, so it certifies nothing (FR-001 already holds; the check asserts it).
- MG-1329 (spec ahead, specs/1329-…/tasks.md T004): refuses a reply with a different or empty served model under a pin
  with one code `connect.served_model_mismatch` and stops later sends.
- src/cli/studio/studio_local_endpoint.h:22-56: `parseLocalEndpoint` and `loopbackHostName` (exactly 127.0.0.1, ::1,
  localhost); src/qt/netpolicy.cpp:163 also checks resolved addresses of loopback names.
- tests/cli/studio/critique/critique_local_ws_check.cpp:150-207: fresh project import, no consent exit 8 with zero
  connections, a non-loopback grant exit 7, one POST with the provenance `endpoint` equal to the stand-in origin.

## Design

A. In audit.cpp under `if (pinned)`: `rec.pinHeld = rec.modelReported && req.model == pin && rec.model == pin;`. Failed
   calls (not ok) keep today's value (no answer is certified or uncertified by this feature).
B. In MG-1329's stop (RecordingProvider, after `inner_.send`): empty served id on an ok reply ->
   `connect.served_model_not_reported`; another id -> `connect.served_model_mismatch`; both stop later sends.
C. New case (7) in critique_local_ws_check.cpp: for each bypass form `localhost.`, `127.1`, `2130706433`, `0.0.0.0`,
   `[::ffff:127.0.0.1]`, `127.0.0.1.example.test` with the stand-in's port, grant that origin, run `critique run`; expect
   exit 7 `studio.provider.not_loopback` (or `studio.usage.endpoint`) and zero connections. Sensitivity: the test itself
   opens a plain TCP connection to each form (an always-accept rule) and counts how many reach the stand-in; at least 1
   must, else the test fails naming the platform (the form list is then extended, never the check weakened).

## Constitution Check

- Qt-free core for A and B; C is a Qt test of the released host (as MG-1459). PASS.
- No provider calls; loopback stand-in; planted keys only in B (MG-1329's vault). PASS.
- Replay: stored records read unchanged; only new recordings differ. PASS.
- No silent switch or resend: B stops sends. PASS. No metric rows. PASS.

## Project Structure

```text
src/ai/consent/audit.cpp                               # A, B
tests/core_standalone/r6_pin_model_check.cpp           # A: mode cap0045_ac01
tests/core/CMakeLists.txt                              # A: registration
tests/qt/cap_0043_key_ring_connect_check.cpp           # B (MG-1329's file)
tests/cli/studio/critique/critique_local_ws_check.cpp  # C: case 7
tests/cli/studio/critique/critique.cmake               # C: registration
```

## Complexity Tracking

None.
