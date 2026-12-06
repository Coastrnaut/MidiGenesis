# Implementation Plan: Critique commands

**Branch**: `feat/mg-731-754-critique-cli-docs` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/731-mg-731-critique-commands/spec.md`

## Summary

Three studio commands. `critique run` runs the existing MG-216 independent critic (`orch::critique`) on the score of the
addressed revision with the studio's input (score only, no constraints, no context: the input of the reviewer dashboard
and the MG-374 citation check) and default options; with `--critic role` it passes the in-process mock or replay provider
(MG-685 `resolveProvider`) as the role context, so the critic's existing commentary request adds a commentary (dropped
when it claims listening) while the findings stay the offline ones. Each non-dry-run critique is stored as one workspace
event `studio.critique.recorded` (payload schema `mg.studio.critique/1`). `critique list|show` read those events.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_studio_cli (studio core, MG-685 provider selection), mg_core (`orch` independent critic and
role profiles, `workspace` service and events)
**Storage**: workspace events `studio.critique.recorded`; no new tables
**Testing**: Qt-free `r6_studio_critique_check` (core.r6_studio_critique_run: MemoryWorkspaceStore, in-process `run()`);
`cli.r6_studio_critique` drives midigenesis_ws on a temporary project directory and writes a transcript
**Target Platform**: Windows x64
**Project Type**: CLI library + hosts
**Performance Goals**: a critique of a test song finishes in well under a second
**Constraints**: offline (mock and replay only), R6-061 exit table, no commit, the critic unchanged
**Scale/Scope**: 3 commands, 1 handler file, 1 test program, 1 cmake file

## Constitution Check

- Qt-free core / no network: the handler is Qt-free and lives in mg_studio_cli; providers are the in-process mock and
  replay only. PASS.
- Offline default, no silent fallback, no resend: a role critic without `--provider` exits 7; one commentary call at most
  (critic budget maxCalls 1); a failure exits 10 and is never resent. PASS.
- No fabricated listening: the critic's listening-claim filter applies; `basis: diagnostic, not quality`. PASS.
- Transactional changes and approvals: nothing is committed; a role critique is a staged record only. PASS.
- 20 role profiles reused unchanged. PASS.

## Project Structure

```text
src/cli/studio_critique.cpp         critique run|show|list (Qt-free; no mcp headers needed: orch + studio_provider.h)
src/cli/studio_core.h/.cpp          addCritiqueCommands declaration; exit row studio.critique.provider_required (7)
src/cli/studio_commands.cpp         registration
tests/cli/studio/critique/critique.cmake, critique_check.cpp
tests/CMakeLists.txt                include of critique.cmake
tests/r6/end_user_paths/honesty-reasons.json   entry for the new PASS_REGULAR_EXPRESSION program
tests/cli/studio/audit/*, docs/lab/reference/cli/* regenerated
```

The prompt suggested src/mcp/studio; the handler includes no tool-service header, so it lives in src/cli (rule
cli-core-only satisfied; reversible).

## Design

1. **critique run [--critic independent|role] [--revision ID] [--branch B] [--role R] [--provider P]**: snapshot =
   `snapshotAt(revision)` or `snapshot(branch)`; a malformed or unknown id → `ws.service.revision` (2). Independent with `--role` or
   `--provider` → `studio.usage.critic` (2). Role: role id must be one of the 20 (`studio.usage.role`, default
   `independent_critic`); provider absent/`offline` → `studio.critique.provider_required` (7); `resolveProvider` errors
   keep their codes. `CriticInput{score}`; `orch::critique(input, {}, ctx)`; role ctx: provider pointer, model
   `studio-cli`, default budget (1 call). A consulted provider whose answer was not used for a reason other than a
   listening claim → `studio.provider.call_failed` (10), nothing recorded. Result: `{id, critic, role, revision,
   content_hash, state, basis:"diagnostic, not quality", thresholds{flag_threshold, max_findings, metrics[]},
   findings, report, provenance{source, provider_class, is_mock, live, cost_usd, calls, fallback_reason}, main_head,
   main_unchanged, recorded}`.
2. **Record**: event id from the invocation's generator (deterministic under `--seed`); critique id = that event id;
   payload = the result without `main_head`/`main_unchanged`/`recorded`, plus `schema` and `at`. Dry run: id empty,
   `recorded: false`.
3. **critique list [--critic K]**: records oldest first `{id, critic, role, revision, state, findings, at}`.
4. **critique show ID**: the stored payload; unknown → `studio.usage.critique` (2).
5. **Exit map additions**: `studio.critique.provider_required` → 7 (exact row); `studio.usage.*` and `studio.provider.*`
   families cover the rest.

## Evidence

`.autonomy/evidence/MG-731/`: named-tests.log and the `cli.r6_studio_critique` transcript.

## Complexity Tracking

None.
