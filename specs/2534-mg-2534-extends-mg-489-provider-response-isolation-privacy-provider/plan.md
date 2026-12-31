# Implementation Plan: A rejected model answer leaves the song untouched (MG-2534)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

MG-489's `isolateResponse` (src/ai/provider/response_isolation.cpp:138) runs in the factory's outermost
`ValidatingProvider` (src/qt/provider_factory.cpp:21-35), in batch sends (src/ai/provider/batch_send.cpp:496) and again in
ingestion (`ingestRoleResult`, src/orchestration/result_ingestion.cpp:721-746; `ingestToolRun`, result_ingestion.cpp:787).
The second unoffered-tool layer exists at dispatch (`runToolLoop`, src/ai/provider/toolloop.cpp:150, `tool.unknown`)
and ingestion (`ingest.tool_call`), and the redirect refusal (`judgeRedirect`, src/qt/llm.cpp:285, mapped to
`net.redirect` in `transportFailure`, llm.cpp:446) is shared by every HTTP adapter because they all call
`guardedPostJson` (claude.cpp:349, claude_batch.cpp:123, claude_connect_service.cpp:59, localserver.cpp:75,
local_detect.cpp:302). What is missing is proof and one real policy gap:

1. **Route table (AC-1)**: a Qt-free `providerRouteTable()` in mg_core listing every route kind with its transport and
   layers, plus a check that every `LiveRoute` (include/midigenesis/ai/live_call_guard.h:24) and `SendRoute`
   (send_report.h:18) value has a row. Tests drive layer two directly (unwrapped scripted mock into `runToolLoop`, a
   transcript into `ingestToolRun`) and a Qt test answers each HTTP adapter with a planted loopback 302.
2. **Song fingerprint (AC-2, AC-4)**: `songFingerprint(WorkspaceService&)` in mg_core returns canonical bytes of head,
   branch list, notes (stable id + pitch/start/duration/velocity per track) and the lock map (track, note, chord,
   section and region locks from include/midigenesis/core/score.h and region_locks.h). Tests compare before/after.
3. **Role action policy (AC-3)**: `roleMayPropose(role)` next to `findRoleProfile` (include/midigenesis/orchestration/
   role.h:39) — false only for a built-in profile with `proposesChanges == false`; unknown ids return true (old route).
   `ingestRoleResultJson` (result_ingestion.cpp:651) quarantines a non-empty patch with `ingest.role_action`; `propose`
   in src/orchestration/song_tools.cpp:597 returns `orch.songtool.not_permitted` before calling the sink.
4. **Correction offer (AC-5)**: `correctionOfferFor(const IngestResult&, baseToken)` in a new
   include/midigenesis/orchestration/correction_offer.h builds the typed offer from the existing issue lines
   (`formatIngestIssueLines`, result_ingestion.cpp:257); `askAgainRequest(offer, actor, headToken)` refuses non-person
   actors (`orch.correction.not_permitted`) and a moved head (`ws.service.stale`) and returns the request text to hand to
   the ordinary consented send path; it sends nothing itself.
5. **Repair with isolation (AC-6)**: tests only, over `requestStructured` (src/ai/provider/structured.cpp:331) and
   `requestPlanStructured` behind a factory chain over a scripted mock: count sends; no code change expected unless the
   test finds an isolation denial being repaired.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core orchestration (result_ingestion, song_tools, role), ai (response_isolation, toolloop,
structured), workspace service (`include/midigenesis/workspace/service.h`); mg_qt transport (src/qt/llm.cpp) for the
redirect test only
**Storage**: none new; nothing persisted (fingerprint and offer are computed)
**Testing**: new Qt-free program `response_containment_check` (tests/core_standalone/) registered in
tests/privacy_provider.cmake as `backlog.r8_261.ac01` (route table and layer two), `backlog.r8_261.ac02` (fingerprint
after denied proposals), `backlog.r8_261.ac03` (critique-only role), `backlog.r8_261.ac04` (local structured mismatch,
no partial apply, truncation), `backlog.r8_261.ac05` (correction offer), `backlog.r8_261.ac06` (repair bound with
isolation); Qt test function `everyHttpRouteRefusesRedirect` in tests/qt/test_redirect_allowlist.cpp registered as
`backlog.r8_261.ac01_http_redirect` in tests/qt/CMakeLists.txt; existing `test_response_isolation`,
`test_response_isolation_chain`, `test_result_ingestion`, `test_mcp_role_ingestion`, `core.result_ingestion` and
`backlog.cap_0072.ac01_enforce_host_allowlist_redirect` unchanged and passing
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI and MCP
**Performance Goals**: n/a (each check under 10 s)
**Constraints**: mg_core stays Qt-free; zero outbound connections (scripted mocks; the Qt test uses fake servers on
127.0.0.1 only, as test_redirect_allowlist does); no credential read or logged; issue lines never quote model text
**Scale/Scope**: about 250 lines of product code (role policy, fingerprint, offer, route table), one test program, one
Qt test function

## Constitution Check

- I/II Qt-free, offline core: route table, fingerprint, role policy and offer in mg_core. PASS
- III Safe integrations: no tool runs on refusal; redirects never followed; ask-again is person-only and goes through
  consent; nothing resent automatically. PASS
- V Proportionate verification: one focused program, one Qt function, existing suites as regression. PASS
- VII Privacy: offers hold codes and fixed lines only; no model text, prompts or credentials. PASS
- Studio 2.0 locks and transactions: proves no partial writes; no new mutation path. PASS

Post-design re-check: PASS (no new dependency, no stored field, no golden rewritten).

## Project Structure

### Documentation (this feature)

```text
specs/2534-mg-2534-extends-mg-489-provider-response-isolation-privacy-provider/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/response-containment.md
└── checklists/requirements.md, checklists/containment.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/provider_routes.h, src/ai/provider/provider_routes.cpp      # route table (new)
include/midigenesis/orchestration/role.h, src/orchestration/role.cpp              # roleMayPropose()
src/orchestration/result_ingestion.cpp                                            # ingest.role_action
src/orchestration/song_tools.cpp                                                  # propose(): orch.songtool.not_permitted
include/midigenesis/workspace/song_fingerprint.h, src/workspace/song_fingerprint.cpp   # fingerprint (new)
include/midigenesis/orchestration/correction_offer.h, src/orchestration/correction_offer.cpp   # offer (new)
tests/core_standalone/response_containment_check.cpp                              # backlog.r8_261.ac01..ac06
tests/qt/test_redirect_allowlist.cpp, tests/qt/CMakeLists.txt                     # backlog.r8_261.ac01_http_redirect
tests/privacy_provider.cmake, tests/governance/gate_core_step/core-step-dropped-tests.tsv (if the core filter drops them)
```

The role implementation file is whichever defines `findRoleProfile` at implement time (grep; the plan does not assume a
file name beyond role.h).

**Structure Decision**: small additions to existing modules plus three tiny new units; no CLI or MCP name is added, so
the interface index is unchanged (re-check with `governance.interface_index`).

## Splits

- GUI split (proposed new id, studio window slot): show the correction offer with its actions in the studio role panel
  (src/gui). Not planned here.
- Size: if the build agent's estimate exceeds 3 h, split AC-1 (route table plus Qt redirect test) into its own id; the
  rest (AC-2..AC-6) stays in MG-2534.
- Taken at implement (slot 2, 2026-12-22): only the Qt half of AC-1 is split. The per-adapter loopback 302 test (T013,
  T014) moves to a proposed new id ("http-redirect-per-adapter", one-row TSV handed to the lead); MG-2534 keeps the
  Qt-free route table and both unoffered-tool layers (T011, T012). Reason: five Qt adapters with their own
  configuration seams, and slot 1 owns the network policy and transport files in this wave. Until that id passes, the
  redirect refusal per route rests on the shared guardedPostJson and the existing backlog.cap_0072.ac01 test.

## Complexity Tracking

None.

## Results

T006: no change needed; backlog.r8_261.ac02 and ac04 found no partial write. T020: the build and the named tests passed in gate 32 (cd0451833d), backlog.r8_261.ac01 to ac06 nos. 6246 to 6251. (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, sha256 fd8a6bc80f, read at cd0451833d; log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log; boxes left open for a re-read)
