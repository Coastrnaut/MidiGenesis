# R8F41 planning note: product qualification, stabilization and integration readiness (slot-2)

Static planning only. No MG ids, no bind, no Spec Kit, no configure, builds or test runs (paid window active).
Branch `round8/plan-g1-census`, input revision `e2e2415c6`. Test names come from the F05 census.

## 1. Scope

Plan handle R8F41 (§6) with folded aliases F42 and F45 (§6.1), §8 "Single release qualification checklist", §3.3
POP-05/POP-06, §2.2 phases 6A/6B/7 and "Integration". Entry: product slices, F24/F27/F31-F40/F46 as applicable, F43
for final readiness only. Owner/reviewer: QA, PM, research, the owner/operator.

Acceptance references (case ids preserved; many are shared executions with their own assertion):
- **R8F41-AC01** Quick inspiration (human; shared R8F23-AC01): playable MIDI and task completion observed; no hidden
  paid dependency.
- **R8F41-AC02** Scoped work (human; shared R8F23-AC02): protected events exact, choice understandable; planted
  outside edit fails.
- **R8F41-AC03** Arrangement (human; shared R8F17-AC01): sections/roles reviewed; repeat-only/truncation diagnosed.
- **R8F41-AC04** Inspector (human; shared R8F21-AC04): correct distinction, reversible safe change, no auto-correction.
- **R8F41-AC05** Preset (human; shared R8F19-AC04): technical validation, human evidence level and rights.
- **R8F41-AC06** Readiness: owner/volunteer tasks and failed/unavailable host cases; explicit scope, blockers, limits.
- **R8F42-AC01..06** Exact candidate gate; no docs/Python on a disposable candidate; independent science review;
  critical mutation map; product MIDI/lock/host (shared R8F22-AC06); performance (shared R8F28-AC06).
- **R8F45-AC01..06** Branch drift (shared R8F04-AC01); spec lineage (shared R8F02-AC04); gate evidence same
  candidate (shared R8F42-AC01); honest release scope (shared R8F22-AC06); owner authorization blocks a merge;
  research handoff of the $400 protocol only.

Exit (§6): the §8 exact-candidate checklist, all predecessor evidence, explicit unsupported scopes and missing
human/host results, no automatic merge; reopen affected stabilization after any source change.

## 2. Current facts (file:line at e2e2415c6)

- **Several release gates exist today, overlapping.** `tools/repo_check/checks/release_readiness.cpp` (1454 lines;
  rules RR1-RR4 at :12-13; fake pass RR2 :359-390; real-validation RR3 :408-436; tag/MG-135 RR4 :704-709; decision
  always HOLD per OD-4, :6), `quality_gate.cpp` (1184, "quality release gate"), `distribution.cpp` (1088, MG-299
  claims/notices/SBOM), `check_package.cpp` (414), `release_docs.cpp` (633), `owner_walkthrough.cpp` (379),
  `cmake/release_regression.cmake` (405, MG-297 offline release regression: configure, builds, tests, package,
  offline smoke), `cmake/QualityGate.cmake` (129). Reports in `docs/lab/engineering/release/` (release-readiness,
  quality-gate, final-reconciliation, offline-regression, packaging). §8 asks for **one checklist, no duplicate
  release gates**.
- **The current readiness areas are MG-range areas** (`docs/lab/engineering/release/release-readiness.md:21-31`:
  workspace MG-317..356, provider safety, performance, accessibility, fault suites, journeys, documentation, CI,
  licensing, Round 4, Round 5), not the §8 areas (authority, offline first song, scoped safety, arrangement,
  inspector/presets, MIDI/DAW, musician tasks, starter MIDI, native/kit, independent science, tests/build,
  speed/readability, security/reliability, documentation, integration). Owner-pending human items are already kept
  apart and never counted as passed (`:48-58`). That separation is the pattern to keep.
- **RR4 vs the owner's tag decision.** RR4 refuses any git tag (`release_readiness.cpp:704`). The owner approved a
  v0.1.0-rc.1 pre-release tag on 2026-12-08 (memory note "owner release decisions"); no tag exists locally today.
  F41 must turn RR4 into "tag only with a recorded owner authorization", not keep a blanket refusal.
- **Existing qualification tests to reuse:** release.offline_pre_acceptance, release.offline_smoke,
  ux.studio2_first_song, test_composer_journey, cli.r6_journeys, core.round5_journeys, governance.keyboard_journey,
  governance.owner_walkthrough, governance.sbom, governance.qt_attribution, governance.distribution,
  governance.release_readiness(+negative), governance.quality_gate(+negative), governance.r6_release_{complete,reuse,
  verify}, evidence.r7_release, docs.r6_operator_desktop_walkthrough.
- **DAW:** REAPER 7.86 qualified only for SMF export v2; Ableton 12.4.16 automated attempt incomplete
  (`docs/lab/reference/guides/daw-compatibility.md:13,16`). Owner launchers in `cmake/owner/`.
- **Gate:** `cmake/gate.cmake` default steps configure/build/test Release and core Release; reruns once and records
  known-flaky (CLAUDE.md). §8 forbids a retry-only pass as complete.

## 3. Proposed design

1. **One checklist, data first.** A typed checklist file (`tools/release/checklist.tsv` or JSON, machine resource, not
   Markdown) with one row per §8 area: required evidence kinds (gate manifest, CTest names, human task record, host
   report), blocking rule, and status vocabulary: `technical_pass`, `human_observed`, `not_run`, `unavailable`,
   `blocker`. One reader: `release-readiness` is rewritten to evaluate this checklist on an exact candidate SHA,
   keeping RR2/RR3 logic (fake pass, mock labelled real) as rules. `quality-gate`, `distribution`, `release-docs` and
   `check-package` become evidence providers that the checklist names, not separate verdicts. Retiring any duplicate
   rule goes through F03 (classification) with a before/after assertion map; F41 never deletes a check itself.
2. **Exact candidate binding (R8F42-AC01, R8F45-AC03).** Every evidence row carries the candidate SHA and a digest;
   any row from another SHA or a dirty tree is `stale`, never pass. A retry-only pass is reported as
   `passed_on_rerun` and blocks "complete".
3. **Docs/Python-absent candidate (R8F42-AC02).** A disposable clone with `docs/` removed and no Python on PATH runs
   configure/build/required tests; uses F05's read trace if available. Planted docs read must fail.
4. **Preliminary qualification (AC01-AC05, phase 6A).** Pop slice first (OD-R8-11): owner tasks POP-05/POP-06 in a
   task record template (time, help, kept material, frustration, next change), REAPER automation on SMF export v3,
   Ableton manual import/edit/export/reimport on Windows if the owner runs it. Missing = `unavailable`, never pass.
   Starter MIDI: rights-reviewed examples with version/seed/import steps, separate from all-attempt evidence.
5. **Optional Open in REAPER (6B):** only after preliminary qualification and owner approval; separate item.
6. **Final readiness (phase 7, after F43):** final diff and ancestry (shared with F01 drift check), full gate on the
   exact candidate, three CIs, signoffs (PM, research, QA), owner merge decision recorded; the tool refuses
   "ready to merge" without it (R8F45-AC05). Any source change after stabilization reopens the affected rows.
7. **Research handoff (R8F45-AC06):** protocol readiness only; no calls, no outcomes.

## 4. File ownership

F41 owns: `tools/repo_check/checks/release_readiness.cpp`, the new checklist data file, `tests/governance/r8/
release_*` fixtures, the task record template (data), and its specs/ folder. Reads/consumes (no edits): quality_gate,
distribution, release_docs, check_package checks (their retirement is F03), `cmake/gate.cmake` and CI (F27),
DAW launchers and comparers (F22), human-task content of F17/F19/F21/F23, F05 trace, F01 drift/ancestry check.
`docs/lab/engineering/release/*` reports are regenerated by the tool, and their final pruning is F43.

## 5. Predecessors

All product slices (F11/F13/F14-F20/F22/F23), F24, F27, F31-F40, F46 as applicable; F01 integration checks; F03
for any gate retirement; F43 before final readiness. Preliminary qualification can start once the pop slice and F22
REAPER v3 qualification exist. X06 and the owner's merge decision for integration.

## 6. Independent oracle and tests

- Planted evidence sets: stale SHA, dirty tree, rerun-only pass, mock labelled real, human task missing, unavailable
  host, tag without authorization; each must give the expected status (hand-written expected table, reviewer not
  the author).
- Human evidence is the owner's own record; the tool only checks presence, SHA and scope wording, never infers
  preference.
- Independent science row consumes research's sign-off; engineering cannot mark it.

## 7. Risks

- Consolidating four gates could hide a protected rule: keep every current rule mapped (F03 map) before removal.
- Human sessions are scarce: one manageable blind session per candidate (§10.1); record "not evaluated" otherwise.
- RR4 change touches release authority: owner wording needed; default stays HOLD.

## 8. Open questions (recommended default)

1. Checklist format: TSV or JSON? Default JSON with a fixed schema (needs nested evidence lists), read by
   mg_core's JSON reader.
2. Does release-readiness keep the old MG-range areas? Default: no; old report stays in Git history, new report
   lists §8 areas only.
3. RR4: default "tag allowed only with a recorded owner authorization id"; decision stays HOLD without it.

## 9. Proposed grouping

- **F41-A checklist engine:** typed checklist, release-readiness rewrite, exact-candidate binding, stale/rerun rules,
  RR4 authorization rule (R8F42-AC01, R8F45-AC03/05).
- **F41-B disposable candidate checks:** docs/Python-absent build and planted read (R8F42-AC02), mutation map and
  performance rows consuming F24/F27 (R8F42-AC04/06).
- **F41-C preliminary qualification (6A):** pop tasks, REAPER v3/Ableton records, starter MIDI rights review
  (R8F41-AC01..06, R8F42-AC05, R8F45-AC04).
- **F41-D final readiness (7):** after F43; drift/lineage reuse, signoffs, owner decision, research protocol handoff
  (R8F45-AC01/02/06, R8F42-AC03).

## 10. Cross-note grouping (F20, F40, F41)

These three are in different phases and should not share one build slot early:
- F20-A/B join the G3 product lane after F14/F19 (studio/orchestration files).
- F40-A/B/C are phase 6; F40-A's fault map can be drafted early from the census as a doc-only task.
- F41-A can start once F03's check classification exists (tooling lane, repo_check files disjoint from F05's
  test_census files); F41-C/D wait for the product slices and F43.
