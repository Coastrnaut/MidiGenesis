# Implementation Plan: MG-3283 Loopback critique prints its facts and shows only located findings

**Branch**: `feat/g-engines-7` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free checker `orch::checkS5aFindings(reply, facts)` in the orchestration unit sorts the reply's findings into accepted
(a bar or note, known fact ids only, an uncertainty) and rejected (with fixed reasons). `studio critique s5a` adds
facts_text, accepted_findings and rejected_findings to its result. kS5aSystem, the request and the reply files are unchanged.

## Technical Context

C++20; mg_core orchestration unit (no Qt, no I/O); studio library. Tests: QtTest unit test tests/unit/test_s5a_findings.cpp
(checker, planted findings) and added assertions in tests/cli/studio/critique/critique_s5a_check.cpp (core.studio_critique_s5a,
in-process stand-in for the loopback call; no socket, no model).

## Constitution Check

Offline and local-provider rules unchanged (no new connection, consent first, loopback only) PASS; frozen research text
untouched (core.s5a_reference) PASS; Qt-free core PASS; no golden or hash change (new result keys only) PASS.
Post-design re-check (2026-12-21 plan re-run): still PASS; the clarification for a reply without a findings array is
what the code already does, so no code change.

## Project Structure

```text
include/midigenesis/orchestration/s5a_findings.h  NEW
src/orchestration/s5a_findings.cpp                NEW (globbed)
src/cli/studio/studio_critique_s5a.cpp            facts_text, accepted_findings, rejected_findings; output schema
tests/unit/test_s5a_findings.cpp                  NEW
tests/cli/studio/critique/critique_s5a_check.cpp  added assertions (MG-1196's test, shared area named in the report)
tests/resources/generated/reference/interfaces/interface-index.json  regenerated if the index lists the new keys
```
