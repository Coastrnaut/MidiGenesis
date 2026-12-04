# Implementation Plan: Drafts and provenance: promote merges, approvals name their author, compose rounds run

**Branch**: `feat/mg-834-drafts-provenance` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/834-mg-834-drafts-and-provenance-promote-merges-approvals-n/spec.md`

## Summary

Close RP-178 F5-07, F5-08 and F5-09 (docs/lab/eng-support/bug-audit/area-5-orchestration.md).

1. **Promote merges (F5-07)**: `promoteDraft` (src/orchestration/collaborative_mode.cpp, shared by the autonomous and
   collaborative Run controls promotion) stages the promotion with the MG-384 three-way merge (`ws::stageMerge`, the
   same merge `midigenesis_ws promote` and Edit > Merge from branch use) of the draft head into main. When main has not
   moved since the merge base (fast forward) the draft's content is committed exactly as before (the plan travels with
   it). Otherwise the merged envelope (main + every non-conflicting draft change) is committed; any conflict refuses the
   promotion with `ws.merge.conflicts` and a message that names the count and the first conflicting items
   (`<kind> <identity> (<reason>)`), main untouched. The commit stays one merge version (first parent main, second parent
   the draft head) with the promote decision in the same transaction and the `mode.decision` event, as today. An
   optional `PromotionSummary` out-parameter reports fast-forward, items taken and notes dropped as locked, for the
   studio's success text. The Run controls confirmation text and success text describe the merge
   (session_controls_bar.cpp, studio_shell.cpp).
2. **Approvals name their author (F5-08)**: `SessionProposal` (include/midigenesis/orchestration/coordinator.h) gains
   `ProposalAuthor author` (kind `offline_engine | provider | person`, provider name, model, mock flag, `label()` =
   "offline engine" | "person" | "<provider> <model>"). The coordinator sets it per proposal from what produced the
   proposal's content:
   - lead composer plan: provider when the plan's provenance used the provider's suggestion (source model/mock and no
     fallback reason), else offline engine;
   - proposals made through the role tool loop's propose tool: provider (the model's own tool call), from the role
     step's provenance;
   - every other role proposal (music theorist chord revision, transition specialist, MG-614 specialists' native
     candidates and regenerations, revision specialist): offline engine, because their content is computed by the
     offline engines (a provider, when consulted, only writes commentary; it stays in the run log);
   - `Coordinator::submit` (a caller's proposal): person by default, or the author the caller passes.
   A Qt-free helper `approvalProviderRef(const ProposalAuthor&, sessionProfile, sessionModel)` maps the author to the
   recorded `ws::ProviderRef`: offline engine -> `{offline, offline-engine}`, person -> none, provider -> `{session
   profile, author model or the session model}`. `ComposerSessionService::approveRow` and the session candidate save
   (src/gui/composer_session.cpp) use it instead of the session-wide provider labels.
3. **Compose rounds run (F5-09)**: root cause (research.md R3): the composed draft has no MGL plan, so the revision
   specialist finds no planned engine and every round stops at `no_candidate`. Fix: the full-song workflow gives the
   durable critique loop a regeneration plan (decompiled draft + recorded track engines, exact-note directives removed)
   and the revision specialist matches plan sections by name, else by identical bars. `midigenesis_ws compose --rounds
   N` then runs its rounds on the default song, and the report carries `critique_detail` (the stop detail, e.g.
   `orch.revision.infeasible: ... (64 findings left)`) and `rounds_run` (rounds evaluated) in `mg.fullsong.report/1`;
   the text output prints the stop reason, its detail and "<rounds run> of <N> rounds ran". Exit codes unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64), CMake presets.

**Primary Dependencies**: mg_core (orchestration, workspace, composer; Qt-free); Qt 6 only in gui and cli_ws.

**Storage**: song workspace (SQLite store through the workspace service); no schema change (new JSON fields only).

**Testing**: CTest; `core.r6_approval_provenance` (Qt-free program in tests/r6/drafts_provenance, registered from
tests/core/CMakeLists.txt), `gui.r6_promote_merges_main_edits` (offscreen QTest program, tests/qt/CMakeLists.txt),
`cli.r6_compose_rounds_run` (C++ check program that runs `midigenesis_ws compose` in fresh workspaces; C++ first, no
Python tooling).

**Target Platform**: Windows 11 x64 desktop studio and CLI.

**Project Type**: desktop application + CLI over a shared Qt-free core.

**Performance Goals**: compose with `--rounds 2` stays within the existing ctest time budget (under 120 s).

**Constraints**: mg_core Qt-free; offline, zero outbound connections, 0 USD; scripted mock providers only; no new exit
codes; no new error codes (reuse `ws.merge.conflicts`, `orch.revision.infeasible`).

**Scale/Scope**: 3 named tests; ~8 source files.

## Constitution Check

- Qt-free core: all logic changes in orchestration and workspace (mg_core); Qt only in gui and cli_ws. PASS.
- Offline default / no silent provider switch / no resend: no provider use added; tests use scripted mocks. PASS.
- Locks and transactional changes: promotion goes through the workspace service commit (locks re-checked, stale refused);
  the shared merge reports locked material as conflicts (MG-829 track identity applies). PASS.
- Test-first: every acceptance scenario has a failing test first. PASS.
- No attribution, MIT, no artist imitation. PASS.
- Post-design re-check (after research.md, data-model.md, contracts): unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/834-mg-834-drafts-and-provenance-promote-merges-approvals-n/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/drafts-provenance.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/coordinator.h       # ProposalAuthor on SessionProposal, approvalProviderRef
include/midigenesis/orchestration/collaborative_mode.h # PromotionSummary, promoteDraft merge contract
include/midigenesis/orchestration/autonomous_mode.h    # promote(..., PromotionSummary*)
include/midigenesis/orchestration/full_song_workflow.h # critiqueDetail, roundsRun
src/orchestration/coordinator.cpp
src/orchestration/collaborative_mode.cpp
src/orchestration/autonomous_mode.cpp
src/orchestration/full_song_workflow.cpp
src/orchestration/revision_specialist.cpp            # plan section by bars fallback (research.md R3)
src/gui/composer_session.cpp
src/gui/session_controls_bar.cpp
src/gui/studio_shell.cpp
src/cli_ws/ws_cli.cpp
tests/r6/drafts_provenance/approval_provenance_check.cpp     # core.r6_approval_provenance
tests/r6/drafts_provenance/test_promote_merges_main_edits.cpp # gui.r6_promote_merges_main_edits
tests/r6/drafts_provenance/compose_rounds_run_check.cpp       # cli.r6_compose_rounds_run
tests/core/CMakeLists.txt, tests/qt/CMakeLists.txt, tests/cli_ws (registration)
```

**Structure Decision**: existing modules; the boundary (P2) is mg_core (Qt-free): composer, orchestration, workspace;
Qt: cli_ws, gui.

## Data and fixtures

- Workspaces with a draft and a later main edit: the mode-session fixture (tests/core_standalone/session_mode_fixture.h)
  in an offscreen studio over a temporary workspace folder.
- Scripted AI and offline proposals: a scripted mock provider (counted, no network) that answers the lead composer's
  suggestion schema, with `providerCallsPerSession = 1` so later roles run offline.
- The four RP-178 compose inputs: `compose --rounds 2 --seed 7`, `--rounds 3 --seed 1|2|3 --preset pop` (the reference
  study and the pop preset).

## Deliverables and evidence

The files above. Evidence: `.autonomy/evidence/MG-834/drafts-provenance.md` (command, exit code, log sha256, revision)
plus the test logs.

## Assumptions

- Fast-forward promotions keep the earlier exact-draft behaviour, including plan changes; only a promotion over a main
  that moved uses the merged envelope (where a plan change on the draft is a plan conflict, as the shared merge defines).
- "Made from the provider's answer" is decided per proposal by what produced its content (see Summary 2); provider
  commentary alone does not make a proposal provider-authored.
- The recorded profile for offline-engine approvals is `offline`, model label `offline-engine` (the badge logic reads
  profile `offline` without audit rows as algorithmic).
- `rounds_run` counts evaluated rounds (kept or rolled back); "review job" in the spec is one evaluated round.
- Restored (saved) proposals keep the author stored with their candidate (unchanged path).

## Known issues

- The existing suite test_collaborative_mode (tests/unit/test_collaborative_mode.cpp) asserted the old contract that a
  promotion replaces main with the draft exactly even after another person edited main; it now asserts the merge
  contract of FR-001 (the main edit is kept beside every draft note). The fast-forward case still equals the draft.
- The prompt names src/gui/collaborative_mode.cpp and src/composer/full_song_workflow.cpp; the real files are
  src/orchestration/collaborative_mode.cpp and src/orchestration/full_song_workflow.cpp (both mg_core).
- `--preset pop` compose rounds still stop at `no_candidate` (no variant reduces the deviation); reported with detail,
  not changed (outside FR-010, which names the default song).
- (analyze C1, MEDIUM) The GUI wiring of approvals and candidate saves (FR-008/FR-009) is covered through the shared
  Qt-free `approvalProviderRef` helper and a bridge commit in `core.r6_approval_provenance`, not by an offscreen
  composer-session run with a provider.
- (analyze D1, MEDIUM) Compose review-stage outputs change because rounds now run; the plan, foundation and later
  stages are unchanged; no stored fixture pins review output (existing compose suites must stay green).
- (analyze D2, MEDIUM) The revision specialist's bars fallback lets other callers revise a window whose plan section was
  renamed (previously skipped); covered by the revision and critique suites.
- (analyze G1, LOW) The core-release build and tests are skipped in the slot (lead override B6; the gate covers them).

## Complexity Tracking

No constitution violations.
