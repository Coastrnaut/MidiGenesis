# A9: paper-side merge map for MG-1099 (fewer than 40 documents)

Draft by a research agent, 2026-12-10 (EST). This is a plan only. It moves, merges and deletes nothing.

Checked on `research/paper` at 549c5d1ad. The file list comes from
`git ls-files ':(icase)docs/lab/paper/' ':(exclude,icase)*holdout*'`, which lists **562** files. Readers were found
with `git grep` over `tests/`, `tools/`, `scripts/`, `src/`, `cmake/` and `.github/`, using the same holdout exclusion.
No path containing "holdout" was opened, listed or searched, and nothing outside the repository was searched.

Start point: section 6.2 of [../rev06-16-internal-paper-plan.md](../rev06-16-internal-paper-plan.md) (the PLAN). This map
follows the PLAN's rows unless a row says **changed**. It adds rows for the 8 files created since the PLAN. It also
reflects these earlier owner decisions: the 2026-12-09 decision packet
([../doc-cut-decision-packet.md](../doc-cut-decision-packet.md), "Accept all recommended"), the read-only table in
[../../paper/README.md](../../paper/README.md), and the owner answers of 2026-12-10 (Q1 "Count them", Q2 "researches
merge plan, but dont lose the assertion outline", Q3-5 "Count after fixing (Recommended)").

Topic numbers are those of PLAN section 6.1: 1 `README.md`, 2 `manuscript.md`, 3 `technical-report.md`,
4 `assertionoutline.md`, 5 `experiments.md`, 6 `deviations.md`, 7 `sources.md` (today `SOURCES.md`), 8 `reviews.md`,
9 `candidate-studies.md`, 10 `findings-backlog.md`, 11 `../songwriter-guide.md`.

---

## 1. Summary

Each of the 562 tracked files has exactly one target. If a file's content goes to two places, the target column shows
the main one and the note names the second.

| Target | Files mapped | Of which already the topic file itself |
|---|---:|---|
| Topic 1 `README.md` | 2 | `README.md` |
| Topic 2 `manuscript.md` | 5 | `manuscript.md` |
| Topic 3 `technical-report.md` | 6 | `technical-report.md` |
| Topic 4 `assertionoutline.md` | 183 | `assertionoutline.md` |
| Topic 5 `experiments.md` | 5 | `experiments.md` |
| Topic 6 `deviations.md` | 1 | `deviations.md` (also a protected registration file; see section 2) |
| Topic 7 `sources.md` | 197 | `SOURCES.md` (case-only rename) |
| Topic 8 `reviews.md` | 122 | `reviews.md` |
| Topic 9 `candidate-studies.md` | 4 | `candidate-studies.md` |
| Topic 10 `findings-backlog.md` | 2 | `findings-backlog.md` |
| Topic 11 `../songwriter-guide.md` | 0 | outside `docs/lab/paper` |
| **Topics, total** | **527** | |
| Record (byte-preserved) | 7 | the 8th record, `../round6/experiments-r6.md`, is outside `docs/lab/paper` |
| Delete (history kept in git) | 28 | |
| **Total** | **562** | equals `git ls-files` (section 4) |

**Research-side file count after the cut: 11 topic files + 8 records = 19.** Nine of these live outside
`docs/lab/paper`: `../songwriter-guide.md` (topic 11) and `../round6/experiments-r6.md` (record 1). Inside
`docs/lab/paper`, 10 topic files and 7 records stay, which is 17 files.

The 19 matches the "README case" of the decision packet. That case's 8th research record was the 400 USD study protocol,
which does not exist yet. This map uses `preregistration.json` as the 8th record instead. Open question 1 asks the owner
to choose; either way the total is 19 or 20, and the packet's sum stays under the cap (34 or 35 of 39).

---

## 2. The records

### 2.1 Every file that qualifies

A file qualifies if it is on a registration path, if a `*frozen.json` or `preregistration.json` names it, or if it is
frozen or pinned by sha256. The first two tests come from `tools/ledger/repath.cpp`: `kRegistrationFixed` and
`registrationPaths()`, which adds every tracked `*frozen.json` and every tracked path such a file names.

| # | File | Why it qualifies | Decision |
|---|---|---|---|
| Q1 | `docs/lab/round6/experiments-r6.md` | `repath.cpp` fixed list; the Round 6 registration of 42 entries, each frozen by sha256; owner decision Q2 of 2026-12-09: it stays for good | **Record 1** |
| Q2 | `paper/v2/deviation-log.md` | `repath.cpp` fixed list; named by `engineering/rounds/round6/contracts/seam-metrics.frozen.json`; append-only registered deviation log | **Record 2** |
| Q3 | `paper/v2/decision-rules.md` | grading rules frozen by sha256 in the RP-184 status record (`specs/rp-184-paper-v2-prebuild/plan.md:61`); owner rule list | **Record 3** |
| Q4 | `paper/v2/rp031-protocol.md` | sha256 `f84834c5...` cited in `v2/deviation-log.md:62`, `experiments.md:684` and `v2/rp031-report.md:22`; owner rule list | **Record 4** |
| Q5 | `paper/v2/paid-supplement-draft.md` | sha256 `cbab5b65...` cited in the same three places; owner rule list | **Record 5** |
| Q6 | `paper/v2/paid-supplement-row-draft.md` | the paid supplement's registration row text, approved by the owner; paper README read-only table; decision-packet Q3 option A | **Record 6** |
| Q7 | `paper/v2/rp031-stage1-commands.md` | RP-031 stage 1 commands, fixed before any paid call; paper README read-only table; decision-packet Q3 option A | **Record 7** |
| Q8 | `paper/preregistration.json` | `"status": "frozen"`, `"frozen_before_any_run": true`; it is the X1-X7 registration; its sha256 `b7d7ebb9...` is pinned in `artifact-manifest.json` | **Record 8** (open question 1) |
| Q9 | `paper/deviations.md` | `repath.cpp` fixed list; named by `preregistration.json`; append-only | Stays as **topic 6**. Protected, and counted once, as a topic file. |
| Q10 | `paper/artifact-manifest.json` | named by `preregistration.json`; holds the sha256 of preregistration and of the X1-X7 inputs | Topic 5. Its paths and sha256 are quoted with its blob id. Deleted after X06 plus an amendment; its bytes stay at a named commit. |
| Q11 | `paper/exp/briefs.py` | named by `preregistration.json`; sha256 pinned in `artifact-manifest.json` | Delete after X06 plus an amendment; bytes at a named commit |
| Q12 | `paper/exp/*.py` (13 others) and `exp/briefs.json` | sha256 pinned in `artifact-manifest.json` (X1-X7 inputs) | Delete after X06 plus an amendment; bytes at a named commit |
| Q13 | `paper/exp/x8-plan.md`, `exp/x8-results.json` | the X8 plan's sha256 is checked in `x8-results.json`; the paper ledger lists `exp/x8-plan.md` as hash-pinned | Delete after X06 plus an amendment; bytes at a named commit |
| Q14 | `paper/archive/reread-audit/manifest.json`, `reread-C01..C20.json` | `_pin` block with `register_sha256`; per-link `sha256` and `hash_ok` (paper-package-manifest rule B) | Topic 8, then delete after X06 plus an amendment; bytes at a named commit |
| Q15 | `paper/v2/reproduction-rules.md` | `mg_evidence reproduce` reads it by path and records its sha256 in every reproduce report (`tools/evidence/reproduce_track.h:16`, `reproduce_track.cpp:351-352`) | Topic 9 after readers move (open question 4) |
| — | `docs/lab/engineering/rounds/round6/claim-table-rules.md` | `repath.cpp` fixed list | Engineering-owned. Not research-side and not counted here. |

So 15 research-side files qualify, which is more than 8. The 8 that stay as separate files are Q1-Q8. The others are
preserved as follows:

- **`deviations.md` (Q9)** stays as a separate file, but as topic 6 rather than as a record. That avoids counting it
  twice. Under the owner rule it takes appended rows only. The PLAN said topic files are "rewritten as needed"; that
  does not apply to this file.
- **The hash-pinned working files (Q10-Q14)** are deleted only after the X06 closeout and an explicit amendment. They
  are not edited before then. Their bytes stay in git. The README closeout section gets a history locator row for
  each one (owner Q5 of 2026-12-09), giving the path, the last commit and the blob id. Anyone can then check a pin
  with `git show <commit>:<path> | sha256sum`.
- **No bundling.** Putting Q10-Q14, or any of the 8 records, into one combined record file would change their bytes
  and break every recorded sha256 (`artifact-manifest.json`, `x8-results.json`, the reread manifest, the deviation-log
  items). It is not proposed. The same goes for appending `v2/deviation-log.md` to `deviations.md`: both are on the
  `repath.cpp` list, and `mg_ledger registration-unchanged` would report both as changed.
- **`reproduction-rules.md` (Q15)** is read by code and hashed into reports. Open question 4 covers it.

No frozen file is proposed for editing. Every row in section 3 that touches Q1-Q14 either keeps the file unchanged or
quotes it elsewhere and deletes it after X06 plus an amendment.

### 2.2 The 8 records

| Record | Path | Protected because | Code readers |
|---|---|---|---|
| 1 | `docs/lab/round6/experiments-r6.md` | registration list (`repath.cpp` fixed); 42 entries frozen by sha256 | `repath.cpp`, `scripts/experiments/frozen.json` hashes (outside this map) |
| 2 | `docs/lab/paper/v2/deviation-log.md` | registration list (`repath.cpp` fixed); named by `seam-metrics.frozen.json`; append-only | `tools/ledger/repath.cpp`; `tests/r6/process/repath.cmake` (planted copy); source strings in `tools/evidence/entries/e04.cpp`, `e31.cpp`, `e59.cpp` |
| 3 | `docs/lab/paper/v2/decision-rules.md` | frozen by sha256 (RP-184 status); owner rule list | none |
| 4 | `docs/lab/paper/v2/rp031-protocol.md` | registered stage 1 text; sha256 cited by deviation items 32-35 | none |
| 5 | `docs/lab/paper/v2/paid-supplement-draft.md` | registered protocol text; sha256 cited by deviation items 32-35 | none |
| 6 | `docs/lab/paper/v2/paid-supplement-row-draft.md` | owner-approved registration row text | none |
| 7 | `docs/lab/paper/v2/rp031-stage1-commands.md` | stage 1 commands fixed before any paid call | none |
| 8 | `docs/lab/paper/preregistration.json` | X1-X7 registration, frozen before any run; sha256 pinned in `artifact-manifest.json` | none |

---

## 3. The map

"After readers move" means code or tests read or cite the path, so the merge or delete waits until Round 8 repoints
them. **Hard** readers open the file. **Cite** readers only name the path in a string or comment that a check
compares, or in a comment. Both are listed. All other citations are in documentation, mostly in
`docs/lab/research-review-audit/` and `docs/lab/engineering/`. They are not code readers, and the cut repoints them
through the history locator table.

### 3.1 `docs/lab/paper/` top level (37 files)

| Path | Target | Note | Readers |
|---|---|---|---|
| `README.md` | 1 | keep; rewritten for the 11 + 8 set | none |
| `manuscript.md` | 2 | keep; main text only, appendices A-J to topic 3 | **after readers move only if the path changes (it does not).** Hard: `tools/evidence/tables.h` (`kManuscriptFile`), `tests/r6/paper/drift/drift.cpp` (reads the real file, read-only; `governance.r6_drift_*`), `scripts/experiments/citations.py` (keys check), `tests/r6/paper/citations/test_citations.py`. Cite: `tests/r6/experiments.cmake:543`, `scripts/experiments/evidence.py:1308` (planted root) |
| `technical-report.md` | 3 | **new since the PLAN**; keep | none |
| `assertionoutline.md` | 4 | keep; the AssertionOutline (section 3.6). Stops being written by `tools/integrate.py` at the cut | Cite: `src/analysis/metric_registry.cpp:215` (C02-R3); path unchanged |
| `experiments.md` | 5 | keep | Cite (path must stay): `src/analysis/metric_registry.cpp:222-253`, `tools/repo_check/checks/metric_validity_table.cpp` (requires the `docs/lab/paper/` prefix), `tests/core_standalone/r6_metric_validity_check.cpp`, `tests/r6_metric_validity.cmake`, `tests/evidence/entries/{e02,e59,m3}/real/metrics_card.json`, `tests/cmake/x1_census.cmake:3` |
| `deviations.md` | 6 | keep; registration file, appended rows only (section 2) | Hard: `tools/ledger/repath.cpp`. Cite: `src/analysis/metric_registry.cpp:223,251,253` |
| `SOURCES.md` | 7 | becomes `sources.md` (case-only rename, open question 9) | **after readers move**: hard `scripts/experiments/citations.py`, `tests/r6/paper/citations/test_citations.py` (`governance.r6_citations_*`) |
| `reviews.md` | 8 | **new since the PLAN**; keep | none |
| `candidate-studies.md` | 9 | **new since the PLAN**; keep | none |
| `findings-backlog.md` | 10 | **new since the PLAN**; keep | none |
| `handoff.md` | 10 | proposals 1-9; status line to topic 1 | none (`tools/repo_check/checks/handoff.cpp` reads engineering handoffs, not this one) |
| `scope.md` | 2 | Section 1; status to topic 1; venue list dropped | none |
| `researchquestions.md` | 9 | the primary question is quoted in topic 2 | none |
| `argument-map.md` | 4 | thesis and claim links (section 3.6) | none |
| `counterarguments.md` | 4 | one counterargument block per claim (section 3.6); generated by `integrate.py` | none outside the paper (writer: `tools/integrate.py`) |
| `novelty-matrix.md` | 3 | full matrix; one table to topic 2 Section 2 | none outside the paper (input of `tools/build_sources.py`) |
| `baseline.md` | 3 | system at the pin | none |
| `adversarial-review.md` | 8 | | none |
| `validation-report.md` | 8 | generated view | none outside the paper (writer: `integrate.py`) |
| `final-audit.md` | 8 | | none |
| `manuscript-node-audit.md` | 8 | | none |
| `redteam-register.md` | 4 | dispositions under each reason (section 3.6); counts to topic 8 | none outside the paper |
| `protocol.md` | 7 | literature method | none (the `protocol.md` hits in `src/mcp` are a different file) |
| `search-design.md` | 7 | literature method | none |
| `seed-literature.md` | delete | search seeds only; superseded by the register | none |
| `bibliography.bib` | 7 | **after readers move** | Hard: `scripts/experiments/citations.py` (keys), `tests/r6/paper/citations/test_citations.py` |
| `sources.json` | 7 | data; **after readers move** | Hard: `scripts/experiments/citations.py` (recount, keys), `test_citations.py` (`test_real_paper_recount`) |
| `sources.csv` | 7 | data | none outside the paper |
| `evidence-register.json` | 4 | verified links per reason; method counts to topic 7; **after readers move** | Hard: `scripts/experiments/citations.py:217` |
| `claim-evidence-matrix.csv` | 4 | one row per (claim, reason, link) gives the E-lines and counts | none |
| `redteam-register.json` | 4 | | none |
| `screening.csv` | 7 | counts and method only | none |
| `search-log.jsonl` | 7 | counts and method only | none |
| `access-probes.jsonl` | 7 | counts and method only | none |
| `preregistration.json` | **record 8** | **changed**: the PLAN said merge into topic 5 and delete. It stays unchanged; topic 5 cites it by path and sha256. See open question 1 | none (the `preregistration` hits in `scripts/experiments/corpus*` and `src/analysis` are other files) |
| `artifact-manifest.json` | 5 | paths and sha256 quoted with its blob id; delete after X06 plus an amendment (Q10) | none |
| `ledger.json` | delete | research work items; replaced by the README closeout record (topic 1) | none (other `ledger.json` hits are `.autonomy` or key-ring files) |

### 3.2 `argument-nodes/` (20 files)

| Path | Target | Note | Readers |
|---|---|---|---|
| `argument-nodes/C01.md` .. `C20.md` (20) | 4 | Claim (final), warrant, qualifiers, strongest counterargument and response, experiments, edges, placed in each claim's block (section 3.6) | none |

### 3.3 `evidence/literature/` (357 files)

| Glob | Count | Target | Note | Readers |
|---|---:|---|---|---|
| `C01.json` .. `C20.json` | 20 | 4 | the per-claim worker records (reasons, links, verdicts) are the source of the E-lines; **after readers move** | Hard: `scripts/experiments/citations.py` (recount), `tools/repo_check/checks/style_band_sources.cpp` (C13, C15, C16; `governance.r6_style_band_sources`); internal `tools/integrate.py`, `tools/build_sources.py` |
| `review-*.json` with a claim id in the name (`review-C##-...`, `review-round{2..17}-C##*`, `review-rereview-*`) | 113 | 4 | each link's verdict stays on its E-line; **after readers move** | Hard: `citations.py` (glob `review-*.json`); internal `integrate.py` |
| `review-round15-{agents,ethics,hci,mir,stats,systems}.json`, `review-round16-{cc,daw,law,pl,rse}.json`, `review-round17-rev02.json` | 12 | 8 | the referee panels and the REV-02 wave are review waves, not claim records; **after readers move** | Hard: `citations.py` (glob); internal `integrate.py` |
| `redteam-C##.json` (20), `redteam-C01-R3R4.json`, `redteam-C03-R3.json`, `redteam-C16-R2.json` | 23 | 4 | red-team findings, placed under the reason they challenge | none outside the paper |
| `screening-C##.csv` (20), `screening-redteam-*.csv` (23) | 43 | 7 | counts and method | none outside the paper |
| `search-log-C##.jsonl` (20), `search-log-redteam-*.jsonl` (23) | 43 | 7 | counts and method | none outside the paper |
| `README.md` | 1 | 7 | record-layout table goes to the method section | none |
| `WORKER-BRIEF.md` | 1 | delete | agent brief; the method is in `protocol.md` (topic 7) | none |
| `candidates/scout-{contra 21, eval 13, hci 11, llm 10, music 15, repro 11, sys 9, theory 11}/*` | 101 | 7 | scout searches by topic, including the null searches (negative results): counts and queries go to the method section | none |

The literature folder holds 20 + 113 + 12 + 23 + 43 + 43 + 1 + 1 + 101 = **357** files.

### 3.4 `archive/` (103 files)

| Glob | Count | Target | Note | Readers |
|---|---:|---|---|---|
| `archive/review-wave1/*` | 26 | 8 | includes `decisions.py` and `oa-calls.jsonl` (data); summarised with findings and dispositions | none |
| `archive/review-wave2/*` | 32 | 8 | as above | none |
| `archive/reread-audit/*` | 45 | 8 | `manifest.json` and `reread-C##.json` are hash-pinned (Q14): summarise, and keep the bytes at a named commit | none |

### 3.5 `exp/` (18), `tools/` (7) and `v2/` (20)

| Path | Target | Note | Readers |
|---|---|---|---|
| `exp/x8-results.md` | 3 | X8 detail; **after readers move** | Hard: `tests/r6/corpus/corpus_census_check.cpp:33,123` (`kX8`, CC-002 plan counts). Cite: `tests/fixtures/r6_decompile_overlap/x8/SOURCES.md` |
| `exp/briefs.json` | delete | X1-X7 input, sha256-pinned (Q12); **after readers move** (move to `tests/fixtures/` or pin by commit) | Hard: `tests/cmake/x1_census.cmake:41` (`regression.x1_census`) |
| `exp/briefs.py` | delete | named by `preregistration.json` and sha256-pinned (Q11); after X06 plus an amendment | none |
| `exp/x8-plan.md`, `exp/x8-results.json` (2) | delete | hash-pinned (Q13); numbers are already in topics 5 and 3 | none |
| `exp/{common,stats,x12_run,x12_analyze,x3_run,x4_run,x567_run,x8_run,x8_analyze}.py`, `exp/posthoc_{genre,x3_levels,x5_losses,x7_null}.py` (13) | delete | X1-X8 scripts, sha256-pinned (Q12); history in git | Cite: `scripts/experiments/README.md:63` (`exp/stats.py` comparison table), `tests/cmake/x1_census.cmake:3` (`exp/x12_run.py`) |
| `tools/integrate.py` | delete | **after readers move**: the counting rule needs a new home first (open question 7) | Hard: `scripts/experiments/citations.py:31` (`DEFAULT_RULE`, loaded by path), `tests/r6/paper/citations/test_citations.py`; cite: `tests/r6/paper/citations/fixtures/paper/evidence-register.json` |
| `tools/build_sources.py` | delete | after readers move | Cite: `citations.py:155` ("same classification") |
| `tools/{citation_health,downloads,oa,reread_audit,test_integrate_redteam}.py` (5) | delete | replaced by C++ in Round 8 | none (`test_integrate_redteam.py` is not registered in CTest) |
| `v2/README.md` | 1 | | none |
| `v2/narrative-plan.md` | 2 | Section 7 structure | none |
| `v2/sections-5-7-draft.md` | 2 | Section 6; detail to topic 3 | none |
| `v2/limitations-prerun.md` | 2 | Section 8 | none |
| `v2/placeholders.md` | delete | fill aid | none |
| `v2/regrade-worksheet.md`, `v2/regrade-worksheet.csv` (2) | 3 | historical grades | none |
| `v2/factcheck-brief.md`, `v2/redteam-brief.md` (2) | 8 | review method | none |
| `v2/equivalence-checklist.md` | 5 | **flag**: engineering-normative Round 7 content (conditions 1-9, O1-O10, harness T1/T2). It fits the engineering testing volume better than topic 5 (open question 5) | Cite only (section numbers in comments, about 20 files): `tests/harness/{harness.cmake,report.h,mutation_driver.cmake}`, `tests/governance/r7/*`, `tests/r6/r7/*`, `tests/r6/runner/*`, `tests/r7/analysis_outputs/*`, `tests/evidence/{equiv,registry}/keys.txt`, `tests/cli/CMakeLists.txt:292`. The PLAN's "read by tests" overstates this: no test opens the file |
| `v2/reproduction-plan.md` | 9 | reproduction principles | none |
| `v2/reproduction-rules.md` | 9 | **flag**, Q15: read and hashed by code; **after readers move** (open question 4) | Hard: `tools/evidence/reproduce_track.h:16` / `.cpp:351-352` (`mg_evidence reproduce --track`), `tests/r6/r7/reproduce_check.py`. Cite: `tools/evidence/equiv_compare.h`, `equiv_classes.h`, `tests/core/CMakeLists.txt:812`, `tests/r6/stats/r7/{make_pins.py,r7_stats_check.cpp,pins/crt.json}`, `tests/support/runtime_pins.h`, `tests/fixtures/runtime-pins/*` (`crt.json` rule strings), `tests/core_standalone/r7_note_identity_check.cpp`, `tests/evidence/CMakeLists.txt:195`, `tests/governance/CMakeLists.txt:643` |
| `v2/reproduction-C.md` | 5 | **new since the PLAN**: Track C reproduction record; cited records resolve by commit SHA (addendum) | none |
| `v2/rp031-report.md` | 5 | **new since the PLAN**: RP-031 run report; cites the protocol hashes, which stay valid because records 4 and 5 are kept | none |
| `v2/deviation-log.md` | **record 2** | **changed**: the PLAN said merge into topic 6. Both files are on the registration list, so it stays (decision packet Q3 A) | see section 2.2 |
| `v2/decision-rules.md` | **record 3** | **changed**: the PLAN said merge into topic 3, then delete with owner approval. Kept; topic 3 cites it | none |
| `v2/rp031-protocol.md` | **record 4** | **changed**: the PLAN said quote in topic 5, then delete. Kept | none |
| `v2/paid-supplement-draft.md` | **record 5** | **changed**, as above | none |
| `v2/paid-supplement-row-draft.md` | **record 6** | **changed**, as above | none |
| `v2/rp031-stage1-commands.md` | **record 7** | **changed**, as above | none |

### 3.6 The AssertionOutline stays whole (owner Q2)

`assertionoutline.md` stays at its path as topic 4. It keeps its current structure: 20 claims (`## C01` .. `## C20`),
each with four reasons (`### Cxx-Rn`), and each reason with its counted evidence lines (`- E1: [bibkey] locator:
finding`), followed by "not counted" lines and an `*Argument:*` paragraph. This is the owner's paper decision of
2026-12-03: 20 claims, 4 reasons, 2 or more sources per reason. The 3 × 4 × 1 shape is the definition's example, and
its quality rules apply to the 20 claims. Nothing merged into the file is allowed to break the claim → reason →
evidence nesting. Each source file fits that nesting through its own keys:

| Merged file(s) | Key in the source | Where it lands | Claim / reason / evidence kept by |
|---|---|---|---|
| `argument-map.md` | thesis; claim ids C01-C20 and their edges | new "Thesis and claim links" section before `## C01` | claim level only; reasons and evidence untouched |
| `argument-nodes/Cxx.md` (20) | one file per claim; the warrant names R1-R4 | inside `## Cxx`, before `### Cxx-R1`: Claim (final), warrant ("Cxx because R1..R4"), qualifiers, experiments, edges | claim block; the warrant is the "because" test across the four reasons |
| `counterarguments.md` | `## Cxx` | an "Opposing view and response" block at the end of each `## Cxx` | claim level (owner definition: an argument "responds to the other side") |
| `redteam-register.md`, `redteam-register.json`, `evidence/literature/redteam-*.json` (23) | `claim` and `scope` (`Cxx-Rn`), e.g. `redteam-C01-R3R4` | a "Red team" line under the `### Cxx-Rn` it challenges, with its disposition | reason level; report only, never counted, as now |
| `evidence/literature/C##.json` (20) | `claim`, `reasons[].id`, `reasons[].links` | the source of `### Cxx-Rn` and its E-lines (already true today) | claim → reason → link, unchanged |
| `evidence/literature/review-*` with a claim id (113) | claim id in the file name; verdict per link | the verdict tag on each E-line, and "not counted" lines | evidence level; a link counts only if an independent reviewer verified it |
| `evidence-register.json` | `verifiedLinks` per reason | the E-lines (counted) | evidence level |
| `claim-evidence-matrix.csv` | `claim, reason, work_key, ..., verdict, counted` | the counts in each `### Cxx-Rn (... n verified ...)` heading | one row per (claim, reason, link) |

Merge rule for whoever runs the cut: render or hand-edit inside the existing `## Cxx` and `### Cxx-Rn` headings only.
Never reorder or renumber the claims or reasons. Count the claims, reasons and counted links before and after: 20, 80
and the `counted_links` in `sources.json` must match. `governance.r6_citations_recount` recomputes that count until
its readers move.

---

## 4. Coverage check

| Block | Files |
|---|---:|
| Top level (3.1) | 37 |
| `argument-nodes/` (3.2) | 20 |
| `evidence/literature/` without `candidates/` (3.3) | 256 |
| `evidence/literature/candidates/` (3.3) | 101 |
| `archive/` (3.4) | 103 |
| `exp/` (3.5) | 18 |
| `tools/` (3.5) | 7 |
| `v2/` (3.5) | 20 |
| **Mapped** | **562** |
| `git ls-files ':(icase)docs/lab/paper/' ':(exclude,icase)*holdout*'` at 549c5d1ad | **562** |

The totals agree. By target: 527 to topics + 7 records + 28 deletes = 562.

The 28 deletes are `seed-literature.md`, `ledger.json`, `evidence/literature/WORKER-BRIEF.md`, `v2/placeholders.md`,
17 `exp/` files (all except `x8-results.md`) and 7 `tools/` files.

Note on the pathspec: in this Git (2.55.0.windows.3), `git ls-files -- docs/lab/paper ':(exclude,icase)*holdout*'`
returns 0 files. The form `':(icase)docs/lab/paper/'` plus the exclusion returns the full 562. Use that form when you
rerun this check.

---

## 5. Open questions

1. **The 8th record.** The 2026-12-09 packet ("Accept all recommended", Q6 A) gave the 8th research slot to the 400 USD
   study protocol, a frozen file not yet written. This map gives it to `preregistration.json`, which is frozen today.
   - **(a) Recommended.** When the study protocol is written, `preregistration.json` leaves the set after X06 plus an
     amendment. Its bytes stay at a named commit, its sha256 `b7d7ebb9...` appears in the locator table, and
     `experiments.md` cites it there. That gives 19 research files.
   - **(b)** Keep both, for 20 research files; the packet total becomes 35, still under 39.
2. **`deviations.md` is both topic 6 and a registration file.** The PLAN's "rewritten as needed" does not apply to it.
   It takes appended rows only, with owner or PM approval. The PLAN's merge of `v2/deviation-log.md` into it is
   withdrawn. Please confirm that appended rows are the only change allowed through X06.
3. **Hash-pinned working files (Q10-Q14).** Does "deleted after X06 plus an amendment, bytes recoverable at a named
   commit through the locator table" count as byte-preserved for them? If not, they would have to stay as files, and
   about 20 more files is over the cap.
4. **`v2/reproduction-rules.md`.** `mg_evidence reproduce` reads it by a hardcoded path and records its sha256 in
   every reproduce report, so merging it into topic 9 changes the hash that future reproduce reports record.
   - **(a)** Round 8 moves the rules into the tool or a test fixture first, then the file merges.
   - **(b)** Make it a record, for 20 research files.
   - **(c)** Hand it to the engineering testing volume.
5. **`v2/equivalence-checklist.md`.** The content is Round 7 engineering rules that about 20 test and tool comments cite
   by section. Topic 5 is a poor fit. Should it go to the engineering testing volume (engineering count) instead, with
   the comments repointed in Round 8?
6. **Files outside `docs/lab/paper`.** Topic 11 (`../songwriter-guide.md`) and record 1 (`../round6/experiments-r6.md`)
   are in the 19 but have no rows here. Their inputs are mapped in PLAN section 6.2 (research-owned top-level notes)
   and need the research-subfolder map that the PLAN's last paragraph calls for.
7. **Generated files.** `tools/integrate.py` writes `assertionoutline.md`, `counterarguments.md`,
   `validation-report.md`, `redteam-register.*`, `bibliography.bib`, `screening.csv` and `search-log.jsonl`.
   `citations.py` loads its counting rule `countable` by path for `governance.r6_citations_recount`. The rule needs a
   new home before `tools/` goes: a Round 8 C++ tool, or a written rule in topic 7 plus a repointed test. Under owner
   Q3-5 ("Count after fixing"), these are counted once the fix lands.
8. **AssertionOutline shape.** This map keeps 20 claims × 4 reasons × 2 or more sources (owner paper decision
   2026-12-03) and applies the 3 × 4 × 1 definition's quality rules. Please confirm that the brief's "3 claims × 4
   reasons × 1 evidence" refers to that definition and does not ask for a cut.
9. **`SOURCES.md` → `sources.md`.** This is a case-only rename on a case-insensitive file system. Do it as a two-step
   `git mv` through a temporary name. The readers `citations.py` and `test_citations.py` open `SOURCES.md` by name and
   must be updated in the same change.
