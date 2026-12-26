# Implementation Plan: An atomic script decides on proposals only when it has ended well

**Branch**: `feat/mg-4802-paid-answers-kept` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

`studio run --atomic` gives each line a list for the script's decisions. With that list, `proposals accept` merges into the script's draft and adds its decision to the list; `proposals reject` only adds it. After the commit, the runner writes the listed decisions through the existing event function.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: the workspace service, `ws::runMergeAction` (its target is already a parameter), `appendProposalEvent`

**Storage**: the existing events `proposal accepted` and `proposal rejected`; no new record and no new field

**Testing**: CTest `backlog.mg_5101.atomic_decisions` in tests/cli/studio/script, on a song in a fresh temporary folder; no AI and no network

**Target Platform**: Windows x64 of record, Linux and macOS

**Constraints**: scripts that aren't atomic, trial runs, single commands and the MCP tools stay as they are; transcripts keep their schema

## Constitution Check

- Transactional changes: the song changes once, at the commit. Pass.
- User approvals and locks: the same checks against the draft, which starts as the main line and holds its locks. Pass.
- No Qt or network in the core. Pass.
- Checked again after the design: no new state and no exception. Pass.

## Design

1. `src/cli/studio/studio_core.h`: `struct ScriptDecisions { std::string draft; std::string target; std::vector<std::pair<const char*, ProposalRecord>> made; }`, and a pointer to it in `RequestOptions` and `Invocation`, null everywhere except in an atomic script. `ProposalRecord` is only declared there; the list lives in studio_proposal_records.h.
2. `src/cli/studio/studio_script.cpp` `execute()`: sets the pointer when atomic. After the commit (outcome `committed`) and at the successful end without a change (`unchanged`) it calls `recordScriptDecisions(inv, decisions, version)`. No other way out calls it.
3. `src/cli/studio/studio_proposals.cpp`:
   - `findProposal` puts the script's own decisions over the stored state, so a second decision meets `studio.proposals.not_staged`.
   - `cmdProposalsAccept`: `into` is the draft with a list, otherwise "main"; the head, the history, the staging and the merge all use `into`. With a target other than "main" it refuses first (`studio.usage.script_branch`).
   - Success with a list adds the decision and doesn't write the event; the result has `"decision": "when the script commits"`.
   - `cmdProposalsReject` does the same for its event.
   - Refusals are recorded at once, as today.
4. An accept whose merge changed nothing leaves `unchanged`; the accepted version is then the script's start version.

## Project Structure

```text
src/cli/studio/studio_core.h, .cpp               the pointer
src/cli/studio/studio_proposal_records.h         ScriptDecisions, recordScriptDecisions
src/cli/studio/studio_proposals.cpp              accept, reject, findProposal, recordScriptDecisions
src/cli/studio/studio_script.cpp                 execute
tests/cli/studio/script/atomic_decisions_check.cpp, tests/core/CMakeLists.txt
```

## Borders

- MG-4811 names every line of versions that a script changed. With this change an accept no longer appears there for the main line.
- MG-4929 owns the comparison of the main line at the end of the script. This feature changes nothing in it.
