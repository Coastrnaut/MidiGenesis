# Lab consolidation map: research-owned docs/lab outside the paper folder

Research, 2026-12-09 (EST). Plan only. This map moves, merges and deletes nothing. It extends section 6 of
[rev06-16-internal-paper-plan.md](rev06-16-internal-paper-plan.md), which mapped `docs/lab/paper/`,
`research-review.md`, 32 files of this folder and 14 top-level notes. It does not redo that map. It covers every other
tracked path under `docs/lab` except `docs/lab/engineering/**`.

Inventory: `git ls-files docs/lab` on `research/paper` at 026197f34. 939 tracked files outside `docs/lab/engineering`:
556 in `paper/` (the REV-06/16 plan), 383 elsewhere (this map; 46 of them were already in the REV-06/16 plan).
`docs/lab/pdf` is a gitignored junction to the private MG-doc clone. It is outside every count here. Its files were
not listed or opened.

## 1. Rules used

**Target set.** The 11 files of REV-06/16 section 6.1: `paper/README.md`, `paper/manuscript.md`,
`paper/technical-report.md`, `paper/assertionoutline.md`, `paper/experiments.md`, `paper/deviations.md`,
`paper/sources.md`, `paper/reviews.md`, `paper/candidate-studies.md`, `paper/findings-backlog.md`, and
`docs/lab/songwriter-guide.md`.

**Actions.**
- **keep**: stays in place.
- **merge into X**: the useful content moves into X; then the file is deleted.
- **delete**: removed; history stays in git.
- **hand off**: not research content in practice (product reference, role prompts, test data). It leaves the research
  set and goes to the Round 8 documentation volumes or to `tests/`. Engineering or the PM decides the details.
- **untouchable until the owner decides**: a registration or frozen file. Never merged or deleted on this map.

**Readers.** A reader is any hit of `git grep -l -F <path>` in `tests/`, `tools/`, `scripts/`, `src/`, `cmake/`,
`CMakeLists.txt` or `.github/`. Any reader means **"delete after readers move (Round 8)"**. Some readers only name the
path in a comment or a provenance string; they still have to be repointed. Citations in `docs/lab/engineering/` are
listed as "eng cites" (a count of engineering files). They are links, not readers, with one exception: CTest
`governance` check `round5_research` (`tools/repo_check/checks/round5_research.cpp`) fails if a path cited in
`docs/lab/engineering/rounds/round5/research/song-craft-register.md` does not exist. That register cites 20 research
paths (marked **[SCR]** below).

**Data files under docs/.** Round 8 master plan section 7 counts every tracked file under `docs/` (Markdown, JSON,
scripts, MIDI, MGL) against the 39-file cap. So data with code readers cannot stay. Engineering moves the bytes into
`tests/` (unchanged, hash-checked), then the docs copy is deleted.

**Registration list.** `tools/ledger/repath.cpp` builds the list from 6 fixed paths plus every tracked `*frozen.json`
and the tracked paths it names. At 026197f34 this resolves to 16 paths, not the 23 recorded on 2026-12-07. Only one of
them is in this map's scope: `docs/lab/round6/experiments-r6.md`. The others are in `paper/` (REV-06/16 plan),
`scripts/experiments/`, `tests/` or `docs/lab/engineering/`.

## 2. Map by folder

### 2.1 `round6/` (56 files)

| Path | Action | Reason | Readers |
|---|---|---|---|
| `experiments-r6.md` | **untouchable until the owner decides** | the Round 6 registration (42 entries); fixed entry of the `repath.cpp` list; hashed by `scripts/experiments/frozen.json` | about 50 code readers (`tools/evidence/*`, `tools/ledger/round.cpp`, `tools/repo_check/checks/holdout_sealed.cpp`, `tests/evidence/*`, `tests/r6/*`, `scripts/experiments/freeze.py`); 16 eng cites; CLAUDE.md header |
| `e17-transition-variants/` (27: README, `.gitattributes`, `main-01..24.mgl`, `manifest.sha256`) | **untouchable until the owner decides**; then delete after readers move (Round 8) | plans of the owner-approved E17 exploratory secondary, named in `paper/v2/deviation-log.md` (2026-12-06 E17 row) | `tools/evidence/entries/e17.cpp` (reads the folder), `tests/r6/e17/test_e17.py` |
| `experiments-path-map.md` | merge into `experiments.md` (old-to-new path table, short); delete after readers move (Round 8) | RP-182 path history; `experiments-r6.md` line 8 names it | `tests/governance/r7/no_duplicate_checks/moved.txt`; 13 eng cites |
| `inventory.md` | merge into `findings-backlog.md` (open gaps only); delete after readers move (Round 8) | RP-158 claims vs code at f008bc68; historical | `tools/evidence/claims.h`, `tools/evidence/reproduce.cpp`, `tests/r6/paper/claims/claims_common.py`, `tests/r6/pipeline/reproduce/*`, `tests/r6/release/release.cpp`, `tests/r6/hb/hb_claims_root.cpp`, MG-649 record fixture; 4 eng cites |
| `paper-code-mismatches.md` | merge into `findings-backlog.md` | paper-side fix list; most items landed | none in code; named in the CLAUDE.md research section (research edits its own section) |
| `power-recheck.md` | merge into `technical-report.md` (power notes per entry) | RP-175 recheck | none |
| `prompts.md` (17,798 lines) | delete after readers move (Round 8) | RP-161 Spec Kit prompts; work done; text lives in specs/ | `tools/ledger/round.cpp`, `tools/evidence/experiments.h`, `tools/repo_check/checks/round6_migration.cpp`, `tools/repo_check/checks/holdout_sealed.cpp`, `tests/evidence/registry/*`, `tests/cli/studio/catalog/catalog_check.cpp`, `tests/ledger_cpp/round_diff.cmake`, MG-649 record fixture; 9 eng cites; CLAUDE.md header; ledger notes (262 mentions); `v2/decision-rules.md` line 9 names it |
| `round6-plan.md` | delete after readers move (Round 8) | RP-159 plan; engineering keeps its own copy under `engineering/rounds/round6/` | `tools/ledger/round.cpp`, `tools/ledger/commands.cpp`, `tools/ledger/round_amend6.cpp`, `tools/repo_check/checks/round6_migration.cpp`; 11 eng cites |
| `ledger-proposal.json` | delete after readers move (Round 8) | RP-160 proposal data | `tools/ledger/round.cpp`, `tools/repo_check/checks/round6_migration.cpp`, `tests/ledger_cpp/round_diff.cmake`; 4 eng cites |
| `ledger.json` | delete | research work items of the Round 6 planning session; replaced by the closeout record in `paper/README.md` | none |
| `tools/*.py` (6) and `tools/blocks/*.py` (14) | delete after readers move (Round 8) | generators of `experiments-r6.md`, `prompts.md` and the plan; the frozen output keeps its bytes | MG-649 record fixture lists the folder names; `experiments-r6.md` line 3 names `r6_experiments.py`; 1 eng cite each |

### 2.2 `round7/` (10 files)

| Path | Action | Reason | Readers |
|---|---|---|---|
| `baseline-readiness-note.md` | merge into `reviews.md` | readiness note that replaced certificate B | none |
| `certificate-b-checklist-2026-12-09.md` | merge into `reviews.md` (outcome only) | working list | none |
| `equivalence-review-2026-12-08.md` | merge into `reviews.md`; delete | MG-962 equivalence check; its section 6 holds the owner approvals cited by `paper/deviations.md` line 210 and `v2/deviation-log.md` line 107 with commit 7528259ff, so the citation stays resolvable by SHA | 1 eng cite |
| `inventory-review.md`, `plan-v3-review.md` | merge into `reviews.md` | Round 7 reviews, done | 1 and 3 eng cites; ledger notes |
| `python-simplification-input.md` | merge into `findings-backlog.md` | input to Round 7, done | 1 eng cite |
| `residual-python-baseline.md` | delete after readers move (Round 8) | test baseline, not prose | `tests/r6/runner/residual_python.cmake` (CTest `governance.r7_residual_python` reads it), `tests/r6/e15/residual_e15.py`, `tests/r6/r7/residual_template.py`; 3 eng cites |
| `run-readiness-matrix-2026-12-08.md` | merge into `experiments.md` (per-entry status) | run inventory input | none |
| `study-draft.md` | merge into `candidate-studies.md` | Round 7 study sketches | none |
| `x38-verification-2026-12-08.md` | merge into `experiments.md` (provenance of deviation items 23-25) | X38 regenerated-corpus check | none |

### 2.3 `round8/` (2 files)

| Path | Action | Reason | Readers |
|---|---|---|---|
| `oracle-independence.md` | merge into `technical-report.md` (verification rules R1-R7) after the Round 8 oracle work | Round 8 master plan keeps R1-R7 | 2 eng cites (master plan) |
| `inventory-review.md` | merge into `reviews.md` | review of the Round 8 inventory draft | 2 eng cites |

### 2.4 `songs/` (19), `songs2/` (20), `ep-pilot/` (11)

| Path | Action | Reason | Readers |
|---|---|---|---|
| `songs/TRIAL.md` [SCR] | merge into `songwriter-guide.md` (measured H vs E notes) | song trial 1 | 2 eng cites |
| `songs2/NOTES.md` [SCR] | merge into `songwriter-guide.md` | song trial 2 | none in code |
| `ep-pilot/BIBLE.md` | merge into `songwriter-guide.md` (worked album-bible example) | pilot P0 bible | `tests/fixtures/album/album.json` (provenance string) |
| `ep-pilot/REPORT.md` [SCR] | merge into `songwriter-guide.md` | pilot P0 findings | `tests/fixtures/mgl/lint/README.md`, `tests/fixtures/mgl/lint/p0/r0_01_ignition.mgl` |
| `songs/*.mgl` (8), `songs2/*.mgl` (8), `ep-pilot/*.mgl` (4) | delete after readers move (Round 8); engineering moves them to `tests/fixtures/` unchanged | X1 census inputs | `tests/cmake/x1_census.cmake` (reads the three folders), `tests/fixtures/x1_census/hashes_v1.tsv`, `hashes_v2.tsv`; `songs2` also `tests/fixtures/mgl/lint/README.md` |
| `songs/midi/*.mid` (8), `songs2/midi/*.mid` (8), `ep-pilot/midi/*.mid` (4) | delete | committed outputs; the census regenerates its own | none |
| `songs/fit.py` [SCR] | delete after readers move (Round 8) | metric prototype, ported to C++ | provenance strings in `src/analysis/metric_registry.cpp`, `src/analysis/metric_song.cpp`, `src/cli/main.cpp`, `src/mgl/theme_follow.cpp`; `tests/oracles/stats/songfit.cpp`, `tests/core_standalone/chord_aware_engines_check.cpp`, `tests/core_standalone/mgl_theme_follow_check.cpp`, `tests/fixtures/round5/mg620/README.md`; 11 eng cites |
| `songs2/melody.py` [SCR] | delete after readers move (Round 8) | prototype | comment in `tests/unit/test_analysis.cpp`; 5 eng cites |
| `songs2/collide.py` [SCR], `songs/build.py`, `songs2/build.py`, `ep-pilot/build.py` [SCR] | delete (the [SCR] ones after the register is repointed) | one-off build scripts | none in code |

### 2.5 `p1/` (3), `params/` (4), `mg621-sentence/` (5), `cookbook/` (3)

| Path | Action | Reason | Readers |
|---|---|---|---|
| `p1/RESULTS.md` [SCR] | merge into `experiments.md` (pilot P1a: spend, counts, refusal classes); delete after readers move (Round 8) | paid pilot record | `scripts/experiments/corpus.py` (`P1_FILE`), `src/cli/studio_corpus.cpp` (default input), `tests/evidence/entries/m9/real/help.json` (recorded help text), `tests/fixtures/mgl/lint/README.md`; 6 eng cites |
| `p1/PLAN.md` | merge into `experiments.md` | cap and protocol of P1a | none |
| `p1/extract.py` | delete | one-off | none |
| `params/REPORT.md` [SCR] | merge into `songwriter-guide.md` (lead-engine parameter notes) | offline sweep | comment in `tests/core_standalone/chord_aware_engines_check.cpp`; 1 eng cite |
| `params/*.py` (3) | delete | one-off | none |
| `mg621-sentence/README.md` | merge into `findings-backlog.md` | MG-621 proposal and outcome | 1 eng cite |
| `mg621-sentence/*.py` (2), `*.json` (2) | delete | prototype and its data | none |
| `cookbook/*.py` (3) | delete after readers move (Round 8) | sweep behind `engine-cookbook.md` | comment in `tests/support/melody_guard_sweep.h` (`sweep.py`) |

### 2.6 `prompt-kit/` (9 files)

| Path | Action | Reason | Readers |
|---|---|---|---|
| `01`..`07` stage prompts (7) | merge into `songwriter-guide.md` (one short section per stage); delete after readers move (Round 8) | `src/orchestration/prompt_kit.cpp` is now the authoritative text | `src/orchestration/prompt_kit.cpp` (source notes), `tests/core_standalone/prompt_kit_check.cpp` (04), `tests/tools/real_validation.cpp` (03), `tests/fixtures/judge/fixed-set.json` (07); 07 is [SCR] |
| `README.md` [SCR], `test-protocol.md` [SCR] | merge into `songwriter-guide.md` | kit overview and P1/P2 test rules | none in code |

### 2.7 `eng-support/` (45 files)

All of it is research work done for engineering (RP-166..178, RP-183). The findings and their dispositions go to
`findings-backlog.md`. Nothing needs to stay.

| Path | Action | Reason | Readers |
|---|---|---|---|
| `bug-audit/` (11: BRIEF, area-1..8, summary, verification) | merge into `findings-backlog.md` (findings with dispositions); delete after readers move (Round 8) | RP-178 audit, fixed in MG-828..835 | `tests/r6/mgl_parity/SOURCES.md` (area-4), `tests/r6/end_user_paths/README.md` (area-7), `tools/ledger/round.cpp` (folder in a note string); 2-4 eng cites each; ledger notes |
| `redteam-verification.md` | merge into `reviews.md` (counts and dispositions per finding) | red-team follow-through record | 5 eng cites; named in a `v2/deviation-log.md` row |
| `opportunities.md`, `opportunities-a..d.md` (5) | merge into `findings-backlog.md` (ranked list) and `candidate-studies.md` (study ideas) | RP-177 | 1 eng cite |
| `claims-code-delta.md`, `cli-scriptability.md`, `gate-time-profile.md`, `golden-churn.md`, `process-friction.md`, `python-check-profile.md`, `r5-traceability.md` (7) | merge into `findings-backlog.md` (one entry each) | RP-166..173 studies; most tooling named is already replaced | 1-4 eng cites each; ledger notes |
| `source-register-validator-spec.md` | merge into `sources.md` (method) | RP-174 | none in code |
| `theory-definitions/` (3) | merge into `technical-report.md` (sources of the theory definitions) | RP-183 input to MG-725, whose frozen spec is authoritative | none in code |
| `rp167-data.json`, `rp173-data.json` | delete | data of done studies | none |
| `tools/*.py` (15) | delete | one-off probes | none in code |

### 2.8 `research-review-audit/` (40 tracked; 32 already in REV-06/16 section 6.2)

| Path | Action | Reason | Readers |
|---|---|---|---|
| the 32 files of REV-06/16 section 6.2 | as in that plan | | none in code |
| `rev09-evidence-separation.md`, `.csv` | merge into `assertionoutline.md` (per-link fields) and `reviews.md` (summary) | REV-09 audit | none |
| `rev11-limitations-register.md` | merge into `manuscript.md` Section 8 (short) and `technical-report.md` (full register) | REV-11 | none |
| `rev12-metric-validity.md` | merge into `technical-report.md` (metric validity) | REV-12 | none |
| `rev13-reproduction-plan.md` | merge into `candidate-studies.md` (reproduction principles) | REV-13 | none |
| `rev14-new-study-protocol-draft.md` | merge into `candidate-studies.md` until registration; see owner decision 6 | REV-14 draft | none |
| `rev15-artifact-manifest.md` | merge into `paper/README.md` (data, licence and sharing rules) | REV-15 | none |
| `rev18-reconciliation.md` | merge into `reviews.md` | REV-18 | none |
| `lab-consolidation-map.md` (this file) | merge into `reviews.md` once done | | none |

### 2.9 Top level (15 files; 14 in REV-06/16)

| Path | Action | Reason | Readers |
|---|---|---|---|
| the 14 notes of REV-06/16 section 6.2 | as in that plan, with the correction below | | see that plan |
| `.gitignore` | hand off: engineering moves the `/pdf` rule to the root `.gitignore`; then delete | it counts as a docs/ file under the 39 cap | none |

Correction to REV-06/16: `literature-llm-composition.md` and `pipeline-map.md` are [SCR] (3 and 4 citations), as are
`ai-songwriting-agenda.md`, `engine-cookbook.md`, `mcp-trial.md`, `production-strategy.md` and `songwriter-guide.md`.
Their deletion also waits until engineering repoints the song-craft register. That plan's "delete" stands; only the
timing changes. `songwriter-guide.md` (kept) is also read by `tests/core_standalone/songwriter_guide_check.cpp` and
`src/orchestration/prompt_kit.cpp` (`labSource` strings); merges into it must keep its path.

### 2.10 Folders that are not research content (hand off)

These sit under research-owned `docs/lab` by location only. None of their content belongs in the research set.

| Path | Action | Reason | Readers |
|---|---|---|---|
| `reference/` (67: guides 27, architecture 10 incl. 8 ADRs, cli 7, metrics 6, mgl 4, catalog 3, mcp 3, production 2, root 2, evolution 1, samples 1, README 1) | hand off to Round 8 volumes 02-05 and 07; delete after readers move (Round 8) | product and developer reference moved here by RP-186 | 34 of 67 files have code readers (`tools/repo_check/checks/*`, `cmake/goldens_update.cmake`, `cmake/regen_generated.cmake`, `cmake/MidiGenesisInstall.cmake`, `src/cli/*`, `src/mcp/*`, `tools/evidence/entries/e17.cpp` reads `catalog/strategies.md`, unit and CLI tests); several are generated goldens |
| `design/orchestration/` (19) | hand off to Round 8 volume 08 (roles) | MG-211 role design notes | none in code; cited only inside docs/lab |
| `agents/` (9) | hand off to the PM's role material (Round 8 budget: 3 files); `readiness/mg-769-readiness.md` merges into `reviews.md`; `steering/round7-research-design.md` merges into `candidate-studies.md`; `steering/freeze-readiness-template.md` delete | session resume prompts and steering records | none in code; 1-2 eng cites |
| `process/` (10) | hand off: `speckit.md` to volume 07; `documentation-modernization.md` to the PM (input to Round 8 phase 7); `scripts-consolidation-plan.md`, `cpp-tooling-renames.md`, `rp186-engineering-followup.md`, `stale-script-refs-rp181.md` and `cleanup-2026-12/` (4) delete after readers move | process records, mostly done | `speckit.md`: `tools/repo_check/checks/no_python_tooling.cpp` (path and self-test); `scripts-consolidation-plan.md`: comments in `cmake/gate.cmake`, `cmake/agent_slot.cmake`, `cmake/build_token.cmake`, `cmake/owner/owner_common.cmake`, `cmake/perf_runner_common.cmake`, `scripts/README.md`, `tools/repo_check/checks/tooling_portable.cpp`, `no_python_tooling.cpp`; ledger notes |
| `cycles/` (32: 8 cycles x brief, report.json, report.md, review) | hand off: engineering moves to `tests/fixtures/`; delete after readers move | MG-255 discovery-lab data | `tests/catalog/CMakeLists.txt` (CTest `catalog.discovery_lab` reruns every brief), `tests/tools/lab_tool.cpp` |
| `catalog/` (2) | delete after readers move (generated views are not committed in Round 8) | generated by `catalog_tool`; CTest checks freshness | `tests/catalog/CMakeLists.txt`, `tests/tools/catalog_tool.cpp` |
| `owner/owner-validation.md` | hand off to volume 07 or 09; delete after readers move | owner check runbook | `tools/repo_check/checks/owner_scripts.cpp`, `owner_walkthrough.cpp`; 11 eng cites |
| `owner/listening-loop.md` | merge into `songwriter-guide.md` (how to rank variants by ear) | MG-632 listening loop | 4 eng cites |

The MG-255 discovery-lab guide in `docs/lab/README.md` must survive (Round 8 section 7). It belongs in an engineering
volume, not the research set.

## 3. Projected count after the cut

Research-owned files left under `docs/lab` (the paper folder included):

| Case | Files |
|---|---:|
| The 11 target files | 11 |
| `round6/experiments-r6.md` (untouchable) | 1 |
| **Projected total, owner approves decisions 1-3** | **12** |
| Plus the registered protocol of the new study, if it gets its own file (decision 6) | 13 |
| If the owner keeps every registered file in place: add `v2/deviation-log.md`, `v2/decision-rules.md`, `v2/rp031-protocol.md`, `v2/paid-supplement-draft.md` | 16 |
| If the E17 variants also stay in docs (data, not prose) | 16 + 27 |

The 12 is inside the owner's 8-12 target. It is also inside the 39-file cap only if decision 4 is settled.

## 4. Owner decisions needed

1. **E17 transition variants** (27 files, registered by the 2026-12-06 E17 row of `v2/deviation-log.md`, read by
   `tools/evidence/entries/e17.cpp`). Approve that engineering moves them unchanged to `tests/fixtures/` after the RC1
   runs, checks `manifest.sha256`, and deletes the docs copy.
2. **`round6/experiments-r6.md`**: stay in place for good, or move after the X06 closeout. Round 8 says it retires
   live RC1 hash restrictions; a move still needs the owner's words and a `repath.cpp` change.
3. **Paper-side registered files** (already in REV-06/16 open point 2): merging `v2/deviation-log.md` into
   `deviations.md`, and the fate of `v2/decision-rules.md`, `v2/rp031-protocol.md` and `v2/paid-supplement-draft.md`.
4. **How the research set fits the 39-file cap.** Round 8 section 7 budgets 2 research files plus 11 volumes (10
   "Scientific Research and Methods" and 11 "Evidence and Archives"). This map and REV-06/16 assume 11 separate
   research files. Choose: the 11 files count on their own, or they become chapters of volumes 10 and 11.
5. **Stale paths inside frozen records.** `paper/deviations.md`, `v2/deviation-log.md`, `v2/decision-rules.md`,
   `experiments-r6.md` and `tests/fixtures/records/MG-649/holdout-authoring.json` name files this map deletes
   (`round7/equivalence-review-2026-12-08.md`, `round6/prompts.md`, `round6/experiments-path-map.md`,
   `round6/tools/r6_experiments.py`, `round6/inventory.md`, `eng-support/redteam-verification.md`). These records are
   not edited. Approve that such paths resolve by commit SHA through a locator table in `paper/README.md`.
6. **The new $400 study protocol**: once registered, its own frozen file (+1) or a frozen section of
   `candidate-studies.md`.
7. **Recorded evidence text that names a lab path**: `tests/evidence/entries/m9/real/help.json` records the
   `studio corpus` help text with the default `docs/lab/p1/RESULTS.md`. Repointing the default changes that recorded
   text. Approve a re-recorded fixture in Round 8, or keep the old default as a dead string.

Routine follow-ups, no owner decision: the research session updates its CLAUDE.md section (`paper-code-mismatches.md`);
engineering updates the CLAUDE.md scope header (`round6/prompts.md`) and repoints the song-craft register [SCR] and the
code readers above in Round 8.

## 5. Before and after, per folder

"After" counts research-owned files left. "Handed off" counts files that leave the research set for tests/ or an
engineering or PM volume (they still need their own place under the cap).

| Folder | Before | After (research) | Handed off | Deleted or merged |
|---|---:|---:|---:|---:|
| `round6/` | 56 | 1 (+27 E17 until decision 1) | 27 E17 to `tests/` (decision 1) | 28 |
| `round7/` | 10 | 0 | 0 | 10 |
| `round8/` | 2 | 0 | 0 | 2 |
| `songs/` | 19 | 0 | 8 MGL to `tests/` | 11 |
| `songs2/` | 20 | 0 | 8 MGL to `tests/` | 12 |
| `ep-pilot/` | 11 | 0 | 4 MGL to `tests/` | 7 |
| `p1/` | 3 | 0 | 0 | 3 |
| `params/` | 4 | 0 | 0 | 4 |
| `mg621-sentence/` | 5 | 0 | 0 | 5 |
| `cookbook/` | 3 | 0 | 0 | 3 |
| `prompt-kit/` | 9 | 0 | 0 | 9 |
| `eng-support/` | 45 | 0 | 0 | 45 |
| `research-review-audit/` | 40 (+1 this map) | 0 | 0 | 41 |
| `agents/` | 9 | 0 | 6 to PM role material | 3 |
| `process/` | 10 | 0 | 2 (`speckit.md`, `documentation-modernization.md`) | 8 |
| `owner/` | 2 | 0 | 1 (`owner-validation.md`) | 1 |
| `cycles/` | 32 | 0 | 32 to `tests/` | 0 |
| `catalog/` | 2 | 0 | 0 | 2 |
| `design/` | 19 | 0 | 19 to volume 08 | 0 |
| `reference/` | 67 | 0 | 67 to volumes 02-05, 07 | 0 |
| top level (`docs/lab/*`) | 15 | 1 (`songwriter-guide.md`) | 3 (`README.md`, `macos.md`, `.gitignore` rule) | 11 |
| **This map's scope** | **383** | **2** (+27) | | |
| `paper/` (REV-06/16) | 556 | 10 | | 546 |
| **All research-owned** | **939** | **12** | | |
| `pdf/` junction | outside the count | | | |
