# R8F01 planning note: authority, ledger IDs and integration hygiene (G1, slot-2)

Static planning only. No MG ids, no bind, no Spec Kit, no ledger edits. Branch `round8/plan-g1-census`, input revision
`e2e2415c6` (round8/integ head, cut from main `e0315191c`). Main was at `07a97733e` (one CLAUDE.md commit ahead).

## 1. Scope

Plan handle R8F01 (master plan §6) plus the folded alias F04 (§6.1). Phase 0. Entry: the recorded MG-769 freeze
(OD-R8-16 replaces the X06 entry for isolated work); X06 still gates live retirement and main integration.

The ledger-ID part (four-digit ids, MG-999 to MG-1000 boundary, extend --round 8, parser) is the lead chore on
`round8/chore-mg-four-digit` (slot-6, head `a6d53dca3`). This note does not plan it and touches no `tools/ledger` file.

What stays in F01 for G1:

| AC | Subject | Kind | Owner in this plan |
|---|---|---|---|
| R8F01-AC01 | Old ledger roundtrip (statuses, ids, evidence, edges) | mg_ledger test | after the chore merges; see §5 |
| R8F01-AC02 | ID boundary MG-998/999/1000 | mg_ledger test | **lead chore** (done there: governance.r8_mgid_unit, governance.r8_ledger_four_digit) |
| R8F01-AC03 | MG-769 pass only on original T015-T023 + freeze-env | record check | F01 |
| R8F01-AC04 | Owner authority before/after X06 | decision matrix | F01 |
| R8F01-AC05 | Concurrent allocation, stale ledger refused | mg_ledger test | after the chore merges; see §5 |
| R8F01-AC06 | Status accounting (original pass, successor, retired) | mg_ledger report | after the chore merges |
| R8F04-AC01 | Ref drift: main moved since snapshot, ordinary merge | integration check | F01 |
| R8F04-AC02 | Build isolation | runbook only (§2.3) | CLAUDE.md/role text, no product test |
| R8F04-AC03 | Old macOS branch: authorized cherry-picks only | integration check | F01, reuses the kept-branches audit |
| R8F04-AC04 | Build token deferral | runbook only (§2.3) | CLAUDE.md/role text |
| R8F04-AC05 | Merge review: unexpected file outside allowed paths | integration check | F01 |
| R8F04-AC06 | Context reset from Git, not chat memory | runbook only (§2.3) | CLAUDE.md/role text |

Exit (§6): original pass evidence, ledger roundtrip and the 999/1000 boundary, stale write refusal, branch ancestry,
exact scope review, no automatic main integration.

## 2. Current facts (file:line at e2e2415c6 unless noted)

- `CLAUDE.md:3` already names the Round 8 master plan as authoritative scope from the MG-769 pass record and the
  branch-local pending ledger on round8/integ. Main `07a97733e` changes the agent cap (6 to 8 agents) after the cut.
- `.specify/memory/constitution.md:61` still says "610-feature cumulative AutoCreator ledger"; `:111` is version 2.3.0,
  last amended 2026-12-07. It still requires one spec directory per feature on main and a minimum catalog. Master plan
  §12.1(4) says these need versioned owner amendments before conflicting work (spec deletion, gate changes, catalog
  reduction). Not done yet.
- `docs/lab/engineering/steer.md` §10 (PM orchestrates) is still the live coordination rule; §12.1(4) asks to
  reconcile it with OD-R8-16.
- Ledger (branch and main `07a97733e`): 993 features, MG-769 `state: pending`, 97 predecessors, `source_revision`
  null. `specs/769-mg-769-evidence-build-freeze/tasks.md:47-58`: T015-T017, T019-T021, T023 unticked; T018, T022
  ticked. Amendment `specs/769-.../amendments/001.md` exists. Main has the bin-root manifest commit `cddd8b152`; a gate
  on `06b90be17` was running at 17:18 EST (`.claude/worktrees/gate-mg769.log`). So the freeze exists but the pass is not
  recorded yet. F01 must re-read this at bind time.
- Validator ancestry check tests the checkout HEAD, not main (§12.1(2), validate.cpp:409-411/:604 per the plan).
  A branch can validate its own ancestor; that is not main acceptance.
- Kept unmerged branches: `round8/plan-branch-audit` (`4a4851fc3`) lists 16 branches vs main `07a97733e`
  (10 superseded, 1 merged, 4 unique incl. MG-896 consent store, plus the macOS channel branch). F01's AC03 can reuse
  that audit's method (`git cherry`, `git rev-list --left-right`).

## 3. Proposed design

Three small pieces, no new tool:

1. **Authority record (AC04).** One decision table in the F01 spec, not a new doc: each rule (CLAUDE.md lines,
   constitution principle, steer.md §10, OD-R8-1..16, Q-R8-1..3) with source commit, date, scope (RC1 / isolated
   Round 8 / after X06) and the effect. The constitution amendment text (version 2.4.0: scope wording, spec-path
   lifecycle per OD-R8-5, Round 8 ids) is drafted in the spec, applied only with the owner's direct words in the lead
   session. Unknown D08 codes and unapproved I-R items are listed as "not mapped", never invented.
2. **MG-769 pass check (AC03).** A read-only check in `mg_repo_check` (new `checks/freeze_pass.cpp`): given the
   ledger, the MG-769 tasks.md and amendment 001, it refuses `pass` unless T015-T023 are all ticked and every named
   evidence path (freeze-env, evidence-build.json, evidence-build-check.json) exists in the cited commit. Planted
   fixtures: one task missing, freeze-env missing, successor id reused. It never runs the freeze or reads out/.
   Default: do this as a check, not a change to `mg_ledger set` (keeps tools/ledger to the chore owner).
3. **Integration checks (R8F04-AC01/03/05).** One CMake script `cmake/integration_review.cmake` (portable,
   execute_process + git only):
   - `drift`: merge-base of round8/integ and main, list of main commits not in integ, refuse a squash (no second parent).
   - `allowed-paths`: compare `git diff --name-only <base>...<branch>` with the group's allowed path list (from the
     brief, one file per group in the spec); unexpected file blocks with the path.
   - `ancestry`: refuse when a restricted ref (platform/macos-arm64) is an ancestor of the candidate; list unpicked
     eligible commits with `git cherry`.
   Disposable fixtures: a temp repo built in the test (no network, no real branches touched).

Runbook ACs (R8F04-AC02/04/06) become wording in CLAUDE.md/role briefs through the lead, recorded as operator conduct.

## 4. File ownership

F01 (G1) will touch: `tools/repo_check/checks/freeze_pass.cpp` (new), `cmake/integration_review.cmake` (new),
`tests/governance/r8/` (new folder: fixtures + registration), its specs/ folder. Drafted text only for CLAUDE.md and
the constitution (the lead applies). Never touches `tools/ledger/*` (chore), the master plan, or the ledger.

## 5. Predecessors and ordering

- Lead chore four-digit ids verified and merged into round8/integ (needed for any bind).
- AC01/AC05/AC06 are `mg_ledger` behaviors (tools/ledger). Recommendation: assign them to the chore owner as a
  follow-up in the same files, or to F01 only after the chore merges, so tools/ledger has one writer.
- MG-769 recorded pass (for AC03's positive case on real data; planted fixtures work earlier).

## 6. Independent oracle and tests

- AC03: hand-written fixture ledgers and tasks files; expected verdicts written by a reviewer who did not write the check.
- AC04: decision matrix reviewed by the PM (independent sign-off per the AC).
- R8F04 checks: disposable git repos created in the test; expected parents and unpicked lists hand-computed.
- Targeted tests only (`ctest -R "^governance\.r8_"`), through the test token.

## 7. Risks

- MG-769 state changes while F01 is planned: re-read ledger and tasks at bind.
- Constitution amendment is owner-only; F01 cannot pass AC04 without it. Mark blocked, keep the rest moving.
- `allowed-paths` lists drift from briefs: keep them in the spec, one per group.

## 8. Open questions (recommended default)

1. Who owns AC01/AC05/AC06 (tools/ledger)? Default: the chore owner, as one follow-up after the chore merges.
2. Freeze-pass as a repo check or an mg_ledger refusal? Default: repo check (read-only, no tools/ledger edit).
3. Constitution version for Round 8: default 2.4.0 drafted in the F01 spec, applied by the lead on owner words.
