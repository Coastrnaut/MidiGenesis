# Implementation Plan: studio role run on a draft names what it read (MG-4150)

**Branch**: `fix/album-job-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: specs/4150-mg-4150-role-run-on-a-draft/spec.md

## Summary

`studio role run` gets `--branch NAME`, passed to the MG-1955 binding (`mcp::RoleToolBinding`) when the role's tools are built.
Its answer names `read` (branch and version read) on every run; tool events carry `read_from` when a result names it; an unknown
branch is refused as `studio.usage.role_branch` before the loop; a proposing role on a draft gets `draft_note` and a warning.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_mcp (role tools, MG-1955 binding), mg_studio_cli (studio dispatcher)
**Storage**: the song workspace (read only here; proposals unchanged)
**Testing**: one in-process test program `role_draft_check` over the studio command line with the in-process mock provider
**Target Platform**: Windows x64 of record; Linux and macOS build the same code
**Project Type**: CLI command of the studio
**Performance Goals**: none new (one more snapshot read per run)
**Constraints**: offline, mock and replay only, 0 USD; no change without `--branch`
**Scale/Scope**: one command, one test program, about 60 changed lines

## Constitution Check

- I Native toolchains: C++ and CMake only. Pass.
- II Offline core: no network; mg_core unchanged. Pass.
- III Safe integrations: providers stay mock/replay; nothing is resent; no silent switch. Pass.
- IV MIDI correctness: no MIDI change. Pass.
- V Proportionate verification: targeted user-path test with planted faults. Pass.
- VI Honest claims: the answer says what was read and that proposing is not possible on a draft. Pass.
- VII Provenance: proposals keep their base revision (main). Pass.

## Project Structure

### Documentation (this feature)

```text
specs/4150-mg-4150-role-run-on-a-draft/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  contracts/role-run-branch.md  tasks.md
```

### Source Code (repository root)

```text
src/mcp/studio/studio_roles.cpp                       --branch, read, read_from in events, draft_note, branch refusal, catalog
tests/cli/studio/roles/role_draft_check.cpp           new test program (4 modes)
tests/core/CMakeLists.txt (or the roles CMake file)   registration: cli.studio.role_draft_{draft,read,unknown,note}
docs/cli/README.md                                    one sentence on --branch
```

**Structure Decision**: all changes in the role command; the library binding is used as it is.

## Complexity Tracking

None.
