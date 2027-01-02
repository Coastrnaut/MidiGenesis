# Implementation Plan: An older version that cannot be read is named (MG-4930)

**Branch**: `feat/mg-4929-4931-named-losses` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

The one search for newer notes skips a version whose content cannot be read. It takes the version before it from the record, keeps the number,
and the report gets one more field and sentence.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `changed_since_draft` (MG-4737, MG-4929), the store's version records |
**Storage**: read only | **Testing**: CTest with a store in memory whose version is damaged on purpose, through the MCP call and the studio
command; the window's sentence against the shared one | **Target Platform**: Windows x64 first; no platform code | **Project Type**: library,
command line, MCP, studio | **Performance Goals**: one record more is read for each damaged version | **Constraints**: mg_core stays free of Qt;
answers without damage stay byte for byte | **Scale/Scope**: the last 50 versions

## Constitution Check

- I Platforms: no platform code. PASS.
- II Qt-free core: the search is in mg_core. PASS.
- III Offline and consent: no connection. PASS.
- V Honest verification: the answer says what it could not see; a planted fault proves the test. PASS.
- Re-check after design: no violation.

## Project Structure

```text
src/workspace/changed_since_draft.cpp   # the search, the sentence, the field
src/gui/promotion_notice.cpp            # the same sentence for the window
src/mcp/tools/song_workspace_tools.cpp, src/cli/studio/studio_branch.cpp   # the field in the output schemas
```

**Structure Decision**: one search serves every route, so one place changes.
