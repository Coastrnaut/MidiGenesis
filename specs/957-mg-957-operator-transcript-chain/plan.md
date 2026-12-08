# Implementation Plan: Operator transcript, the hash-chained transcript.jsonl (MG-957)

**Branch**: `feat/mg-956-959-orchestration-3` | **Date**: 2026-12-08 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/957-mg-957-operator-transcript-chain/spec.md`

## Summary

The transcript writer of the evidence tool's operator: `Session::append` (seq, prev_sha256, sha256 over the canonical
record without sha256, one compact ASCII line per record, chain-head.txt), `Session::create` (session.json then the
header and the children run for it), the child-record fields (files diff by size and modification time, env digest,
envelope revision and content hash, runner result hash), the local sidecars (blobs, inputs.jsonl, scratch-state.json,
rejected.jsonl) and `op verify`, which calls the MG-908 verifier (`verifyTranscript`) with the repository's transcript
schema. It lives in the op files designed in MG-956 (op.h, op_session.cpp, op_child.cpp, op_verbs.cpp). The test
evidence.r7_op_transcript records synthetic and dev sessions with both tools and compares them byte for byte, then the
four tamper cases.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: MG-956 op module; MG-908 transcript.cpp (`verifyTranscript`, kTranscriptSchemaFile);
canonjson (CompactAscii, Pretty, Spaced); files.h (sha256, readBytes, writeBytes)

**Storage**: session folder files (MG-956 data-model.md and data-model.md here)

**Testing**: CTest `evidence.r7_op_transcript` (tests/r6/r7/op_check.py `--case transcript`)

**Target Platform**: Windows x64 of record; Linux/macOS development

**Project Type**: command-line repository tooling

**Performance Goals**: none (appends re-read the transcript as studio.py does)

**Constraints**: byte-identical files; no free text; Qt-free, network-free

**Scale/Scope**: about 250 lines in the op files

## Constitution Check

| Principle | Status |
|---|---|
| II. Offline, deterministic | Pass: no network; records are deterministic with a pinned clock and seed. |
| V. Test-first, evidence | Pass: byte compare against the oracle on allowed inputs; planted failing case. |
| VII. Provenance, privacy | Pass: no model text, no credential (secret-like requests keep only position), anchored paths. |

No violations.

## Project Structure

```text
specs/957-mg-957-operator-transcript-chain/ plan.md research.md data-model.md quickstart.md contracts/ tasks.md
tools/evidence/op.h, op_session.cpp (append, create, records), op_child.cpp (child record, blobs, inputs, state),
tools/evidence/op_verbs.cpp (op verify, rejection recording)
tests/r6/r7/op_check.py (case transcript), tests/evidence/CMakeLists.txt (evidence.r7_op_transcript)
```

## Research condition 10 and 5

The writer reads only its own session files (transcript.jsonl, chain-head.txt, session.json, scratch-state.json,
inputs.jsonl); keys read: `sha256` of the last record (optional: absent means 64 zeros, as studio.py's `or ZERO`),
`children` and `files` of scratch-state.json (required once the file exists; written only by the operator). Raises map
as MG-956 (a malformed own file is an internal error exit 1, as studio.py's catch-all).

## Path map (rule 5.3)

| Old path | New command | Tests | Code-identity fields |
|---|---|---|---|
| studio.py `Session.append/create`, `run_child` records, `op verify` | `mg_evidence op ...` writer, `mg_evidence op verify` | evidence.r7_op_transcript | none |

## Complexity Tracking

None.
