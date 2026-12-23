# Implementation Plan: Optional experiment arm on a host-supplied backend (MG-1341)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1341-mg-1341-privacy-provider-experiment-runner-mg-evidence-researcher-cr/spec.md`

## Summary

Two parts. (1) Studio: `studio::Host` (src/cli/studio/studio_core.h:124) gains a trailing hook `providerClient`
(`std::function<Result<HostBackend>(const std::string& name)>`, empty in every product host). A new overload
`resolveProvider(spec, const Host*)` (src/cli/studio/studio_provider.cpp:317) accepts `host:<name>`; the existing
one-argument overload, used by studio_song, studio_critique, studio_album_bible and mcp studio_roles, answers
`host:<name>` with the typed `studio.provider.host_unavailable` (exit 7), so no other command can reach a host backend.
The provider commands of studio_provider.cpp (`provider send`, `budget check`, the consent rows) pass `inv.host`.
`dispatchProvider` keeps its order (consent, budget, one call, settle) with scope `host:<name>`; it refuses a client
whose provider `isMock()` while the client declares live (`studio.provider.label_mismatch`) and a client without a
declared worst-case cost (`studio.provider.price_unknown`), both before sending. The manifest gains `backend` and a
`wire_receipt`. The `classes()` table gains a `host` row. (2) Experiment runner: a read-only
`mg_evidence arm-check --cells FILE` over `mg.evidence.arm_cell/1` lines reports arm states and refuses
`not_run_required`, `mock_relabelled_live`, `default_changed` and `arm_route_changed`.

**Researcher/operator boundary**: live host backends and real arm runs are operator work on consented lanes; no task
here adds a network client, supplies a live backend or calls a model. Tests use an in-process fixture backend supplied by
a test host program.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev)

**Primary Dependencies**: mg_studio_cli (studio_core.h Host, studio_provider.{h,cpp}), mg_core ai (ModelProvider,
ScriptedProvider for the fixture), consent store (midigenesis/workspace/consent_store.h); mg_evidence_lib (cli.h)

**Storage**: none new; consent rows under scope `host:<name>` in the existing consent store; budget reservation in the
existing ledger; the wire receipt lives in the printed manifest

**Testing**: test host program `host_backend_check` (tests/core_standalone/host_backend_check.cpp, links mg_studio_cli
and mg_core, the keys_cli_check.cpp host-double pattern) registered in tests/privacy_provider.cmake as
`backlog.cap_0055.ac01_host_fixture_through_studio_command` and
`backlog.cap_0055.ac02_no_host_client_typed_unavailable`; cmake script tests/evidence/arm_check/arm_check.cmake over
mg_evidence registered in tests/evidence/CMakeLists.txt as `backlog.cap_0055.ac03_optional_arm_route_label`; existing
`cli.*` provider tests stay green (default path unchanged)

**Target Platform**: Windows x64 of record; Linux/macOS dev

**Project Type**: Qt-free CLI library + evidence tool

**Constraints**: mg_studio_cli gains no network code (architecture check src/CMakeLists.txt:231-244 unchanged); zero
outbound connections in tests; mocks never count as real models; no silent fallback, switch or resend; consent before
the first call; credentials never read or logged

**Scale/Scope**: ~150 lines in studio_provider.cpp, a Host field, one test program, ~200 lines arm check, one script

**Shared with**: sibling experiment-runner ids MG-1322/1323/1324/1326/1350/1351/1352 append to
tools/evidence/commands.cpp, tools/evidence/CMakeLists.txt and tests/evidence/CMakeLists.txt; this feature owns
`arm_check.cpp`, the `arm-check` command, `tests/evidence/arm_check/` and the cap_0055 names. It also edits
src/cli/studio/studio_core.h (one trailing Host field) and studio_provider.{h,cpp}, which no sibling plan on disk names;
tests/privacy_provider.cmake is append-only (shared with the privacy/provider group).

## Constitution Check

- I Native toolchains: C++/CMake. PASS
- II Offline core: mg_core and mg_studio_cli stay network-free; the hook only carries a host's object. PASS
- III Safe optional integrations: consent gate, budget reservation, one call, no retry/switch/resend reused unchanged;
  unavailable is typed and announced; a fixture is labelled mock. PASS
- V Proportionate verification: one test host, one script; planted faults (bypass, relabel) are cases. PASS
- VII Privacy: the receipt carries hashes and counts only. PASS
- Studio 2.0: no competing mutable score; provider calls go through the one dispatch path. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1341-mg-1341-privacy-provider-experiment-runner-mg-evidence-researcher-cr/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/host-backend.md, contracts/arm-check.md
└── checklists/requirements.md, checklists/route-honesty.md
```

### Source Code (repository root)

```text
src/cli/studio/studio_core.h          # HostBackend struct; Host::providerClient (trailing, empty in product hosts)
src/cli/studio/studio_provider.h      # resolveProvider(spec, const Host*); ResolvedProvider.backend/live/worstUsd
src/cli/studio/studio_provider.cpp    # host row in classes(); host:<name> resolution; label/price refusals;
                                      # consent scope host:<name>; manifest backend + wire_receipt
tests/core_standalone/host_backend_check.cpp   # test host with fixture backends (ac01, ac02)
tests/privacy_provider.cmake          # two tests (append only)
tools/evidence/arm_check.cpp          # mg_evidence arm-check
tools/evidence/commands.cpp, tools/evidence/CMakeLists.txt   # registration (append only)
tests/evidence/arm_check/arm_check.cmake       # planted arm_cell files (ac03)
tests/evidence/CMakeLists.txt         # ac03 (append only)
docs/cli/README.md                    # --provider host:<name>, new codes
tests/resources/generated/reference/interfaces/interface-index.json   # regenerated (new codes/schema)
tests/r6/end_user_paths/honesty-reasons.json   # entry for host_backend_check
```

**Structure Decision**: the host hook is the only new seam; everything else reuses the dispatch path.

## Splits

- Live host backend (new id, operator-consented): a host (midigenesis_ws) supplying a real network client behind
  `providerClient`, with TLS/allowlist rules. Not planned here.
- Experiment scripts writing `mg.evidence.arm_cell/1` lines (new id or the scripts' own feature). Not planned here.
- No GUI part.

## Complexity Tracking

None.
