# Implementation Plan: Critique-check studio command, MCP tool and commentary guard

**Branch**: `feat/mg-747-804-critique-check` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: specs/747-mg-747-critique-check-studio-command-mcp-tool-and-comme/spec.md (MG-747, R6-159)

## Summary

One mg_core guard (`include/midigenesis/orchestration/critique_check_guard.h`, `src/orchestration/critique_check_guard.cpp`,
namespace `mg::orch`) runs the MG-723 splitter and the MG-741 matcher over a critique text and a fact set and returns
the check result (statements, matches, counts, outcome) plus a marked copy of the text. Three front ends only
serialise it: `studio critique check` (`src/cli/studio_critique_check.cpp`), the MCP tool `evaluate.critique_support`
(`src/mcp/critique_check_tools.cpp`) and the independent critic's commentary and diff path
(`src/orchestration/independent_critic.cpp`), whose report gains `commentary_check` and `diff_check` blocks and whose
`studio critique run` record gains the guard counts.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake presets (agents: agent-ninja-release)
**Primary Dependencies**: mg_core (critique_check.h, critique_check_match.h, analysis/registry_report.h, core/json.h);
mg_studio_cli (studio_core.h); mg_mcp (tool_registry.h, tool_support.h)
**Storage**: none; the studio command reads the two input files; `studio critique run` keeps its existing event
**Testing**: `ctest --preset windows-msvc-release -R "^(cli\.r6_critique_check|mcp\.r6_critique_check|core\.r6_commentary_guard)"`
**Target Platform**: Windows x64
**Project Type**: core library + CLI + MCP tool
**Performance Goals**: a critique of 100 statements checked in well under 1 s
**Constraints**: Qt-free core and mg_mcp; offline, zero outbound connections, 0 USD; deterministic canonical JSON
**Scale/Scope**: ~250 lines guard, ~200 lines CLI, ~120 lines MCP, ~3 test programs

## Constitution Check

| Principle | Status | How |
|-----------|--------|-----|
| I Native Windows toolchain | PASS | MSVC + CMake; new files picked up by the existing module globs |
| II Offline deterministic | PASS | pure functions of text and facts; no provider is contacted by the guard; mock/replay only in tests |
| III Modular | PASS | guard in mg_core orchestration (no Qt); CLI and MCP serialise only; mg_mcp still links only mg_core |
| IV Locks/approvals | PASS | read-only command and tool; nothing is applied or committed (the critique record is the existing MG-731 event) |
| V Test-first | PASS | the three named tests are written before the guard and front ends |
| VI Honest quality | PASS | statements are marked, never removed; support is not musical judgement; mock never counted as a model |
| VII Provenance | PASS | facts used are listed; counts recorded in the critique record |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/critique_check_guard.h   (new)
src/orchestration/critique_check_guard.cpp                  (new, mg_core)
include/midigenesis/orchestration/independent_critic.h     (CriticReport: commentaryCheck, diffCheck)
src/orchestration/independent_critic.cpp                    (guard call after the listening check; JSON blocks)
src/cli/studio_critique_check.cpp                           (new: `critique check`)
src/cli/studio_core.h, src/cli/studio_commands.cpp          (addCritiqueCheckCommand)
src/cli/studio_critique.cpp                                 (record payload: commentary guard counts)
src/mcp/critique_check_tools.cpp                            (new: evaluate.critique_support)
src/mcp/tool_registry.cpp                                   (registerCritiqueCheckTools)
tests/r6/critique/check/guard_check.cpp                     (core.r6_commentary_guard)
tests/r6/critique/check/critique_check_mcp_check.cpp        (mcp.r6_critique_check)
tests/r6/critique/check/r6_critique_check.cmake + golden-check.json + inputs (cli.r6_critique_check)
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt         (registrations)
```

## Design decisions

- D1 Guard API: `checkCritique(text, facts)` -> `CritiqueCheck {statements, matches, counts, outcome}`;
  `critiqueCheckJson` canonical (schema `mg.critique.check/1`); `markCritique(text, check)` inserts
  ` [contradicted: <reason>]` / ` [unsupported: <reason>]` right after the statement's end offset, right to left, so
  every other byte (supported and not-checkable statements included) is unchanged.
- D2 Fact selection per statement (guard level, matcher unchanged): before matching a located statement, the located
  facts of its metric are reordered so the one in the named section (or whose section contains the bar span) comes
  first; the matcher then uses it. Without such a fact the first one stays (contradicted/locator, as MG-741).
- D3 Facts from a score (`critiqueFactsFromScore(score, report)`): metric facts from `registryReport(score)` (known
  values, id `M-<metric>`); sections from the score's sections (name = label, id = label upper-cased with spaces as
  `_`, bars 1-based inclusive); located facts from the critic's findings (id `F<n>` in finding order, section
  containing the finding's first bar, value = slice value). No direction facts (the critic measures slice against
  the song median, not the set median): above/below statements without a located fact are `unsupported/no_fact`.
- D4 Product commentary: after the existing listening rejection, accepted commentary goes through the guard with the
  facts of D3; `CriticReport.commentaryCheck` (state checked|unchecked, check, marked text). `commentary` stays as
  received. `criticReportToJson` adds `commentary_check` only when the commentary is non-empty, so reports without
  commentary serialise as before (existing fixtures unchanged).
- D5 Critic diff: each accepted change's `expected` text goes through the guard; `diff_check` (one entry per change:
  counts and labels) is added only when a diff was accepted. Nothing is applied.
- D6 Studio command `critique check`: `--critique FILE` (<= 1 MiB; plain text, or JSON string / {text} / [{text}]
  joined with a blank line); exactly one fact source: `--facts FILE` (MG-701 per-song shape; also a full facts.json
  with `--facts-song <id>`) or the opened song (studio `--input <mgl>` or `--project`; the plan's `--song <mgl>` is
  spelled with the studio's global `--input`, as `theory check` does), whose facts come from D3 with the default
  independent critic. songOptional. Errors: studio.usage.critique_check (2), studio.io.critique (3),
  studio.parse.critique / studio.parse.facts (4); a song that fails to load keeps its R6-061 code.
- D7 MCP tool `evaluate.critique_support`: input `critique` (string <= 262144) and either `facts` (object) or the
  standard target (opened project or candidate); output the same fields as the studio result; read-only, capability
  `score.read`; not added to any role tool set (test).
- D8 Audit: `studio critique run` payload gains `commentary_check` counts (supported, contradicted, unsupported,
  not_checkable) when the report has a checked commentary.

## Assumptions

- MG-723/741 are merged from feat/mg-721-741-stats-critique (not yet recorded on main): divergence note in the commit.
- Mock commentary in the tests comes from the scripted mock provider (R6-032 conventions), labelled mock.
- The specialist roles' commentary (bass, counterpoint, ...) is outside this feature (the critique output only).

## Known issues

- Specialist commentary is not guarded (scope: critique output).
- No direction facts in product mode (D3).
- Analyze (round 1, 0 CRITICAL/HIGH): E1 MEDIUM fixed (script line in T008); I1 LOW fixed (cmake test path); E2 LOW
  FR-013 privacy has no own task (met by the result design: statements, labels, ids, counts only); E3 LOW SC-002 is
  shown by both front ends serialising one core function (MCP test against the core, CLI golden from the same input).

## Complexity Tracking

None.
