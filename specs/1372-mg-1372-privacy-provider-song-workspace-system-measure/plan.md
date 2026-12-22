# Implementation Plan: Unreported token usage counted at its limit (MG-1372)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1372-mg-1372-privacy-provider-song-workspace-system-measure/spec.md`

## Summary

`Coordinator::account` (src/orchestration/coordinator.cpp:581) adds output tokens to `SessionUsage`
(include/midigenesis/orchestration/coordinator.h:188) only `if (p.usage.reported)` and sets `tokensReported` on the first
reported call. `askProvider`'s single-request path (src/orchestration/roles/role.cpp:508-525) records usage only when
reported; `LoopBudgetGuard::send` (role.cpp:56-92) already charges an unreported ok turn at its whole allowance inside
the loop (`outputTokens_ += r.maxTokens`) but does not expose a count. This feature adds, per role, the count of sent calls
without reported usage and the sum of their sent output limits to `Provenance` (include/midigenesis/orchestration/role.h:74);
the coordinator sums them into `SessionUsage` as an output-token bound; `Coordinator::toJson` (coordinator.cpp:1161-1175)
writes the bound, the unreported count and a null observed total only when the count is above 0, so records of offline
sessions (no calls) and of sessions where every sent call reported usage stay byte-identical. Sessions with scripted
mock providers that do not report usage gain the added keys (their usage is unknown, so that is the honest record);
tests that read those records check field values, not whole dumps (research R7), and T002 re-checks this before coding. A new small Qt-free unit `usage_measure` holds the comparison with an independent
figure (`compareUsage`) and the record check that catches a bound reported as actual (`usageMeasureProblems`). The
session's own output-token stop (`contextFor`, coordinator.cpp:490, and `account`, coordinator.cpp:606) is unchanged
(spec FR-008).

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core orchestration (`role.h`/`role.cpp`, `coordinator.h`/`coordinator.cpp`), `ai::TokenUsage`
(include/midigenesis/ai/provider.h:114, `reported` false = not reported), `ai::failedBeforeSending`
**Storage**: none new; the session record JSON and the role provenance JSON gain optional fields (data-model.md)
**Testing**: new program `unreported_usage_check` (tests/core_standalone/unreported_usage_check.cpp) registered in
tests/privacy_provider.cmake as `backlog.cap_0086.ac01_measure_unreported_token_usage_limit`; it runs a coordinator
session with a scripted mock provider in the style of `StandIn` (tests/core_standalone/coordinator_limits_check.cpp:248)
whose responses carry `usage.reported = false`; regression: `core.coordinator_limits`, `core.orchestration` and the other
tests of tests/core_standalone that build sessions (targeted regex in tasks.md)
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core
**Performance Goals**: none beyond today's (a few integer additions per call)
**Constraints**: mg_core stays Qt-free and network-free; zero outbound connections in tests; mocks never count as real
models (the session record keeps its mock labels); stored records replay unchanged; no metric registry row and nothing the
CHART reads changes (token counts are not CHART metrics)
**Scale/Scope**: about 120 lines across role.cpp, coordinator.cpp and the new usage_measure unit, one test program

**Shared with**: MG-1374 (spec-ahead sibling, committed) plans `Provenance::outputLimits`, `stepOutputLimit` and an
`output_limits` JSON array in the same files include/midigenesis/orchestration/role.h and src/orchestration/roles/role.cpp
(askProvider, LoopBudgetGuard). This plan adds different fields (`unreportedCalls`, `unreportedOutputBound`) and keys
(`unreported_calls`, `output_tokens_bound` inside the provenance `usage` object); no function, field or test name is
planned twice. When both land, the bound of a role equals the sum of the `output_limits` entries of its unreported calls,
which the build agent may add as one extra assertion. MG-1375 (committed) adds `ProviderBudget::maxLoopInputMultiple`
and passes it as `opts.maxInputMultiple` in the same tool-loop branch of `askProvider` (role.cpp:458-465); this plan
touches the lines after `tools->run` (role.cpp:469-478) and names nothing MG-1375 names, so the later of the two merges
resolves a nearby-lines conflict only. tests/privacy_provider.cmake is shared append-only by every privacy/provider id.
MG-1378 reads factory attempt usage (src/ai/factory) and MG-1314, 1334, 1336, 1337 and 1377 plan no change to the
coordinator or role files; none of them names a field, key, function or test planned here.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I/II Qt-free, offline core: all changes in mg_core orchestration; no network. PASS
- III Safe optional integrations: nothing is sent, retried or switched; the measure is computed from responses already
  received; the comparison reads supplied figures only. PASS
- V Proportionate verification: one focused test with the planted record; existing session tests as regression. PASS
- VI Honest measurement: an unknown observed total is null, never 0; a bound is labelled as a bound. PASS
- VII Privacy: counts and integers only; no prompt, response or credential is stored. PASS
- Studio 2.0: stored records replay unchanged; new fields only when there is something unreported. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1372-mg-1372-privacy-provider-song-workspace-system-measure/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/usage-measure.md
└── checklists/requirements.md, checklists/usage-measure.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/role.h          # Provenance::unreportedCalls, unreportedOutputBound
src/orchestration/roles/role.cpp                  # askProvider single path + LoopBudgetGuard count them; provenanceToJson
include/midigenesis/orchestration/coordinator.h   # SessionUsage::unreportedCalls, outputTokensBound
src/orchestration/coordinator.cpp                 # account() sums; toJson() writes the new keys when unreported > 0
include/midigenesis/orchestration/usage_measure.h # UsageMeasure, IndependentUsage, compareUsage, usageMeasureProblems
src/orchestration/usage_measure.cpp               # new (src/orchestration is globbed; re-run the configure preset)
tests/core_standalone/unreported_usage_check.cpp  # backlog.cap_0086.ac01_measure_unreported_token_usage_limit
tests/privacy_provider.cmake                      # registers it
```

**Structure Decision**: extend the two existing structs and add one small unit for the comparison and the record check.

## Splits (proposed, new ids needed)

- Enforcement: make the session's output-token stop (`contextFor` and `account`) use the bound instead of the reported
  sum. It changes when sessions stop, and every mock session (scripted providers without usage) would stop earlier, so it
  needs its own id and a golden review.
- GUI: the studio budget line (src/gui/composer_session.cpp:1259-1268) shows "output tokens X/Y (not reported)" only when
  no call reported; it should say "including N call(s) without reported usage" and show the bound. Studio window slot.

## Complexity Tracking

None.
