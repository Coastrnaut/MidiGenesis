# Implementation Plan: Critic schemas kept within the provider's schema limits (MG-1349)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The provider-limit check exists: `ai::checkProviderSchema` (include/midigenesis/ai/structured.h:50,
src/ai/provider/structured.cpp:300, the `SubsetChecker` walk at :185-236 reports `"<path>: <reason>"`). Send paths call it
just before sending (src/ai/provider/structured.cpp:336, src/ai/provider/toolloop.cpp:46/:54) and refuse locally with
`structured.schema_unsupported`. Only the critic diff reply schema is covered by a test today
(tests/core_standalone/prompt_kit_check.cpp:219-223). This feature adds one Qt-free list function,
`orch::criticProviderSchemas()` in a new src/orchestration/critic_schemas.cpp (header
include/midigenesis/orchestration/critic_schemas.h), that builds every critic and critique schema from the real builders:
the reply schema of `criticDiffRequest` (src/orchestration/prompt_kit.cpp:793-806, schema built by the file-local
`criticDiffSchema()` at :634), the input schemas of the three tools of `critiqueClientTools`
(src/orchestration/durable_critique.cpp:487, evaluate_metrics, evaluate_diagnose, evaluate_compare) and, marked
validation-only, the published `critiqueJsonSchema()` (src/evolution/critic_guided.cpp:226, which keeps minLength,
maximum and maxItems keywords on purpose). A new check program, `critic_schema_limit_check`, runs the sent entries
through `checkProviderSchema`, prints each finding as `<name>:<path>: <reason>`, compares the tool names with the list,
runs planted defects, and runs the planted unsupported keyword with the check step replaced by an accept-all step,
requiring 0 findings there (the ledger's planted failure). Product send paths and persisted critique reports are not
changed.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core (orchestration, evolution, ai structured); no Qt, no network
**Storage**: none; no persisted record changes (durable critique rounds `kCritiqueRoundSchema`, durable_critique.cpp:158, unchanged)
**Testing**: new program `critic_schema_limit_check` (tests/core_standalone/), registered in tests/privacy_provider.cmake as
`backlog.cap_0063.ac01_keep_critic_schema_within_provider_l` (exact ledger name), PASS_REGULAR_EXPRESSION
"critic_schema_limit_check: OK"; regression: `core.prompt_kit`, `core.durable_critique_standalone`, the critic-guided unit test (tests/unit/test_critic_guided.cpp),
`core.mgl_schema_provider` unchanged
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI and MCP
**Performance Goals**: the check runs in well under a second (four small schemas)
**Constraints**: zero outbound connections; requests and tools are built, never sent; tool handlers are never called
(the context holds a planted empty composition)
**Scale/Scope**: about 60 lines of list function, about 200 lines of test, one test row

## Constitution Check

- I/II Qt-free, offline core: the list lives in mg_core orchestration; nothing contacts a provider. PASS
- III Safe optional integrations: the local refusal before sending stays; nothing is resent. PASS
- V Proportionate verification: one focused test with planted defects and a step-skipped proof; existing tests as regression. PASS
- VI Honest quality: the test cannot pass vacuously (step-skipped case). PASS
- VII Privacy: no prompt text or song content in the output; schema names and paths only. PASS

Post-design re-check: PASS (no new dependency, no schema or golden changed).

## Project Structure

### Documentation (this feature)

```text
specs/1349-mg-1349-privacy-provider-critique-report-system-persist/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/critic-schemas.md
└── checklists/requirements.md, checklists/critic-schema.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/critic_schemas.h   # CriticSchemaEntry, criticProviderSchemas()
src/orchestration/critic_schemas.cpp                 # builds entries from criticDiffRequest, critiqueClientTools, critiqueJsonSchema
tests/core_standalone/critic_schema_limit_check.cpp  # real list, tool-name match, planted defects, step-skipped case
tests/privacy_provider.cmake                         # one backlog.cap_0063.* row
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # a row only if the core filter drops the new test
```

Shared with: tests/privacy_provider.cmake is appended to by sibling privacy/provider features (MG-1320, MG-1321 and
others); each adds its own block with its own program and test names.

**Structure Decision**: a read-only list function beside the critic builders (clarification 5) plus one test. No CLI, MCP
tool or schema literal is added, so the interface index is unchanged. The test uses the mg_core_tests runner with
PASS_REGULAR_EXPRESSION like its neighbours, so no new driver program and no honesty-reasons entry.

## Splits

None (no GUI part).

## Complexity Tracking

None.

## Results

2026-12-24 (group 4 builder): mg_core_tests built at 5ae0ef074e; backlog.cap_0063.ac01, core.prompt_kit,
core.durable_critique_standalone and core.mgl_schema_provider passed (MidiGenesis-tmp/group-logs/g4/test-all-1.log).
The four send files are unchanged from b30807fb8f and from integ 8d6b3e0d23 (empty diff). governance.interface_index passed;
governance.r6_test_honesty names no test of this feature (its other defects name tests whose programs are not built in the
slot; test-lists-2.log). Both plants are red (MidiGenesis-tmp/spec-handover/1349-plants-run-2026-12-24/).
