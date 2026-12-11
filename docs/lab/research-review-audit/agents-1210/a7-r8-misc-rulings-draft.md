# A7 draft: research rulings on Round 8 engineering asks (MG-1054..1057, MG-1059 FR-009, MG-1068, guide paths, OD-R8-15)

Draft for the research lead, 2026-12-10 (about 09:00 EST). Doc-only: I read branch content through `git show` / `git grep` and
ran no binary, build, ctest or token. Branch tips I read: `round8/mg-1054-1058-findings` (6496c6ec3),
`round8/mg-1059-1071-regen`, `round8/mg-1068-1069-recipes`, `round8/integ-next` (it contains the MG-1028..1030 split and the
MG-1083 map). Citations are `branch:path:line`. Item 6 (the two prune lapses) is skipped because it is already ruled ROSTER-only.

---

## 1. MG-1054..1057: the four reversible lead decisions

Sources: commit 5aac4f75f lists decisions 1-3. Commit af0e5d960 holds decision 4. All are on `round8/mg-1054-1058-findings`.

### D1. Hanging note: reported song-wide when there is no unique match

- What was decided: when a dangling note-on matches no closed note (or more than one), it is reported song-wide at the warning tick
  with `smf_track`, and has no track or note id. Sources: `specs/1055-mg-1055-inspector-findings/spec.md:129-135` (FR-001 as
  amended) and `tasks.md:67` (T020). The reason given is that the import splits one SMF track into one composition track per
  channel, and `ImportReport` has no SMF-to-composition map.
- **Research agrees.** The finding stays hard and is never dropped. It is located as far as the import data really allows,
  and the SMF track index gives a person enough to find the note. This is better than guessing a composition track.
- **One fix is needed before the gate.** The edge case at `spec.md:117-118` still says the finding "is located at the track and
  tick from the import report with no note id". That contradicts the amended FR-001, which says song-wide with no track and
  `smf_track`. Align the edge case with FR-001 in the same branch, before the gate. This follows CLAUDE.md: never edit a gated
  feature's specs/ folder after its gate.
- Follow-up (backlog, not blocking): most real files have one channel per SMF track. In that case the mapping is unique, and a
  later import map could locate the track. The decision is reversible as recorded, so log it as a candidate import-map item.
- No research impact. `--findings` is opt-in and new (FR-006/FR-007, `spec.md:149-155`). No RC1 or registered entry calls it.

### D2. A repeated `--findings` exits 2

- What was decided: `src/cli/adherence_cli.cpp:61-63` refuses a second `--findings` (`if (findings) return adherenceUsage();`).
  This follows the spec edge case `spec.md:123`. It overrides T012 (`tasks.md:38`), which said "repeated flag accepted".
- **Research agrees.** The spec outranks a task line. Refusing a duplicated flag is the conservative choice and is easy to
  reverse.
- **The spec's reason is false and should be corrected.** `spec.md:123` says the refusal works "as other repeated options".
  That is not true in this CLI. A repeated `--brief` or `--prompt` is accepted and the last one wins (`adherence_cli.cpp:58-60`,
  `:64-66`: no guard). Either change the wording to "usage error (exit 2)" with no comparison, or open a small follow-up that
  makes `--brief`/`--prompt` refuse repeats too. That follow-up would change the CLI exit codes, so it needs a separate MG id
  and is not part of this feature. Research leans to the wording fix now and the follow-up in backlog.
- The T012 test line should also say "repeated flag refused (exit 2)". Otherwise the analyze step reads the task and the code as
  contradicting each other.

### D3. The form check is combined at the CLI and not duplicated in the inspector

- What was decided: the brief checks (`actualEventFindings`, MG-1054) and `shell::inspectorFindings` are joined in the CLI
  (`adherence_cli.cpp:90-95`, the same pattern in `src/cli/studio_adherence.cpp:76-99`), so there is no second rule. T009
  (`tasks.md:29`) said to wire it inside `src/shell/inspector.cpp`.
- **Research agrees.** One rule with one implementation is the stronger evidence property, and FR-003
  (`spec.md:138-140`) names the MG-1054 rule. Without a brief, only the inspector checks run (`spec.md:122`, FR-007). That
  matches "no brief-based finding is invented".
- Note for the record: with this design, the inspector description (FR-005, `spec.md:145-147`) has no
  `form.required_role_missing` finding unless a brief is supplied through the CLI route. That is consistent with the spec, but
  T009's text should be reworded to "reused at the CLI".

### D4. MG-1056 repetition share follows FR-003b, not research.md

- The two definitions differ. FR-003b (`specs/1056-mg-1056-hook-checks-actual-notes/spec.md:118-122`) is "share of interval pairs
  that occur more than once, among all interval pairs". The R4 wording in research.md (`research.md:19-21`) is "cells equal to an
  earlier cell / all cells". The code follows FR-003b (`src/analysis/hook_checks.cpp:191-196`: every member of a repeated pair
  counts). Example: the interval list [2,2,2] gives pairs (2,2),(2,2). FR-003b gives 2/2 = 1.0, and research.md gives 1/2 = 0.5.
- **Research agrees with FR-003b.** The spec is the normative artifact. FR-003b is symmetric (it does not depend on order) and
  matches the finding's own label "share of interval pairs that occur more than once"
  (`hook_checks.cpp:200`). The measure is advisory, has no threshold and feeds no registered analysis, so the choice changes no
  result.
- Action: add a wording note (`mg_ledger wording`) or an `amendments/NNN.md` saying research.md R4 is superseded by FR-003b, and
  add one hand fixture that tells the two readings apart, for example [2,2,2] → 1.0. Then a later "fix" toward research.md
  would fail a test instead of passing silently.

---

## 2. Stored-strategy refusal for `pipeline`/`import` tracks (MG-1059 FR-009, not MG-1061)

The FR-009 in the ask is MG-1059's (`round8/integ-next:specs/1059-mg-1059-scoped-regeneration-locks-crossing-notes/spec.md:210-214`).
MG-1061's spec has no FR-009 (its last FR is FR-008, `specs/1061-.../spec.md:158`). Please correct the reference.

What changed:
- On main, `src/generators/edit.cpp:144` silently replaced any recorded engine the registry did not know with the role default.
- On the branch, `resolveStoredStrategy` (`round8/mg-1059-1071-regen:src/generators/edit.cpp:161-176`) refuses with
  `regen.unknown_stored_strategy` whenever `t.engine` is non-empty and not registered.
- Two sentinels are not engine ids at all: `"pipeline"` (`round8/integ-next:src/generators/pipeline.cpp:699`) and `"import"`
  (`src/midi/smf.cpp:719`). The product already treats them as non-engines elsewhere:
  - `src/export/package.cpp:565` exempts `"import"`
  - `src/orchestration/full_song_workflow.cpp:301` skips `"pipeline"`
- So every imported MIDI track, and every track made by the `pipeline` command, now refuses regeneration unless a strategy is
  named.

Who is affected:
- The two callers that pass no strategy both now fail on these songs:
  - GUI "Regenerate selection" (`src/gui/mainwindow.cpp:1688-1704`: `spec.strategy` is never set)
  - the native variant generator (`src/orchestration/variants/variant_jobs.cpp:330-348`)
- Commit 856ef4762 already had to add "explicit strategies for imported tracks in the motif import check". That is an internal
  caller hitting exactly this case.
- The refusal text says the build "does not know" engine `'import'`. That is wrong for a provenance marker.

Experiment reproducibility:
- No RC1 or registered entry calls `regenerateRegion`. `scripts/experiments` on main has no regeneration call, and E17's
  "variants" (`scripts/experiments/e17/analysis.py:61-68`) realise variant plans, not region regeneration.
- The paid and MIDI lanes use the frozen bin-root binaries.
- So neither option changes an RC1 result.
- For Round 8 and the $400 study, what matters is that every regeneration records which strategy actually ran. FR-009 already
  requires one shared named function, and the report carries the origin (`ResolvedStrategy::text()`,
  `edit.cpp:152-159`).

**Recommendation: allow the role default for these two sentinels only, and keep the refusal for every other unknown id.**
- In `resolveStoredStrategy`, treat a closed list `{"import", "pipeline"}` like "no recorded engine".
- Report the origin as, for example, "role default (track origin: import)" so the substitution is announced and recorded, not
  silent.
- Keep `regen.unknown_stored_strategy` for real engine ids that are retired or unknown. This is the case FR-009 and SC-005
  (`spec.md:254`) were written for, and the test in `tests/unit/test_edit.cpp:128-139` uses `"retired_engine"`, which stays
  refused.
- Reasons:
  1. It keeps FR-010's promise that existing callers keep working (`spec.md:215-219`) for the most common user path, which is
     editing an imported file.
  2. It satisfies the no-silent-substitution rule, because the origin is in the report and in the undo label.
  3. Main's behaviour for these tracks was already the role default, so this keeps byte-identity with main for them.
- The role-default table (`edit.cpp:174`) should be named in the spec next to the sentinel list, so a change to it is a
  visible spec change.
- For experiments (MG-1062 kit, MG-1072 variants), research asks that kit operations always pass an explicit strategy and
  record it in the manifest, whatever this ruling says. A study must not depend on default resolution.

If engineering prefers to keep the refusal, research accepts it only with all of the following:
- (a) The message for the two sentinels says the track has no recorded engine (imported or pipeline-made) and asks the person
  to choose one. It must not say "this build does not know".
- (b) GUI regenerate and the variant generator offer a strategy choice before running.
- (c) The spec records this as a deliberate behaviour change from main for imported and pipeline songs. FR-010 currently
  promises byte-identity only for "a known engine".

---

## 3. MG-1068 built-in recipes changed by the role_pairing check (FYI)

Facts:
- The recipe catalog is new in Round 8. `src/generators/recipes.cpp` does not exist on main (`git cat-file` fails). It was
  created in d6b28d3ff.
- The three changes in ed4b07cce are to MG-1068's own new table:
  - `rock_first_sketch` guitar: `comp_ostinato` → `ii_guitar_voicing`
  - `lofi_first_sketch` bass: `gv_laid_back_bass` → `bass_root_fifth`
  - `rnb_first_sketch`: role `Strings` → `Pad` (range 55-84 → 55-72)
- The genre presets they were copied from are unchanged on every Round 8 branch I checked (`git diff main...{recipes, integ,
  integ-next} -- src/generators/genre_profiles.cpp` is empty). Their pairings are on `main:src/generators/genre_profiles.cpp`:
  - rock: `comp_ostinato` on Guitar, line 362
  - lofi_hiphop: `gv_laid_back_bass`, line 370
  - rnb: Strings `pad_voice_led`, line 380

Ruling:
- **No RC1 or registered experiment could have used these recipes.** They are absent from the frozen build, and no file under
  `scripts/experiments` or `docs/lab/round6/experiments-r6.md` names a recipe.
- The presets that RC1 runs may have used are unchanged, so no output differs by build because of MG-1068.
- **No RC1 disclosure is needed.**

Two notes for engineering, not blocking:
- The recipe descriptions still say "over the rock/lo-fi hip-hop/R&B preset's engines"
  (`round8/mg-1068-1069-recipes:src/generators/recipes.cpp:86`, `:93`, `:100`). The lo-fi text also still promises "a laid-back
  bass", but the bass is now `bass_root_fifth`. After the change, the recipes no longer use the preset's engines for one role
  each. T021 fixed FR-003's
  wording in the spec, and the product text should match it: for example "based on the X preset; one role differs to pass the
  role pairing check".
- The same role_pairing check would reject three shipped genre presets (rock, lofi_hiphop, rnb). That is not a defect in the
  output, because the presets run. It is a consistency gap between the registry's role lists and the presets. Engineering
  should log it as a follow-up and not "fix" the presets silently, because changing the preset engines would change generated
  output and needs a new MG id with regenerated goldens. If the $400 study uses recipes or presets, its protocol must name the
  build, and research will record "recipe ≠ preset" there.

---

## 4. Guide paths blocked by MG-1029/1030

From `round8/integ-next:specs/1029-mg-1029-product-target-split-moves-analysis/evidence/blockers.tsv:3-6`, `consumers.tsv:23-24`,
`data-model.md:11-13`, and `specs/1030-.../evidence/blockers.tsv:4-` plus `data-model.md:10-21`.

The checked guides list paths of files that the move map wanted to move. The files were left in place because the guide-facts
CTests (`docs.guide_ai_composer`, `docs.guide_privacy_security`) would fail. The exact replacement paths, taken from the move
map's target folders, are:

| Guide cell (research/paper HEAD) | Current path | Replacement | Move-map folder |
|---|---|---|---|
| `docs/lab/reference/guides/ai-composer.md:321` | `src/ai/budget.cpp` | `src/ai/keys/budget.cpp` | ai/keys (1029 data-model.md:13) |
| `docs/lab/reference/guides/privacy-security.md:221` | `src/ai/online_offer.cpp` | `src/ai/provider/online_offer.cpp` | ai/provider (:11) |
| `privacy-security.md:222` | `src/ai/online_offer.cpp` | `src/ai/provider/online_offer.cpp` | ai/provider |
| `privacy-security.md:225` | `src/ai/privacy.cpp` | `src/ai/consent/privacy.cpp` | ai/consent (:12) |
| `privacy-security.md:226` | `src/ai/privacy.cpp` | `src/ai/consent/privacy.cpp` | ai/consent |
| `privacy-security.md:232` | `src/ai/response_isolation.cpp` | `src/ai/provider/response_isolation.cpp` | ai/provider |
| `privacy-security.md:233` | `src/ai/response_isolation.cpp` | `src/ai/provider/response_isolation.cpp` | ai/provider |
| `ai-composer.md:305` | `src/orchestration/role.cpp` | `src/orchestration/roles/role.cpp` | orchestration/roles (1030 data-model.md:17; blockers.tsv:4) |
| `ai-composer.md:307` | `src/orchestration/role.cpp` | `src/orchestration/roles/role.cpp` | orchestration/roles |
| `ai-composer.md:317` | `src/orchestration/task_dag.cpp` | `src/orchestration/tasks/task_dag.cpp` | orchestration/tasks (1030 data-model.md:16; blockers.tsv:5) |
| `ai-composer.md:318` | `src/orchestration/task_dag.cpp` | `src/orchestration/tasks/task_dag.cpp` | orchestration/tasks |
| `docs/lab/reference/metrics/ranking.md:89` | `src/mcp/evolution_tools.cpp` | `src/mcp/tools/evolution_tools.cpp` | mcp/tools (already moved: R099 on integ-next) |

Notes:
- The ask's `ranking.md` path is `docs/lab/reference/metrics/ranking.md`, not under `guides/`.
- ranking.md:89 is the only cited path that is already stale on `round8/integ-next`. No CTest reads ranking.md, which is why it
  did not block the move. Fix it in the same change.
- I checked every `src|include|tests|tools/*.cpp|h|cmake|json` path in the three files against `round8/integ-next` and
  `round8/mg-1033-1035-testlayout`. All the others still exist.
- Headers under `include/midigenesis/` do not move (1029 FR-005), so the `include/...` cells stay as they are.

Order:
- The guide edit and the file move must land in **one commit**. The guide-facts test checks that the named file contains the
  symbol, so the guide cannot go first and the move cannot go first.
- Research recommends that engineering makes this path-only edit to the research-owned guides inside its move change,
  with these 12 cells exactly as above and no other edits. Research records the permission in its own ruling.

Cohesion remark (not blocking):
- `budget.cpp` in `ai/keys` is a weak fit. Budget reservation is not key handling, and `budget_profile.cpp` stays flat in
  `src/ai/` (integ-next `src/ai/` listing).
- If engineering moves `budget.cpp` with `budget_profile.cpp` into `src/ai/budget/` instead, the replacement for
  ai-composer.md:321 becomes `src/ai/budget/budget.cpp`. Research accepts either. The guide must match whatever the move map
  finally says.

**parity-map.json: yes, update it so that cli/studio can move.**
- `docs/lab/reference/cli/parity-map.json` is hand-edited reference data. It holds 44 distinct `src/cli/studio_*.cpp` hop files
  (1030 `blockers.tsv`, 45 rows with the header comment), and its only consumer is the static scan `governance.r6_cli_parity`
  (`tests/cli/studio/parity/parity_check.cpp:60`).
- It is not pinned by sha256 in any frozen record. It is not in `tools/ledger/repath.cpp`'s registration paths or in a
  citation-integrity pin, and the files citing it are plan and ledger prose only.
- RC1 reproduction (XC-17, Track A) builds the pinned commit 3190b5597, so a path change on main cannot affect it.
- Do it as path-only edits (`src/cli/studio_X.cpp` → `src/cli/studio/studio_X.cpp`) in the same commit as the move. Then
  regenerate `parity-report.md` with the documented command (`cmake/regen_generated.cmake:11`, `r6_cli_parity_check map <root>
  --write`).
- No call token, seam classification or exemption may change in that commit. A reviewer should see a pure path diff.

---

## 5. OD-R8-15: audit disposition rows for the 34 historical-parity files

Sources:
- The list is the 34 `historical-parity` rows of `round8/integ-next:tests/governance/r8/family_d.tsv` (lines 10-98, quoted
  below). The open item is in `specs/1083-mg-1083-family-d-python-tests-converted/quickstart.md:13`, and the route is
  `extended-after-audit` (`spec.md:32-33`).
- The rule is `docs/lab/engineering/rounds/round8/round8-master-plan.md:238`. It says to move one-time Python-vs-C++ parity
  to affected qualification, to keep independent hand goldens and real semantic/error/negative cases in the native gate, to
  require full parity before old-oracle deletion, and to audit each mixed suite with no blanket label.
- OD-R8-15 (`:35`) also says: "Unknown/mixed retains current membership."

Finding that applies to all 34 rows:
- **Every file is mixed, so none of them is pure "retire".** Each docstring (line 1-4 of each file) runs the old-vs-native
  comparison (MG_R7_ORACLE) and also planted P/S cases, and 18 files also back a `_failing_verdict` negative test.
- The planted cases compare the native side against the old oracle's answers. Before MG-1084 deletes the oracle export, the
  P/S expectations must be frozen as reviewed hand or golden values. Otherwise the native gate loses its expected values.

Disposition vocabulary:
- **migrate** = split the file. The P/S planted cases and the `_failing_verdict` negative go to the native gate (C++ or
  `cmake -P` with frozen, hand-reviewed expectations). The old-vs-native comparison goes to `tier_extended` and retires with
  the old side under MG-1084.
- **keep** = current membership stays unchanged, and so does the old oracle, until the stated condition holds. After that the
  row becomes migrate.
- **retire** = remove with no successor. No row qualifies.
- Until a migrate split lands, current membership stays (OD-R8-15).

Status inputs used for "keep":
- The quiet window entries are E06, E29, E41, E46 and E49 (x06-research-closeout-checklist.md XC-38). The window is set for
  Sunday by the 2026-12-09 22:48 EST standing GO (322862a25).
- E15 attempt 4 runs in the quiet window, and E32 is `not_run analysis_error` (research rulings 1f7e42698, 2026-12-10 08:24
  EST).
- E43 and E63 are `not_run holdout_sealed` (CLAUDE.md freeze section).

| # | family_d.tsv line | File | Tests | Disposition | Reason |
|---|---|---|---|---|---|
| 1 | 10 | `tests/evidence/entries/m4/equiv_m4.py` | r7_equiv_e42/e47/e48/e49/e51 (+ failing_verdict each) | **keep**, then migrate | Contains E49, a quiet-window entry with its run not yet recorded. Migrate after the E49 record and research's T6 verdict. At migrate, keep E42 pair fields and the E51 independent-oracle boundary in the native gate (master plan :238). |
| 2 | 14 | `tests/r6/e01/test_e01_entry.py` | r7_equiv_e01 | migrate | Describe census and planted P cases plus the T031 raise parity go native. The old/new comparison goes extended. The fp-fast-probe arm check stays native. |
| 3 | 15 | `tests/r6/e02/test_e02_entry.py` | r7_equiv_e02 | migrate | The S dev songs and P sidecars carry real assertions, so freeze them as goldens. The comparison goes extended. |
| 4 | 16 | `tests/r6/e03/test_e03_entry.py` | r7_equiv_e03 | migrate | The P cases go native. The dev/synthetic plan comparison goes extended. |
| 5 | 19 | `tests/r6/e04/test_e04_entry.py` | r7_equiv_e04 | migrate | Every simulated-studio case of the old test (noisy songs, found/not-found) goes native with frozen expectations. The comparison goes extended. |
| 6 | 20 | `tests/r6/e07/test_e07_entry.py` | r7_equiv_e07 | migrate | The T030 reader parity on planted malformed SMFs is a semantic/error case, so it goes native. The comparison goes extended. |
| 7 | 22 | `tests/r6/e13/test_e13_entry.py` | r7_equiv_e13 (+fv) | migrate | The synthetic recorded corpus cases (MG-286/375/642 schemas) and the failing verdict go native. The comparison goes extended. |
| 8 | 24 | `tests/r6/e14/test_e14_entry.py` | r7_equiv_e14 (+fv) | migrate | The grid, failed form check and planted cases plus the failing verdict go native. The comparison goes extended. |
| 9 | 27 | `tests/r6/e15/test_e15_entry.py` | r7_equiv_e15 (+fv) | **keep**, then migrate | E15 attempt 4 is pending in the quiet window. Egress is "not disposable" (master plan :238), so at migrate every canary, endpoint and mock category of the Sim maps one by one to a native case. The family is not removed as a block. |
| 10 | 29 | `tests/r6/e17/test_e17_entry.py` | r7_equiv_e17 | migrate | Keep the E17 recorded call/program assertion native (master plan :238). The other scenarios get frozen expectations. The comparison goes extended. |
| 11 | 31 | `tests/r6/e26/test_e26_entry.py` | r7_equiv_e26 (+fv) | **keep**, then migrate | E26 is the bundle reproduction census, and the evidence release is assembled at X06 closeout. Keep it until X06, then migrate: the planted run folders and the failing verdict go native, and the comparison goes extended. |
| 12 | 33 | `tests/r6/e29/test_e29_entry.py` | r7_equiv_e29 | **keep**, then migrate | Quiet-window entry with its run not yet recorded. Migrate after the record and the T6 verdict. |
| 13 | 35 | `tests/r6/e31/test_e31_entry.py` | r7_equiv_e31 | migrate | The A>B, =, <B and no-`auto album` cases go native. The comparison goes extended. |
| 14 | 37 | `tests/r6/e32/test_e32_entry.py` | r7_equiv_e32 (+fv) | **keep**, then migrate | E32 is `not_run analysis_error`, and the old oracle may be needed to locate the error. Keep it until the error has a recorded disposition, then migrate: the route refusals, support and fold-isolation cases go native. |
| 15 | 40 | `tests/r6/e34/test_e34_entry.py` | r7_equiv_e34 (+fv) | migrate | by_construction planted corpus. The M8 harness cases and the failing verdict go native. The comparison goes extended. |
| 16 | 42 | `tests/r6/e35/test_e35_entry.py` | r7_equiv_e35 (+fv) | migrate | Same as E34. |
| 17 | 44 | `tests/r6/e36/test_e36_entry.py` | r7_equiv_e36 (+fv) | migrate | Same as E34. Few negative lines (2), so check that the failing verdict still kills a planted mutant after the move. |
| 18 | 46 | `tests/r6/e39/test_e39_entry.py` | r7_equiv_e39 | migrate | The planted roots (controls, claim-reason) go native. Uses E32's oracle (MG_R7_ORACLE_E32), so do not delete that oracle before row 14 is resolved. |
| 19 | 48 | `tests/r6/e41/test_e41_entry.py` | r7_equiv_e41 (+fv) | **keep**, then migrate | Quiet-window entry with its run not yet recorded. |
| 20 | 51 | `tests/r6/e43/test_e43_entry.py` | r7_equiv_e43 | **keep** (no tier move) | `not_run holdout_sealed`. The entry has never run on real data. The preregistered analysis was the Python one, and this parity test is the only cross-check that the native analysis matches it. Keep the parity and the old oracle until E43's run of record exists and parity has been rerun at that commit. The E43 recorded call/program assertion stays native (master plan :238). The test uses only the synthetic stand-in. |
| 21 | 52 | `tests/r6/e44/test_e44_entry.py` | r7_equiv_e44 | migrate | The gate, support, crash, catalog and missing-key P cases go native. The comparison on three dev songs goes extended. |
| 22 | 54 | `tests/r6/e46/test_e46_entry.py` | r7_equiv_e46 (+fv) | **keep**, then migrate | Quiet-window timing entry with its run not yet recorded. |
| 23 | 59 | `tests/r6/e50/test_e50_entry.py` | r7_equiv_e50 | migrate | The support, varying-code-means, null and contrary cases go native. The comparison goes extended. |
| 24 | 62 | `tests/r6/e52/test_e52_entry.py` | r7_equiv_e52 | migrate | Keep the E52 independent-oracle boundary native (master plan :238). The comparison goes extended. |
| 25 | 64 | `tests/r6/e56/test_e56_entry.py` | r7_equiv_e56 | migrate | Reanalysis of recorded data. The synthetic 30-prompt MG-286 corpus cases go native. The comparison goes extended. |
| 26 | 66 | `tests/r6/e57/test_e57_entry.py` | r7_equiv_e57 | migrate | Same as E56. |
| 27 | 68 | `tests/r6/e58/test_e58_entry.py` | r7_equiv_e58 | migrate | Same as E56 (synthetic three-prompt corpus). |
| 28 | 69 | `tests/r6/e59/test_e59_entry.py` | r7_equiv_e59 | migrate | The S dev songs with seeds 11/12 get frozen goldens. The comparison goes extended. |
| 29 | 71 | `tests/r6/e60/test_e60_entry.py` | r7_equiv_e60 (+fv) | migrate | by_construction refusal property. The simulated-host cases (stale edit, refused edit) and the failing verdict go native. |
| 30 | 73 | `tests/r6/e63/test_e63_entry.py` | r7_equiv_e63 | **keep** (no tier move) | `not_run holdout_sealed`. Same reason as E43. Its "no verified unseal record" case is a security-relevant refusal and must stay native in any later split. |
| 31 | 74 | `tests/r6/e64/test_e64_entry.py` | r7_equiv_e64 | migrate | The perturbation and writer-step P cases go native. The comparison goes extended. |
| 32 | 76 | `tests/r6/e65/test_e65_entry.py` | r7_equiv_e65 (+fv) | migrate | M8 harness cases and the failing verdict go native. The comparison goes extended. |
| 33 | 97 | `tests/r6/r7/equiv_e06.py` | r7_equiv_e06 (+fv) | **keep**, then migrate | E06 is a quiet-window entry with its run not yet recorded. |
| 34 | 98 | `tests/r6/r7/equiv_m6.py` | r7_equiv_e05/e08/e09/e10/e11 (+fv each) | migrate | Keep E08's real kill/restart and no-duplicate-send native (master plan :238). The other planted cases get frozen expectations. The comparison goes extended. |

Counts: **24 migrate**, **8 keep-then-migrate** (rows 1, 9, 11, 12, 14, 19, 22, 33), **2 keep with no tier move** (rows 20 and
30: E43 and E63), **0 retire**. Total 34.

Preconditions for MG-1084 (deleting the old side), which research asks to be written into the audit rows:
1. For each migrate row, the frozen P/S expectations are reviewed by hand. They are not copied blindly from the oracle's output.
2. No oracle export is deleted while a keep row still depends on it. The m4 oracle covers E49. The E32 oracle is also used by
   E39 (row 18).
3. E43 and E63 parity is rerun at the commit of their run of record before their oracle is retired.

---

## Summary

| Item | Research ruling |
|---|---|
| 1 D1 hanging note song-wide | Agree. Fix the edge case at 1055 `spec.md:117-118`, which contradicts the amended FR-001. Log an import map in backlog. |
| 1 D2 repeated `--findings` exit 2 | Agree. The spec's "as other repeated options" is false (`--brief`/`--prompt` repeat, last wins): fix the wording now and put a refusal for those in backlog under a new id. Update the T012 text. |
| 1 D3 form check combined at CLI | Agree (one rule). Reword T009. |
| 1 D4 FR-003b over research.md | Agree. Add a wording note and a [2,2,2]→1.0 fixture that tells the two readings apart. |
| 2 MG-1059 FR-009 (the ask said MG-1061) | Prefer allowing the role default for the `import`/`pipeline` sentinels only, announced in the report, and keep the refusal for real unknown engines. Otherwise GUI regenerate and native variants break on every imported or pipeline song. No RC1 impact. Kits must always pass explicit strategies. |
| 3 MG-1068 recipes | Recipes are new in Round 8 and the presets are unchanged, so no RC1 or registered output differs and no disclosure is needed. Update the recipe description text. Log the preset/role-list gap as a follow-up. |
| 4 Guide paths | 12 exact replacements: ai-composer.md:305, 307, 317, 318, 321; privacy-security.md:221, 222, 225, 226, 232, 233; ranking.md:89, which is already stale on integ-next. Land them in the same commit as the move. Update parity-map.json as a pure path diff and regenerate parity-report.md. |
| 5 OD-R8-15 | All 34 files are mixed, and none is retired. 24 migrate (native P/S and negatives, parity to extended), 8 keep until their pending RC1 records (quiet window, E15, E26 to X06, E32 error), and E43/E63 keep their parity until their runs of record. |
