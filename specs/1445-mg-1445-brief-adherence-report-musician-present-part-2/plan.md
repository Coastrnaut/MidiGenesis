# Implementation Plan: Brief adherence asks list (MG-1445)

**Branch**: `feat/g-brief-critique` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

`analysis::AdherenceBrief` gains a list of unmeasured asks (name, source, requested text, reason), filled by the brief
parsers: the prompt's mood word, a plan's mood and themes, the new JSON brief field `asks`, `role_ranges` and
`chromaticism`, and in an MGL brief `GENRE`, `SCALE` and every `TEMPO`/`METER` after the first. `briefAdherenceJson`
adds one `asks` part after `structure`: every prompt item, every structure item (status from `satisfied`; a key item
whose verdict was not run is `unmeasured`), then the unmeasured asks, with totals `met`, `not_met`, `unmeasured`,
`total`. The `prompt` and `structure` parts and their scores are untouched, so the existing checks and every CHART read
stay as they are. The CLI `midigenesis adherence` and the MCP tool evaluate.adherence print the same document; the MCP
declared schema is not changed (the `adherence` object allows extra properties; the catalog hash pin stays).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core analysis (brief_parse.cpp, analysis.cpp promptAdherence
unchanged), mgl plan loader (read only) | **Testing**: new `cli.adherence.unmeasured_listed` (cmake -P script running
the CLI on a generated song, tests/cli/adherence_unmeasured.cmake); existing `cli.adherence`, `core.brief_adherence`,
`mcp.r6_evaluate_adherence` must pass unchanged | **Constraints**: core Qt-free and offline; existing parts byte-equal;
no MGL grammar file touched (read the loaded Document only)

## Constitution Check

- Qt-free, network-free core: changes are in mg_core analysis only. PASS.
- Metrics are descriptors, not quality claims; unmeasured never counted as met (no invented status). PASS.
- No CHART value changes (no metric or score touched; decision 325 not triggered). PASS.
- Spec folder through Spec Kit; MG id bound by the lead. PASS.

## Project Structure

```text
include/midigenesis/analysis/brief_adherence.h   # UnmeasuredAsk; AdherenceBrief::unmeasured; `asks` field doc
src/analysis/adherence/brief_parse.cpp           # parsers fill unmeasured; briefAdherenceJson adds `asks`
docs/cli/README.md                                # adherence section: the asks part and the asks brief field
tests/cli/adherence_unmeasured.cmake              # cli.adherence.unmeasured_listed
tests/cli/CMakeLists.txt                          # registration
```

## Phase 0 / Phase 1

See [research.md](research.md), [data-model.md](data-model.md), [contracts/adherence-asks.md](contracts/adherence-asks.md)
and [quickstart.md](quickstart.md). Post-design constitution check: unchanged, PASS.
