# Implementation Plan: Claude Code never repeats a request by itself unnoticed (MG-4369)

**Branch**: `feat/mg-4369-no-silent-repeat` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4369-mg-4369-no-silent-repeat/spec.md`

## Summary

Every start of Claude Code gets CLAUDE_CODE_MAX_RETRIES=0 from one shared function (a reserved name, like
CLAUDE_CODE_EFFORT_LEVEL; not an isolation variable). Every reader of the stream counts `system/api_retry` lines by error and
status, and every record of a send holds them in one field, `repeats`, beside `isolation`, with `limit_requested` 0 and
`limit_confirmed` false. A network fault, found by the stream's structure only, becomes its own failure (`cli.network`, class
network, state uncertain) that says what had come back. Code is written without a build until the lead allows one
(about 09:30 EST); the red tests are already on the branch (4e5b6fe068, 969818c927).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt 6 for the Qt parts only

**Primary Dependencies**: the product's own JSON and the Claude Code stream reader; no new dependency

**Storage**: attempt records (`record.json`), the cell record in `send_identity.cell`, lane plans and records (JSON files)

**Testing**: CTest: core.factory_config_dir, test_claude_cli_stream, test_claude_cli_invoker, test_claude_cli_provider,
test_cli_tool_loop, cli.factory_cli_retries (new; it may need a row in tests/test-audit.tsv), and the factory suites
(core.factory_run, cli.factory_cli_route)

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop studio, CLI tools and a Qt-free core

**Performance Goals**: none new; one more pass of fields over lines already parsed

**Constraints**: mg_core stays Qt-free (the stream reader and the factory are in it); no start of `claude` or a provider;
old records unchanged; no approved plan hash changes silently

**Scale/Scope**: about 10 files of code, 6 test files, 1 guide

## Constitution Check

- I (native toolchains): no change to toolchains. PASS.
- II (offline core): the reader and the factory stay Qt-free and start nothing. PASS.
- III (safe integrations): the change narrows what the optional Claude Code route does (no repeats by itself). PASS.
- V (honest verification): what 0 does is "asked for, not confirmed" until a real approved start shows it; the record says
  `limit_confirmed` false. Tests are made up and named as such. PASS.
- VI (no unsupported claims): the words of a network fault are unknown; only the structure decides. PASS.
- VII (privacy): `not_passed` holds names, never values; no stream text enters a record. PASS.
- Offline default and "no automatic resend of uncertain requests" (CLAUDE.md): this feature closes the gap below the product.
  PASS.

## Findings before the change (lead's point 3: approvals and plans that cover the environment)

1. Factory plan hash = sha256 of run.json (factory_run.cpp:451): arm, cells, pool; no environment. Consent turns stale on
   plan, cli_version, age or program sum (consentStale, :463). The Run page passes the program sum (cd78d953e5, in the base
   and in round2/factory-2). So a new drop makes an earlier Run-page or `factory run` consent stale ("binary").
2. The Ask view's approval (src/gui/factory_ask_view.cpp:176) wrote consent without the program sum, and its run options
   name no sum, so a run approved there and resumed on a new build was not caught. Lead's decision: add the sum in the studio
   group; an empty or unreadable sum is never a match (consentStale, factory_run.cpp:463, today skips the check when the run's
   sum is empty). Other callers of writeConsent: src/cli/factory_batch_cli.cpp:313 (names the sum) and
   src/gui/factory_run_page.cpp:364 (names it since cd78d953e5); no other caller in src. Test routes with the subscription
   guard that run without a sum (factory_config_dir_check, factory_reset_wait_check, test_factory_panel, and the guarded rows
   of factory_run_check, factory_cells_check, factory_drills_check, factory_interleave_check) must name one; each is named at
   the build, and none is loosened.
3. The studio's consent (src/qt/cli_studio_route.cpp: recordConsent stores the wording's hash at :413, hasConsent at :403
   never compares it). Lead's decision: the wording stays (the owner's text); old consents stay valid; the guide says "asked
   for, not confirmed" and that repeats were possible before. The hash that is never compared is MG-4374, not here.
4. Experiment lanes: real_validation writes `plan.isolation` into its lane plan; research found no hash that covers it. The
   new `plan.repeats` goes beside it; a lane resumed on a new build says so in its record (research's ruling 5).

## Project Structure

### Documentation (this feature)

```text
specs/4369-mg-4369-no-silent-repeat/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/records.md
├── checklists/requirements.md
└── tasks.md            (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/ai/claude_cli.h        CliStreamRecord: repeat lines, network fault; cliRepeatVariables()
src/ai/provider/claude_cli_args.cpp        buildCliEnvironment: reserved name, 0 always (shared function)
src/ai/provider/claude_cli_stream.cpp      api_retry lines; network fault by structure; streamRecordJson "repeats", "network"
src/qt/claude_cli.cpp                      CliRunResult: names not passed (the parent held the variable)
include/midigenesis/qt/claude_cli.h
src/qt/claude_cli_provider.cpp             cell record: "repeats" beside "isolation"
include/midigenesis/ai/factory.h           StreamFacts: repeat lines, network fault
src/ai/factory/factory_join.cpp            streamFacts reads api_retry lines
src/ai/factory/factory_run.cpp             class network (uncertain, pause); record "repeats", "network"; status text and JSON
src/cli/... factory status                 repeats in text above 0, in JSON when measured
src/gui/factory_ask_view.cpp               program sum in the approval and the run options (lead's decision 1)
src/ai/factory/factory_run.cpp             consentStale: an empty sum is no match
tests/tools/cli_bridge/cli_tool_loop.cpp   allowListedEnvironment uses the shared function
tests/tools/real_validation.cpp            lane plan and records: "repeats"
docs/cli/README.md                         guide: asked for, not confirmed; network fault; a repeat can cost again
```

**Structure Decision**: no new module; each reader gets the same small additions. Commits in groups, so that acd7 can
cherry-pick the factory group onto round2/factory-2:
1. core reader and environment (claude_cli.h, claude_cli_args.cpp, claude_cli_stream.cpp);
2. factory (factory.h, factory_join.cpp, factory_run.cpp, factory status);
3. studio and provider (src/qt/claude_cli*.cpp, include/midigenesis/qt/claude_cli.h, the studio's result line, the Ask
   view's program sum);
4. tool loop and experiment lanes (tests/tools/...);
5. guide (docs/cli/README.md).
Groups 1 and 2 are what Music needs; on round2/factory-2 files changed on both sides since c5a5429958 are factory_run.cpp,
factory.h and tests/cli/CMakeLists.txt (acd7 also names docs/cli/README.md and tests/core_standalone/factory_run_check.cpp from
the base's side).

## Complexity Tracking

None.
