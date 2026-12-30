# Implementation Plan: A recorded session keeps no output that holds a key

**Branch**: `feat/g18-audit-faults-3` (MG-5348) | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

## Summary

The one function that keeps bytes, in each of the two programs, first asks for the four key shapes and then writes nothing.

## Technical Context

C++20 in `mg_evidence` (no Qt) and the experiments' Python client. No new dependency, no network. Testing: governance.r6_operator_transcript_redaction,
with planted, false keys.

## Constitution Check

Principles I to V: pass (offline; core untouched; less is stored, nothing is loosened; Python only in the experiment pipeline, by the lead's order
the smallest mirrored change; tests first). Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001, FR-004 | `tools/evidence/op_child.cpp` (keepBlob) | returns when the bytes hold a key shape |
| FR-003 | `tools/evidence/secret.{h,cpp}` | the existing test for the four shapes gets a name others can call |
| FR-003 | `scripts/experiments/studio.py` (keep_blob) | the same, with its existing patterns read as bytes |
| FR-007 | `scripts/experiments/studio.py` (Client.call) | the question about a key comes first; `op` does so already |
| FR-008 | `tools/evidence/op_replay.cpp` | when a replay ends, copies with a key in `replay-check` and in its own `replay-scratch` are deleted |
| FR-002, FR-005, FR-006 | none | the record is made from the true bytes; the replay's rules stay |

## Project Structure

`specs/5348-mg-5348-session-keeps-no-key-shaped-bytes/` (spec, plan, research, contracts/kept-bytes.md, quickstart, tasks, checklists); the files
above; `tests/r6/operator/transcript/transcript_redaction.cmake`; one line in `docs/lab/engineering/rounds/round6/operator/op-cli.md`. No
data-model.md: the format of a session stays.
