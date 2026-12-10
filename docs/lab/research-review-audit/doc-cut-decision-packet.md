# Documentation cut: owner decision packet (X06 item XR-04)

Research, 2026-12-09 (EST). Draft for the owner, sent through the PM. Plan only: this packet moves, merges and deletes
nothing. It covers the seven decisions in section 4 of
[lab-consolidation-map.md](lab-consolidation-map.md) (the MAP) and the XR-04 sub-table of
[x06-research-closeout-checklist.md](x06-research-closeout-checklist.md).

Owner target: under 40 documents in total, research at about 8-12 files, delete rather than archive. History stays in
git.

Checked on `research/paper` at 687eda93a. Readers were found with `git grep -l -F <path>` over tracked files in
`tests/`, `tools/`, `scripts/` (and `src/`, `cmake/` where they matter). Nothing under `out/` was searched.

## 0. Files that must never be edited or deleted

**Owner rule list.** `docs/lab/round6/experiments-r6.md`, `scripts/experiments/frozen.json`,
`scripts/experiments/multiplicity_registry.json`, `docs/lab/engineering/rounds/round6/claim-table-rules.md`,
`docs/lab/paper/v2/decision-rules.md`, `docs/lab/paper/deviations.md` (append-only),
`docs/lab/paper/v2/deviation-log.md`, `docs/lab/paper/v2/rp031-protocol.md`,
`docs/lab/paper/v2/paid-supplement-draft.md`.

**The `tools/ledger/repath.cpp` registration list.** It is built per revision: 6 fixed paths
(`kRegistrationFixed`), every tracked `*frozen.json`, and every tracked path those files name. At 687eda93a it
resolves to **25 paths**, not 23 (2026-12-07) or 16 (the MAP at 026197f34). New frozen pins added paths.

| Group | Paths |
|---|---|
| Fixed (6) | `scripts/experiments/frozen.json`, `scripts/experiments/multiplicity_registry.json`, `docs/lab/round6/experiments-r6.md`, `docs/lab/engineering/rounds/round6/claim-table-rules.md`, `docs/lab/paper/v2/deviation-log.md`, `docs/lab/paper/deviations.md` |
| Tracked `*frozen.json` (8 more) | `docs/lab/engineering/rounds/round6/contracts/order-profiles.frozen.json`, `.../seam-metrics.frozen.json`, `tests/evidence/freeze/fixture/scripts/experiments/frozen.json`, `tests/evidence/runner/plant/repo/scripts/experiments/frozen.json`, `tests/r6/metamorphic/levels/frozen.json`, `tests/r6/metamorphic/levels-v2/frozen.json`, `tests/r6/stats/r7/data/multiverse-robust-decl-frozen.json`, `tests/r7/validity_sets/fixtures/mg929/levels/frozen.json` |
| Named by a frozen file (11) | `docs/lab/engineering/rounds/round6/contracts/order-profiles.md`, `.../seam-metrics.md`, `include/midigenesis/analysis/key_estimate.h`, `include/midigenesis/analysis/seam_metrics.h`, `include/midigenesis/theory/checkers_harmony.h`, `src/analysis/key_estimate.cpp`, `src/analysis/metric_families.h`, `src/analysis/metric_interval.cpp`, `src/analysis/metric_pitch.cpp`, `src/analysis/metric_seam.cpp`, `src/theory/checkers_harmony.cpp` |

`repath.cpp` also refuses any path whose name contains `frozen.json`, `deviation-log`, `deviations.md`,
`experiments-r6.md`, `multiplicity_registry` or `claim-table-rules` (`kRegistrationWords`). So no ledger repin can
ever move these files. A move needs a code change to `repath.cpp` itself and the owner's words.

Three files on the owner list are **not** in the `repath.cpp` list: `v2/decision-rules.md`, `v2/rp031-protocol.md`
and `v2/paid-supplement-draft.md`. They are protected by the owner rule and by sha256 citations (an RP-184 status
record for decision-rules; deviation items 32-34 for the protocol hashes). No code reads them.

Of the 25 paths, only four are in the research documentation set: `experiments-r6.md`, `deviations.md`,
`v2/deviation-log.md` (and, through the owner list, the other three `v2/` files). The rest are engineering contracts,
code and test fixtures. This packet asks to edit or delete none of them.

---

## Decision 1. E17 transition variants

**Question.** Should the 27 E17 variant files leave `docs/lab/round6/e17-transition-variants/` for `tests/fixtures/`
after the RC1 runs?

**Options.**

| Option | Deletes | Keeps | Moves or merges |
|---|---|---|---|
| **A. Move unchanged to `tests/fixtures/` after the RC1 runs and X06, check `manifest.sha256`, then delete the docs copy (Recommended)** | 27 docs files (README, `.gitattributes`, `main-01..24.mgl`, `manifest.sha256`) | the bytes, unchanged, under `tests/fixtures/` | engineering repoints 2 readers |
| B. Keep them in docs for good | nothing | 27 files under `docs/` | nothing |
| C. Delete with no move | 27 files | nothing on disk; git history only | nothing |

**Risks.** The folder is not in the `repath.cpp` list. It is named by the 2026-12-06 E17 rows of
`v2/deviation-log.md`, which must not be edited. That row stays true by commit SHA (see decision 5). Under A the bytes
must match `manifest.sha256` before the docs copy goes. Under B the 27 files take most of the 39-file cap. Under C a
later E17 replay cannot find its input plans.

**What breaks.**
- `tools/evidence/entries/e17.cpp` line 48: `kVariantDir = "docs/lab/round6/e17-transition-variants"`. E17 reads the
  folder at run time. Any move before the last E17 run of the window breaks the run.
- `tests/r6/e17/test_e17.py` lines 126 and 195: it builds a planted copy at that relative path and matches the folder
  name in `--input`.
- Under A both are repointed in Round 8. Under C both fail and E17 can no longer be replayed.

**Earliest.** After the RC1 runs (Sat 2026-12-12 23:59 EST) and after X06.

---

## Decision 2. `docs/lab/round6/experiments-r6.md`

**Question.** Does the Round 6 registration stay at its current path for good, or move after X06?

**Options.**

| Option | Deletes | Keeps | Moves or merges |
|---|---|---|---|
| **A. Stay in place for good, unchanged (Recommended)** | nothing | 1 file, counted as a registration record | nothing |
| B. Move after X06 (for example under `tests/fixtures/` or an engineering volume) | the old path | the bytes, unchanged | `repath.cpp` change plus about 50 readers repointed |
| C. Merge into `paper/experiments.md` and delete | 1 file | nothing at the old path | text quoted into experiments.md |

**Risks.** It is a fixed entry of `kRegistrationFixed` and a `kRegistrationWords` name. `scripts/experiments/frozen.json`
hashes its 42 entries; `freeze.py` and `tools/evidence/freeze.h` name its path. Option C rewrites a frozen file's
content into another file and breaks every entry hash check. Option B needs the owner's words, a code change to
`repath.cpp`, and a new MG id in Round 8. Round 8 retires live RC1 hash rules only after X06.

**What breaks.** About 50 tracked files name the path. Main ones:
- tools: `tools/evidence/experiments.h`, `freeze.h`, `registry.cpp`, `reproduce.cpp`; `tools/ledger/repath.cpp`,
  `round.cpp`; `tools/repo_check/checks/holdout_seal.h`, `holdout_sealed.cpp`, `round6_migration.cpp`,
  `studio_action_audit.cpp`.
- scripts: `scripts/experiments/freeze.py`, `evidence_registry.json`, `multiplicity_registry.json` (registered; its
  copy of the path cannot be edited), `README.md`.
- tests: `tests/evidence/freeze/freeze.cmake`, `tests/evidence/registry/*`, `tests/evidence/runner/runner.cmake`,
  `tests/harness/entry_root.h`, `tests/r6/runner/*`, `tests/r6/hb/*`, `tests/r6/he/*`, `tests/r6/r7/entry_cases.*`,
  `tests/ledger_cpp/round_diff.cmake`, `tests/fixtures/pins-manifest.json`, `tests/fixtures/records/MG-649/holdout-authoring.json`
  (a frozen record), `tests/repo_check/parity/mg-866-seal.json`, `tests/evidence/entries/m9/real/help.json`.
- src: `src/cli/studio_stats_power.cpp`.
- Option A breaks nothing.

**Earliest.** A: now (no change). B or C: after X06, in Round 8.

**Blocked by a registered path:** options B and C.

---

## Decision 3. Paper-side registered files in `docs/lab/paper/v2/`

**Question.** What happens to `v2/deviation-log.md`, `v2/decision-rules.md`, `v2/rp031-protocol.md` and
`v2/paid-supplement-draft.md` when the other 15 `v2/` files are merged and deleted?

**Options.**

| Option | Deletes | Keeps | Moves or merges |
|---|---|---|---|
| **A. Keep all four in place, unchanged, for good; merge and delete the other 15 `v2/` files as REV-06/16 section 6.2 says (Recommended)** | 15 `v2/` files (after their readers move) | 4 registered files in `paper/v2/` | technical-report.md and experiments.md cite the four by path and sha256 |
| B. As A, but merge `v2/deviation-log.md` into `deviations.md` after X06 and delete it | 16 `v2/` files | 3 registered files | the log rows go into `deviations.md` (append-only; the rows already appear in both logs) |
| C. Quote all four with their sha256 in `experiments.md` / `technical-report.md` after X06 and delete all four | 19 `v2/` files | none of the four | registered text quoted with hash checks |

**Risks.** `v2/deviation-log.md` and `deviations.md` are fixed `repath.cpp` entries and `kRegistrationWords` names.
`v2/decision-rules.md` is frozen by sha256 in an RP-184 status record; the owner kept it untouched on 2026-12-07.
The protocol hashes of `rp031-protocol.md` and `paid-supplement-draft.md` are cited by deviation items 32-34.
Options B and C delete files on the never-delete list. They need the owner's explicit words that override that rule,
and B also needs a `repath.cpp` change. A deleted registered file can still be checked by SHA, but a reader can no
longer open it at the path the records cite.

**What breaks.**
- `v2/deviation-log.md`: provenance strings in `tools/evidence/entries/e04.cpp` (line 37), `e31.cpp` (line 82) and
  `e59.cpp` (line 103) cite it as `research/paper 2f4ad7b85, docs/lab/paper/v2/deviation-log.md`. They name a commit,
  so they still resolve after a delete, but the entry output text would point at a missing file.
  `tests/r6/process/repath.cmake` (lines 82, 141-143, 219-222) plants its own copy in a synthetic repo and tests that
  repath refuses it. Under B the `kRegistrationFixed` entry must change, and these tests change with it.
- `deviations.md`: `src/analysis/metric_registry.cpp` lines 223, 251, 253 cite items 5 and 10 (comments and status
  text). Appending to it under B breaks nothing.
- `v2/decision-rules.md`, `v2/rp031-protocol.md`, `v2/paid-supplement-draft.md`: no code readers.
- Of the 15 other `v2/` files, `equivalence-checklist.md`, `reproduction-plan.md` and `reproduction-rules.md` have test
  readers (REV-06/16 section 6.2). They wait for Round 8 under every option.

**Earliest.** After XR-14 and XR-15 cite them, and after X06.

**Blocked by a registered path:** options B and C.

---

## Decision 4. How the research set fits the 39-file cap

**Question.** Do the research files count as separate files under the cap, or become chapters of Round 8 volumes 10
and 11?

Round 8 master plan (`round8/refactor`, section 7 and F43/F44): plain Markdown, about 12-14 topic files, at most 39 in
total; it budgets 2 research files beside 11 volumes. REV-06/16 and the MAP assume 11 research topic files.

**Options.**

| Option | Deletes | Keeps | Moves or merges |
|---|---|---|---|
| **A. The 11 research topic files count on their own; the registered files are listed beside them as a separate, never-edited class (Recommended)** | Round 8 drops volumes 10 and 11 as separate files | 11 topic files + registered files (5 under the recommended answers to 2, 3 and 6, plus `deviations.md` already among the 11) | nothing beyond the MAP |
| B. Fold the 9 unregistered research topic files into volumes 10 and 11; `deviations.md` stays its own file | 9 topic files | volumes 10 and 11, `deviations.md`, registered files | 9 files merged into 2 |
| C. Hybrid: `manuscript.md` and `technical-report.md` become volume 10; the other 9 stay | 1 file | 10 topic files | 2 merged into 1 |

**Projected count (A, with the recommended answers to 1, 2, 3 and 6):** 11 topic files + `experiments-r6.md` + 4
`v2/` registered files + 1 study protocol = **17 research files**. The 11 topic files sit inside the owner's 8-12.
The 6 registered or frozen files cannot be cut without overriding the never-delete rule. With about 9 engineering
volumes and 4-6 root governance and legal files, the total is about 30-32, under 40.

**Risks.** `deviations.md` is registered (`kRegistrationFixed`, `kRegistrationWords`). It cannot become a chapter
under any option. Under B the frozen and registered files still count, so B saves 7 files, not 9.

**What breaks** (readers of the topic paths; under B and C each must be repointed):
- `paper/manuscript.md`: `scripts/experiments/evidence.py`, `tests/r6/experiments.cmake`, `tests/r6/paper/drift/drift.cpp`,
  `tests/r6/release/release.cpp`, `tests/r6/release/test_release.py`, `tools/evidence/tables.h`.
- `paper/experiments.md`: `tools/repo_check/checks/metric_validity_table.cpp`, `tests/cmake/x1_census.cmake`,
  `tests/r6_metric_validity.cmake`, `tests/core_standalone/r6_metric_validity_check.cpp`,
  `tests/evidence/entries/{e02,e59,m3}/real/metrics_card.json` (recorded output), `src/analysis/metric_registry.cpp`.
- `paper/assertionoutline.md`: `src/analysis/metric_registry.cpp`.
- `songwriter-guide.md`: `tests/core_standalone/songwriter_guide_check.cpp`, `src/orchestration/prompt_kit.cpp`.
- `paper/README.md`, `technical-report.md`, `sources.md`, `reviews.md`, `candidate-studies.md`, `findings-backlog.md`:
  no code readers.
- Option A breaks nothing new.

**Earliest.** Round 8 documentation phase (F43).

---

## Decision 5. Stale paths inside frozen records

**Question.** When the cut deletes a file that a frozen record names, may that path resolve by commit SHA through a
locator table in `paper/README.md`, with the record left unchanged?

Paths named inside frozen records (counts of mentions at 687eda93a):

| Deleted path | Named in |
|---|---|
| `round7/equivalence-review-2026-12-08.md` | `paper/deviations.md` (1), `v2/deviation-log.md` (1) |
| `round6/prompts.md` | `v2/decision-rules.md` (1), `tests/fixtures/records/MG-649/holdout-authoring.json` (1) |
| `round6/experiments-path-map.md` | `v2/deviation-log.md` (1), `experiments-r6.md` (1) |
| `round6/tools/r6_experiments.py` | `experiments-r6.md` (1) |
| `round6/inventory.md` | `tests/fixtures/records/MG-649/holdout-authoring.json` (1) |
| `eng-support/redteam-verification.md` | `v2/deviation-log.md` (5) |

**Options.**

| Option | Deletes | Keeps | Moves or merges |
|---|---|---|---|
| **A. Locator table in `paper/README.md`: each deleted path, its last commit SHA, and where its content now lives; records unchanged (Recommended)** | the 6 named files, when the MAP says | all records unchanged | one table, about 6-10 rows |
| B. Keep the 6 named files in place for good | nothing | 6 more files under `docs/` | nothing |
| C. Edit the records to point at the new homes | the 6 files | nothing | records rewritten |

**Risks.** Option C edits frozen and registered files (`deviations.md`, `v2/deviation-log.md`, `experiments-r6.md`,
`v2/decision-rules.md`) and a pinned record. It is not allowed. Option B adds 6 files to the cap. Under A the table
must be written and checked before the first named file is deleted.

**What breaks.**
- `tests/fixtures/records/MG-649/holdout-authoring.json` is read by `tools/repo_check/checks/holdout_seal.h`
  (`kRecordFile`) and pinned in `tests/fixtures/pins-manifest.json` (line 4403). Option C breaks the pin and the
  holdout-seal check.
- `experiments-r6.md` and `v2/deviation-log.md` edits under C fail the `repath` registration checks
  (`tests/r6/process/repath.cmake`, `REGISTRATION-CHANGED`) and the frozen entry hashes.
- Option A breaks nothing: no code reads these paths out of the records.

**Earliest.** Before any file those records name is deleted.

**Blocked by a registered path:** option C.

---

## Decision 6. The 400 USD study protocol

**Question.** Once registered, does the new study protocol get its own frozen file, or a frozen section of
`paper/candidate-studies.md`?

**Options.**

| Option | Deletes | Keeps | Moves or merges |
|---|---|---|---|
| **A. Its own file (for example `paper/study-protocol.md`), frozen by sha256 at registration (Recommended)** | `rev14-new-study-protocol-draft.md` once merged | +1 research file | draft text moves into the new file |
| B. A frozen section of `candidate-studies.md` | the draft | no new file | draft merged into a section, hashed by section |

**Risks.** Under B, every later edit to `candidate-studies.md` risks the section hash, and a section hash needs a new
checker. Under A a whole-file hash works with the existing tools. If the pin file is named `*frozen.json`,
`repath.cpp` adds the pin and the protocol path to the registration list on its own; that is the intended protection.
No current file is touched.

**What breaks.** Nothing: no code reads `candidate-studies.md` or the REV-14 draft.

**Earliest.** At that study's registration.

---

## Decision 7. Recorded help text that names `docs/lab/p1/RESULTS.md`

**Question.** When `p1/RESULTS.md` is merged and deleted, is the recorded `studio corpus` help text re-recorded, or
does it keep the old default as a dead string?

**Options.**

| Option | Deletes | Keeps | Moves or merges |
|---|---|---|---|
| **A. Repoint the default and re-record `help.json` in Round 8, in the same change (Recommended)** | `p1/RESULTS.md` after the move | nothing extra | P1a record merged into `paper/experiments.md`; the default input moves with the bytes (for example to `tests/fixtures/`) |
| B. Keep the old default as a dead string | `p1/RESULTS.md` | the old help text | default points at a missing file |
| C. Keep `p1/RESULTS.md` in place | nothing | +1 file | nothing |

**Risks.** None of these paths is registered. Under B, `studio corpus` run without `--p1` would look for a missing
file; it must then fail clearly or treat it as `none`. Under C one extra file counts under the cap.

**What breaks.**
- `src/cli/studio_corpus.cpp` line 307: the default input and its help text.
- `scripts/experiments/corpus.py` line 757: `P1_FILE = "docs/lab/p1/RESULTS.md"`, used at line 935.
- `tests/evidence/entries/m9/real/help.json` line 23947: the recorded help text. It is a real capture read by
  `research.r7_equiv_e06` (condition 9, `tests/r6/r7/equiv_e06.py`, line 461). That test compares selected fields
  (`result.commands[0].id` for `help`), so a changed description may not fail it; engineering should confirm.
- `tests/fixtures/mgl/lint/README.md`: a citation only.

**Earliest.** Round 8.

---

## Summary: one-pass answer sheet

Answer each row with A, B, C, or "park" (park keeps the stated default until X06).

| # | Question | Recommended | Other options | Files affected | Registered path involved | Blocked options | Earliest | Default if parked | Owner answer |
|---|---|---|---|---|---|---|---|---|---|
| 1 | E17 variants leave docs? | A: move unchanged to `tests/fixtures/`, check `manifest.sha256`, delete docs copy | B keep; C delete | 27 files; 2 readers | no (cited by `v2/deviation-log.md`, not edited) | none | after RC1 runs and X06 | stay in docs | |
| 2 | `experiments-r6.md` stays? | A: stays in place for good | B move after X06; C merge | 1 file; about 50 readers | yes (`kRegistrationFixed`, `frozen.json`) | B, C | A now | stays | |
| 3 | Four `v2/` registered files? | A: keep all four unchanged; cut the other 15 `v2/` files | B merge deviation-log into deviations.md; C quote and delete all four | 4 kept, 15 cut | yes (deviation-log, deviations.md; the other three by owner rule and sha256) | B, C | after XR-14/XR-15 and X06 | keep all four | |
| 4 | Research files under the 39 cap? | A: 11 topic files count on their own; registered files listed as a separate class | B fold 9 into volumes 10-11; C hybrid | 11 topic + 6 registered = 17 research; total about 30-32 | yes (`deviations.md` cannot be folded) | none (B partly) | Round 8 F43 | A | |
| 5 | Stale paths in frozen records? | A: locator table by commit SHA in `paper/README.md`, records unchanged | B keep the 6 files; C edit records | 6 named files; 5 records | yes (records are frozen or registered) | C | before the first named file is deleted | keep the 6 files | |
| 6 | 400 USD study protocol? | A: own frozen file (+1) | B frozen section of `candidate-studies.md` | +1 or +0 | becomes registered if pinned in a `*frozen.json` | none | at registration | A | |
| 7 | `help.json` default text? | A: repoint the default and re-record in Round 8 | B dead string; C keep `p1/RESULTS.md` | 1 doc; 4 readers | no | none | Round 8 | keep `p1/RESULTS.md` | |

Count if every row takes A: research keeps 17 files (11 topic files inside the 8-12 target, plus 6 registered or
frozen files that the never-delete rule keeps). Reaching 12 research files in total needs the owner to override that
rule for decision 3 (option C) and decision 2 (option C), which this packet does not recommend.

Decision record: the owner's words verbatim, with the EST time, relayed by the PM, go into MAP section 4 (XR-04
acceptance). No file moves or is deleted before its decision.
