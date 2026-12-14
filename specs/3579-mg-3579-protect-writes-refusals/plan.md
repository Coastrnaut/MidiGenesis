# Implementation Plan: Refusal tests for protected writes

**Branch**: `feat/mg-3575-3579-protect-writes` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free test program with eight named cases, one per refusal of the steer, calling the product functions of
MG-3575..3578 directly. Plus (lead 2026-12-14) the run-time refusals in the shared tool dispatch.

## Technical Context

**Language**: C++20 | **Dependencies**: mg_core (edit, scoped_write, candidate_record, mgl theme_isolation, parser,
compiler, transaction), mg_mcp (write_class) | **Testing**: program `protect_writes_refusal_core_check`, test
`core.protect_writes_refusals`; written, not run | **Constraints**: no Qt, no files, no provider calls

## Constitution Check

Qt-free core: pass (test links mg_core and mg_mcp only). Offline: pass. No fixture hash changes: pass.

## Project Structure

```text
tests/core_standalone/protect_writes_refusal_check.cpp   NEW
tests/generators/CMakeLists.txt                          EDIT register core.protect_writes_refusals (TIMEOUT 300 on the five new tests)
include/midigenesis/mcp/tool_registry.h                  EDIT ToolContext::aiRole
src/mcp/tool_registry.cpp                                EDIT run-time refusals in ToolRegistry::call (lead-authorized shared file)
src/mcp/tools/role_tools.cpp                             EDIT role tool loops set aiRole
tests/test-audit.tsv                                     EDIT audit rows AUDIT-03011..03015 for the five new tests
```

## Cases

| Case | Calls | Expectation |
|---|---|---|
| direct_writes | checkScopedResult; checkWriteClasses on a planted registry | regen.outside_scope; tool named |
| stale_variants | adoptVariant, CandidateStore keep/approve; adoptVariant on another song | candidate.stale; variant.other_song |
| altered_hashes | CandidateStore adopt with a changed result and with a forged record | candidate.altered twice |
| shared_motifs | cloneThemeForCell, applyTransaction replace_motif | other consumers' notes equal |
| crossing_notes | proposeSelectionRegeneration on a selection a note sounds into | the note is in the result |
| cc_bend_leaks | checkScopedResult with a CC on another track and a bend on the scope track | regen.outside_scope twice |
| disconnect | keep, drop the store, rebuild from the record, approve on a changed song | song unchanged, unapproved, candidate.stale |
| runtime_dispatch | ToolRegistry::call with planted tools, ctx.aiRole on and off | mcp.tool.generate_writes_song; mcp.tool.host_control_closed; handler not run; person's call runs |
| autonomous_resume | approve, then approve again; approve after the song moved | candidate.applied; candidate.stale |
