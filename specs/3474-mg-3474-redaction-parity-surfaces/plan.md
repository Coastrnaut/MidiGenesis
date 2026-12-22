# Implementation Plan: MG-3474 One redaction result on three surfaces

**Branch**: `feat/r7-g008-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add one Qt-free free-text redaction entry point, `redactSurfaceText`, which returns exactly what `redactText` returns, and a
Qt-free parity check, `redactionParity`, which names each surface that keeps a planted value. The desktop transcript store
(src/qt/transcripts.cpp), the session audit transcript (src/ai/consent/audit.cpp, the CLI transcript) and the consent
preview's request sanitising (src/ai/consent/privacy.cpp `sanitizeRequest`, used by src/qt/payload.cpp) call the entry point.
One Qt test drives the three real surfaces.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (ai privacy, secret scanner, audit), mg_qtsupport
(transcript store, payload preview) | **Storage**: test temporary folder only | **Testing**: CTest `backlog.mg3474.ac01..ac03`
(Qt test program in mg_qt_tests, offscreen) | **Target Platform**: Windows x64 (Linux/macOS CI) | **Project Type**: library
**Constraints**: byte-identical redaction output; fake values built at run time; no provider call; nothing written outside the
temporary folder | **Scale/Scope**: 1 header, 1 source, 3 one-line call-site changes, 1 test

## Constitution Check

- Qt-free core: entry point and parity check in src/ai (mg_core). PASS
- Privacy: strengthens evidence that every surface redacts the same; no behaviour change (byte-identical). PASS
- No credentials: fake values built by concatenation at run time; session secret registered and cleared in the test. PASS
- Offline: no provider is called; the preview is built, never sent; the CLI transcript is recorded over a scripted offline
  provider (labelled mock). PASS
- Registered study material: fingerprints checked before and after. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/ai/redaction_surfaces.h   redactSurfaceText(), SurfaceText, redactionParity()
src/ai/consent/redaction_surfaces.cpp
src/ai/consent/privacy.cpp                    sanitizeRequest: turn, system and tool text via redactSurfaceText
src/ai/consent/audit.cpp                      transcript request and answer via redactSurfaceText
src/qt/transcripts.cpp                        TranscriptStore::append via redactSurfaceText
tests/qt/test_mg3474_redaction_parity.cpp     slots: threeSurfacesOneResult (ac01), longInputBound (ac02), templatesAndHelpers (ac03)
tests/qt/CMakeLists.txt                       backlog.mg3474.ac01..ac03 and MG_SOURCE_ROOT for the source and template checks
```

## Complexity Tracking

None.
