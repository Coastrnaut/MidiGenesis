# Implementation Plan: An assistant's merge never changes the person's song consent (MG-2443)

**Branch**: `feat/r7-g006-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free check program `mg2443_consent_merge_check` (links mg_mcp, which links only mg_core) proves the residual on
the existing product: a song in `MemoryWorkspaceStore`, mock and replay consents recorded with `recordSongConsent` into a
`ConsentStoreFile` in a fresh temporary folder, then an assistant merge (`song.merge`) and, on a second fixture, a
promotion (`song.promote`) through `McpServer` with the merge grant into "main", then `WorkspaceService::open` on the same
store and `findSongConsent(..., allowImport=false)`. The grants, the anchor and the store bytes are compared with those
taken before. No product change is planned; if the check finds a change, the fix goes where the check points.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_mcp (McpServer, registerSongWorkspaceTools, registerSongMergeTools), mg_core workspace
(WorkspaceService, MemoryWorkspaceStore, consent_store, candidate storage)

**Storage**: in-memory song; consent store file in a temporary folder under the system temp directory, removed at the end

**Testing**: CTest `backlog.r8_170.ac01`, runner mg_core_tests, PASS_REGULAR_EXPRESSION "mg2443_consent_merge_check: OK"

**Target Platform**: Windows x64 of record; Linux, macOS dev

**Project Type**: desktop application; test-only change

**Performance Goals**: N/A

**Constraints**: Qt-free; no provider, no network; never the person's real consent store (explicit temp path, never the
per-user default)

**Scale/Scope**: one check program, one CTest name, one core-step row

## Constitution Check

- II Qt-free, offline core: mg_mcp and mg_core only; no network. PASS
- III Consent and no silent change: the check proves an assistant action cannot change the person's consent. PASS
- VI Honest records: compares the record bytes, not a summary. PASS
- V Proportionate verification: one program with a planted fault. PASS

Post-design re-check: PASS.

## Project Structure

```text
tests/mcp/mg2443_consent_merge_check.cpp     # new check
tests/privacy_provider_r7.cmake              # backlog.r8_170.ac01 registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # one row
```

**Structure Decision**: the check sits with the other MCP checks under tests/mcp and is registered in the group's file.

## Complexity Tracking

None.
