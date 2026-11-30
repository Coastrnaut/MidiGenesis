# Implementation Plan: MG-201 MCP end-to-end

**Branch**: `worktree-agent-aaa4b5b3f3248b5cd` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

A scripted MCP host (`tests/scripts/mcp_end_to_end.py`, standard library only) starts the built `midigenesis_mcp` with a temporary
workspace holding an original two-track study and the grants candidate.write and export.render, keeps stdin open and performs a
compose-analyze-revise-export session in the legacy era, then a second session with per-request metadata (modern era) on the same
process, closes stdin and checks exit code, stdout purity and an unchanged workspace. Registered as CTest `mcp.end_to_end` (when
Python 3.10+ is found, like `mcp.stdio_interactive`). `docs/mcp/end-to-end.md` separates the scripted evidence from the real
Claude Code evidence (path, version, date, tools, CR-insensitive SHA-256) and gives manual recipes for Claude Code and Claude
Desktop. The Qt-free core check gets an MG-201 step that verifies the document names both evidence kinds and that the real-client
file still has the recorded hash. The gate run's transcript is saved as automated evidence.

## Technical Context

**Language/Version**: Python 3.10+ (test client), C++20 (core check step)

**Primary Dependencies**: built `midigenesis_mcp`; `mg_core` `sha256Hex`

**Storage**: temporary directory (removed); transcript JSON under `.autonomy/evidence/MG-201/automated-session/`

**Testing**: CTest `mcp.end_to_end`, `core.mcp_standalone` (MG-201 step)

**Target Platform**: Windows x64 Release and core-only presets

**Constraints**: no network, no model, no credentials; real-client evidence read only

**Scale/Scope**: 1 script, 1 CTest, 1 doc, 1 core-check step, protocol.md links

## Constitution Check

I PASS. II offline (local process only) PASS. III no new runtime code PASS. IV no project file changed (workspace digest) PASS.
V test-first (red: CTest absent, doc absent) PASS. VI scripted vs real evidence separated; no Desktop claim PASS. VII original
study, MIT PASS. Post-design: PASS.

## Project Structure

```text
tests/scripts/mcp_end_to_end.py         # NEW scripted host
tests/CMakeLists.txt                    # mcp.end_to_end
tests/core_standalone/mcp_check.cpp     # MG-201 step (doc + evidence hash)
docs/mcp/end-to-end.md                  # NEW evidence separation and recipes
docs/mcp/protocol.md                    # matrix rows and links
docs/mcp/host-configuration.md          # link to the recipe
.autonomy/evidence/MG-201/automated-session/transcript.json  # NEW (gate run)
```

## Migration

None.

## Fixtures and oracles

Original study plan in the script; oracles: track names, metric total >= 100, candidate revision chain (edit base = generator
candidate revision), MIDI `MThd` header and SHA-256 equal to the reported digest, `score-partwise` root, exit code 0, workspace
digest unchanged.

## Negative tests

The script fails (and kills the server) on any missing reply within 30 s, protocol error, tool error, wrong id, impure stdout or
changed workspace; core check fails when the evidence hash changes.

## Research citations

R1 (S124 Claude Code: allow-lists, stdin close on Windows), R2 (S125 Desktop), observed session (real-client evidence).

## Gate

Mock protocol and real client evidence separated; offline server works without cloud: `mcp.end_to_end`,
`core.mcp_standalone`, `mcp.stdio_interactive`, `governance.threat_model`.

## Complexity Tracking

No violations.
