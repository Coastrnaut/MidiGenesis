# Implementation Plan: Scoped paid request builder, modes S, W and S-nolock (MG-1109)

**Branch**: `round8/mg-1042-1110-expkit` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

## Summary

A new paid route for the 400 USD study beside the RC1 whole-song bench route. A pure, Qt-free builder in
`src/evolution/scoped_request.{h,cpp}` makes the S, W and S-nolock first requests (`mg.scoped.request/1`) and their
hashes; kit operations in `tools/evidence/kit/ops/scoped/` store the request once per brief, dispatch it through
`mg_real_run` (MG-1081) and apply the reply through the studio plan path (S with locks, S-nolock and W over a
recorded lock-free copy). Thirteen mock or zero-transport tests. Implement starts at X06 after MG-1043, MG-1044 and
MG-1078..MG-1081; work is split into six slices (rule 7).

## Technical Context

**Language/Version**: C++20.

**Primary Dependencies**: `mgl::modelReference()`; `extractMgl()` (declared in
include/midigenesis/evolution/comparative_benchmark.h:164, read-only reuse); `instructionPayload()`
(include/midigenesis/orchestration/region_instructions.h:91) for the `scope` member; the studio plan path
(`preview()`, src/cli/studio_plan.cpp, refusal at :283); MG-1043 operation registry and seeded order; MG-1044
record fields and checker; MG-1078 consent/dry-run/spy; MG-1079 study profile and reserve; MG-1080 leak scan;
MG-1081 `mg_real_run`; MG-1102 oracle for D_lock parity.

**Storage**: stored requests and attempt records in the run folder (MG-1044 layout).

**Testing**: `tests/evolution/scoped_request_test.cpp` (builder, goldens, determinism) and
`tests/evidence/kit/scoped.cmake` (operations on mock provider and spy); goldens under
`tests/fixtures/scoped/`.

**Target Platform**: Windows x64 (record), Linux and macOS (development).

**Project Type**: core library function plus kit operations.

**Performance Goals**: none (one request per cell).

**Constraints**: builder in mg_core must not link Qt or network; no CTest runs the paid route; the bench files
(src/evolution/comparative_benchmark.cpp, tests/tools/real_validation.cpp) get no diff.

**Scale/Scope**: about 1,300 lines across 6 slices; 13 tests; about 16.5 h.

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchains, Qt-free core | builder in mg_core, Qt-free | pass |
| II Offline default, consent, no silent fallback | MG-1078 consent; no substitute output; tests zero transport | pass |
| III Locks, transactional changes | S applies locks; lock-free copy recorded, never promoted | pass |
| IV MIDI correctness | scoring against manifest L by product and oracle | pass |
| V Test-first evidence | goldens and planted records first | pass |
| VI Honest quality; mocks never real | mock refused as a result | pass |
| VII Privacy, spend limits | leak scan; reserve before send; uncertain never resent | pass |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/evolution/scoped_request.h   ScopedMode {S, S_nolock, W}; build(); hashes
src/evolution/scoped_request.cpp                 system constant, canonical user turn, blanking, hashes
tools/evidence/kit/ops/scoped/store.cpp          build once per brief, store before dispatch, pairing
tools/evidence/kit/ops/scoped/apply.cpp          S apply with L; lock-free copy (L0) for S-nolock and W; refusal_code
tools/evidence/kit/ops/scoped/ops.cpp            operation registration (S, S_nolock, W) with versions
tests/evolution/scoped_request_test.cpp          tests 2, 4, 11 (and the golden checks)
tests/evidence/kit/scoped.cmake                  tests 1, 3, 5-10, 12, 13
tests/fixtures/scoped/                           T_S and T_W goldens, dev briefs, planted records, mock replies
```

**Structure Decision**: as the spec Clarifications.

## Slices (rule 7, reported to the PM)

| Slice | Content | Tests | About |
|---|---|---|---|
| a | builder, system constant, T_S golden | 2 (S part), 11 | 3 h |
| c1 | `whole` mode, T_W, scope-stripped hash | 2 (W part), 4 | 2.5 h |
| b1 | stored-once request, S-nolock pairing | 3 | 2 h |
| b2 | lock-free copy, no promotion | 6, 7, 8 | 2.5 h |
| s | S operation, `refusal_code` | 5 | 2.5 h |
| c2 | W operation, planted rows, safety | 1, 9, 10, 12, 13 | 3 h |

## Complexity Tracking

| Item | Why | Simpler option rejected |
|---|---|---|
| Repair text held as a constant in the new builder | the bench file must stay byte-unchanged | moving it to a shared function would edit the bench file; a test proves the two texts are equal |

## Implementation notes (implement step, 2026-12-10)

- **Done on this branch: slices a and c1** (T003-T009): `include/midigenesis/evolution/scoped_request.h`,
  `src/evolution/scoped_request.cpp` (mg_core, Qt-free, picked up by the module glob), `tests/evolution/` with
  `evolution.scoped_request`, the dev briefs and the T_S/T_W goldens under `tests/fixtures/scoped/` (`-text` in
  .gitattributes; pins rule class determinism). The bench files have no diff.
- **First-request and template bytes.** First request = canonical JSON `{"system": <text>, "user": <mg.scoped.request/1
  object>}`; the user turn sent is the compact user object. Template bytes = line 1 the canonical `{"system_sha256", "user"}` with the user object blanked (the system text
  enters by its sha256, because its `mgl::modelReference()` tail carries the schema hash whose single source is
  include/midigenesis/mgl/schema.h, governance.r6_model_ref_single_source), then one
  JSON-string line per registered repair text of the mode (compile error for all modes, the lock-refusal line for S and
  S_nolock). FR-005 "T_W = T_S minus `"scope":""`" therefore holds for line 1 (the request), checked byte for byte; the
  lock-refusal line is in T_S only, as the Clarifications require. Recorded hashes: see `tests/fixtures/scoped/T_S.sha256`
  and `T_W.sha256` (T021 reports them to the PM).
- **Scope version label.** `instructionPayload()` writes the version label only into its plain-language `scopeText`, not
  into the payload object, so the sent bytes never carry a branch or revision id; the builder takes the payload object.
- **Not done here: slices b1, b2, s and c2** (T001 kit part, T002 kit tests, T010-T020). Their start condition
  (tasks.md) is MG-1078..MG-1081 implemented; those features are on `round8/mg-1078-1101-paidroute`, not on this
  branch, and MG-1102's oracle (D_lock parity) is not here either. They stay open for the slot that holds the paid
  route, or for this group after that branch lands in round8/integ. No provider is called by anything in this feature.

## Implementation notes (slices b1, b2, s, c2; T023, 2026-12-10, branch round8/mg-1109-paid-request-builder)

- **Where.** `tools/evidence/kit/ops/scoped/{scoped.h,store.cpp,apply.cpp}`; the three rows `scoped_S/1` (M1),
  `scoped_S_nolock/1` (M3) and `scoped_W/1` (M2), route `paid`, are in the one registry table
  (`tools/evidence/kit/ops/registry.cpp`) instead of a separate `ops.cpp` (the table is the registry's single list).
- **Kit seams added (MG-1043 files, backward compatible).** `Operation::prepare` (a pre-dispatch step `kit run` calls
  for every attempt, in plan order, before the first dispatch, in every mode including dry_run) and `maxCalls` (the
  dry-run worst case, 2 for the scoped rows); `OpContext` gains the run folder, plan, plan row, pins and prepared
  fields; `OpOutcome::fields` (record fields of the terminal line); `kit run --pins FILE` (mg.kit.pins/1) and
  `--mock-replies DIR` (mode mock only, scripted replies `<attempt id>-<seq>.txt`, labelled mock); `refused` is a
  terminal status of `kit run`; `requests/` is a runner-owned folder of the run.
- **Stored once (FR-006).** The pre-pass builds S and W once per brief from the base compiled at the brief seed and
  writes `<run>/requests/<brief>/{S.request,W.request,base.mid,store.json}` (`mg.kit.scoped_store/1`); a later attempt
  reads it and never rebuilds it. S_nolock sends `S.request`; a byte change is `request_differs` before send.
- **Plan path and refusal code (FR-007).** The reply is applied with `orch::wb::loadPlan` over the base; the refusal is
  `orch::wb::planPathRefusal`, a Qt-free function moved out of `src/cli/studio_plan.cpp` `preview()` (which now calls
  it; behaviour unchanged), so the route and the studio plan path share one rule and the code is copied verbatim.
  The compiler keeps locked notes of a locked track (it does not refuse a changed locked note); a reply that drops or
  rewrites locked material the compiler cannot keep (for example the locked track) is refused `ws.service.locked`.
- **Lock-free copy (FR-008), lead decision (reversible).** `kit.scoped.copy_unlocked` is recorded in each S_nolock and
  W record (`copy` {operation, L0, tag ablation, candidate false}); the copy is the base with every lock cleared,
  built in the attempt's own process and never written to a workspace, so no person-facing branch or base revision
  can change and the kit has no candidate list for it to enter. A WorkspaceService cell branch is not used: the kit
  never opens a person's workspace.
- **Hashes.** K0 = sha256(""), X = sha256 of the scope payload's canonical JSON, G = sha256 of {"scope":"whole"},
  L/L0 = sha256 of `orch::wb::lockSnapshot`; all recorded in `store.json` for the brief manifest (P06).
- **Model and effort (FR-012 part).** The arm's `params.model`/`params.effort` against the run's pins; a mismatch is
  refused before send (`evidence.kit.model_mismatch`/`effort_mismatch`), as is `request_too_large`
  (`params.max_request_bytes`, default 400000). The MG-1079 study profile is MG-1079b scope (its T018-T022 moved
  there); the pins file is the stand-in until it lands.
- **Not in this feature.** The real transport (the spy is the only Transport; kit run refuses mode paid until MG-1078's
  authorization record is wired into the kit), consent, durable reserve, uncertain-resend after restart and the
  leak scan of a real send stay with MG-1078/MG-1079(b)/MG-1080/MG-1081 and the zero-send rehearsal MG-1097/MG-1098.
  The reserve-lane real_validation commits 9b3f7472b (optimised ledger, joint spend read, run mutex, stream-seed) and
  f4345c35f (streams test) were read as references: they change the bench program `tests/tools/real_validation.cpp`,
  which FR-011 keeps byte-unchanged here, so they belong to MG-1079/MG-1079b and nothing was ported.
