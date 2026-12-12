# Documentation cut: owner decision packet (X06 item XR-04)

Research, 2026-12-09 (EST), refreshed the same evening. Draft for the owner, sent through the PM. Plan only: this
packet moves, merges and deletes nothing. It covers the seven decisions in section 4 of
[lab-consolidation-map.md](lab-consolidation-map.md) (the MAP) and the XR-04 sub-table of
[x06-research-closeout-checklist.md](x06-research-closeout-checklist.md).

Checked on `research/paper` at b2b39e3dc (first version at 687eda93a). All counts come from `git ls-files` or
`git ls-tree`. Readers were found with `git grep -F` over tracked files. Nothing under `out/` was searched.

## Owner decision (recorded 2026-12-09)

The owner answered all six open questions in the PM session on 2026-12-09, relayed verbatim by the PM: "Accept all
recommended". Adopted: Q1 the E17 variants move unchanged to `tests/fixtures/` after the RC1 runs and X06, their
README folded into the testing volume; Q2 `experiments-r6.md` stays in place for good; Q3 option A, keep 6 read-only
`v2/` files (the owner's 4 plus `v2/paid-supplement-row-draft.md` and `v2/rp031-stage1-commands.md`) and merge the
other 14; Q5 a locator table in the paper README's closeout section; Q6 the 400 USD study protocol gets its own
frozen file; Q7 `help.json`'s default is repointed away from `p1/RESULTS.md` and re-recorded in Round 8. Q4 and the
counting rule were already settled. Planned total: 34 documents under the 39 cap. Nothing moves before the RC1 runs
end and X06 closes. The question blocks below are kept as the record of what was asked.

Checklist ids changed on 2026-12-09: XR-04 is now XC-26, and XR-14/XR-15 are XC-11/XC-12 (see the closeout
checklist's "Old id to new id" table).

## What changed since the first version

1. **The owner set the counting rule.** Relayed by the PM, verbatim: "Also count tool READMEs". This is option 2 of
   [doc-count-40.md](doc-count-40.md) (last section). Test, script and example READMEs count toward the target. Their
   text is folded into one engineering testing volume. `specs/`, test fixtures and tool config (`.claude`, `.specify`)
   are excluded. The hard cap is **39**. It replaces the Round 8 plan's "12-14 total". The landing is about 32.
2. **Every `research-review-audit/` file has a destination.** [consolidation-map-addendum.md](consolidation-map-addendum.md)
   maps the files the MAP did not name. None of them is named by a frozen or registered record. After the cut, none
   stays in that folder. Since the addendum, 21 more files were added to the folder (108 tracked now). They follow
   the same folder rule (merge or delete) and do not change the final count.
3. **The paper package is final.** [../paper/README.md](../paper/README.md) lists 11 files and a read-only table of
   **8** records. The table holds the 6 owner-list and registered files plus two more `v2/` files:
   `v2/paid-supplement-row-draft.md` and `v2/rp031-stage1-commands.md`. It says none of the 8 is deleted. Its RC1
   closeout section already reserves room for this packet's decisions and the history locator table.

## 0. Files that must never be edited or deleted

Rechecked at b2b39e3dc. `tools/ledger/repath.cpp` is unchanged since 687eda93a. The same 9 `*frozen.json` files are
tracked. The registration list still resolves to **25 paths**.

**Owner rule list.** `docs/lab/round6/experiments-r6.md`, `scripts/experiments/frozen.json`,
`scripts/experiments/multiplicity_registry.json`, `docs/lab/engineering/rounds/round6/claim-table-rules.md`,
`docs/lab/paper/v2/decision-rules.md`, `docs/lab/paper/deviations.md` (append-only),
`docs/lab/paper/v2/deviation-log.md`, `docs/lab/paper/v2/rp031-protocol.md`,
`docs/lab/paper/v2/paid-supplement-draft.md`.

**The `repath.cpp` registration list.** 6 fixed paths (`kRegistrationFixed`), every tracked `*frozen.json`, and every
tracked path those files name.

| Group | Paths |
|---|---|
| Fixed (6) | `scripts/experiments/frozen.json`, `scripts/experiments/multiplicity_registry.json`, `docs/lab/round6/experiments-r6.md`, `docs/lab/engineering/rounds/round6/claim-table-rules.md`, `docs/lab/paper/v2/deviation-log.md`, `docs/lab/paper/deviations.md` |
| Tracked `*frozen.json` (8 more) | `docs/lab/engineering/rounds/round6/contracts/order-profiles.frozen.json`, `.../seam-metrics.frozen.json`, `tests/evidence/freeze/fixture/scripts/experiments/frozen.json`, `tests/evidence/runner/plant/repo/scripts/experiments/frozen.json`, `tests/r6/metamorphic/levels/frozen.json`, `tests/r6/metamorphic/levels-v2/frozen.json`, `tests/r6/stats/r7/data/multiverse-robust-decl-frozen.json`, `tests/r7/validity_sets/fixtures/mg929/levels/frozen.json` |
| Named by a frozen file (11) | `docs/lab/engineering/rounds/round6/contracts/order-profiles.md`, `.../seam-metrics.md`, `include/midigenesis/analysis/key_estimate.h`, `include/midigenesis/analysis/seam_metrics.h`, `include/midigenesis/theory/checkers_harmony.h`, `src/analysis/key_estimate.cpp`, `src/analysis/metric_families.h`, `src/analysis/metric_interval.cpp`, `src/analysis/metric_pitch.cpp`, `src/analysis/metric_seam.cpp`, `src/theory/checkers_harmony.cpp` |

`repath.cpp` also refuses any path whose name contains `frozen.json`, `deviation-log`, `deviations.md`,
`experiments-r6.md`, `multiplicity_registry` or `claim-table-rules` (`kRegistrationWords`). No ledger repin can move
these files. A move needs a code change to `repath.cpp` and the owner's words.

Three owner-list files are not in the `repath.cpp` list: `v2/decision-rules.md`, `v2/rp031-protocol.md` and
`v2/paid-supplement-draft.md`. The owner rule and sha256 citations protect them. No code reads them.

The two extra read-only files in the paper README are on neither list. No code reads them. They are cited inside the
research set only (`v2/deviation-log.md` names the row draft; `v2/rp031-report.md` and `findings-backlog.md` name the
commands file). The addendum treats `rp031-stage1-commands.md` as an RC1 run record that resolves by commit SHA after
a delete; the final README keeps it. Decision 3 settles which one holds.

---

## 1. Status of the seven decisions

| # | Decision | Status | Source |
|---|---|---|---|
| — | How documents are counted | **Settled by the owner** | PM relay, verbatim: "Also count tool READMEs" (option 2, [doc-count-40.md](doc-count-40.md) last section) |
| 1 | E17 variants leave `docs/` | **Decided A** (owner 2026-12-09) | cap 39; union counts every file under `docs/` |
| 2 | `experiments-r6.md` stays | **Decided A** (owner 2026-12-09) | — |
| 3 | Registered and read-only `v2/` files | **Decided A, keep 6** (owner 2026-12-09) | final paper README |
| 4 | Research files under the cap | **Settled by the facts, not by an owner answer** | owner counting rule; final paper README |
| 5 | Stale paths in frozen records | **Decided A** (owner 2026-12-09) | cap 39; final paper README |
| 6 | 400 USD study protocol | **Decided A** (owner 2026-12-09) | — |
| 7 | Recorded help text for `p1/RESULTS.md` | **Decided A** (owner 2026-12-09) | — |

## 2. Recount under the cap-39 rule

**Counting rule (owner).** Count every tracked file under `docs/` of any type, root governance and legal files, the
constitution, and test, script and example READMEs. Exclude `specs/`, test fixtures and tool config. Hard cap 39.

**Today, by the same rule** (`git ls-files`):

| Area | Tracked files now |
|---|---:|
| `docs/lab` research-owned (all but `engineering/`) | 1,013 |
| `docs/lab/engineering/` | 1,833 |
| `docs/` other (guides, cli, mcp, mgl, licenses, samples, ...) | 76 |
| Root: `README.md`, `CONTRIBUTING.md`, `CLAUDE.md`, `LICENSE` | 4 |
| Constitution (`.specify/memory/constitution.md`) | 1 |
| READMEs: `tests/` 40, `scripts/README.md`, `scripts/experiments/README.md`, `examples/README.md` | 43 |
| **Total now** | **2,970** |

**After the cut, by area:**

| Area | Kept as separate files | Arithmetic |
|---|---:|---|
| Research final files (recommended answers, README case) | **19** | 11 package files (README list; `deviations.md` and `../songwriter-guide.md` are among them) + `experiments-r6.md` 1 + 4 owner-list `v2/` files + 2 README-listed `v2/` records + 1 study protocol (decision 6 A) |
| Engineering volumes | **9** | the planning case of this packet (range 8-11). Round 8 F43 sets the real number. It includes the one testing volume. |
| Public docs (root governance and legal) | **6** | `README.md`, `CONTRIBUTING.md`, `CLAUDE.md`, `LICENSE`, constitution, `THIRD_PARTY_NOTICES.md` |
| READMEs folded | **0** | 43 READMEs → their text goes into the testing volume, already counted in the 9. The files go. |
| `specs/`, fixtures, tool config | 0 | excluded by the owner's rule |
| **Total** | **34** | 19 + 9 + 6 + 0. Under the cap by 5. |

**The owner's landing of about 32** is the same sum with 17 research files: 17 + 9 + 6 + 0 = **32**. The 17 assumes
the two README-listed `v2/` records are merged into `experiments.md` and deleted (decision 3, option A2).

**Cases:**

| Case | Research | Engineering | Public | READMEs | Total | Fits 39? |
|---|---:|---:|---:|---:|---:|---|
| Low (overrides on decisions 2 C and 3 C) | 12 | 8 | 6 | 0 | **26** | yes |
| Owner landing (3 A2) | 17 | 9 | 6 | 0 | **32** | yes |
| README case (3 A, recommended) | 19 | 9 | 6 | 0 | **34** | yes |
| High (README case, 11 volumes, licence texts and `dependencies.json` stay under `docs/`) | 19 | 11 | 9 | 0 | **39** | at the cap |
| High + 2 generated ledger views under `docs/` | 19 | 11 | 9 | 0 | **41** | **no** |

**What each other option adds** (from the README case, 34):

| Option | Change | New total | Fits 39? |
|---|---:|---:|---|
| 1 B (E17 folder stays in `docs/`, 27 files) | +27 | 61 | no |
| 5 B (keep the 6 named files) | +6 | 40 | no (38 in the owner-landing case) |
| 7 C (keep `p1/RESULTS.md`) | +1 | 35 | yes |
| 6 B (protocol as a section, no own file) | -1 | 33 | yes |
| 3 A2 (merge the two README-listed records) | -2 | 32 | yes |

Notes:
- The two generated ledger views (`reports/feature-evidence.md`, `rounds/round2/owner-review.md`) are required by
  CLAUDE.md and CTest `governance.owner_review`. If they stay under `docs/` they count (+2). Engineering owns that
  choice. It matters only in the high case.
- `songwriter-guide.md` and the Round 8 composer guide may overlap. Merging them would save 1. That is a Round 8 F43
  choice, not a decision here.
- During Round 8, active specs on a feature branch count until the cleanup commit removes them (OD-R8-5).

---

## 3. The decisions

### Decision 1. E17 transition variants

**In plain words.** 27 files of E17 test input sit in `docs/lab/round6/e17-transition-variants/`. Should they move to
`tests/fixtures/` after the paid runs?

**Status.** Open. The cap makes option B unworkable: the union counts all 27 files, and 34 + 27 = 61.

**Options.**

| Option | Deletes | Keeps | Moves or merges |
|---|---|---|---|
| **A. After the RC1 runs and X06, move the 24 `.mgl` files, `manifest.sha256` and `.gitattributes` unchanged to `tests/fixtures/`; check the manifest; fold the folder's README text into the testing volume; delete the docs copy (Recommended)** | 27 docs files | the bytes under `tests/fixtures/` (fixtures, not counted) | engineering repoints 2 readers |
| B. Keep them in `docs/` for good | nothing | 27 counted files | nothing. Breaks the cap. |
| C. Delete with no move | 27 files | git history only | nothing. E17 can no longer be replayed. |

**New facts.** `manifest.sha256` hashes the 24 `.mgl` files only, not the README. Folding the README text does not
break the manifest. Under the owner's rule a README moved into `tests/` still counts, so it is folded, not moved.

**What breaks.** `tools/evidence/entries/e17.cpp` line 48 (`kVariantDir`) reads the folder at run time; a move before
the last E17 run breaks the run. `tests/r6/e17/test_e17.py` lines 126 and 195 build a planted copy at that path. Under
A both are repointed in Round 8. The 2026-12-06 E17 rows of `v2/deviation-log.md` stay true by commit SHA (decision 5).

**Earliest.** After the RC1 runs (Sat 2026-12-12 23:59 EST) and after X06.

### Decision 2. `docs/lab/round6/experiments-r6.md`

**In plain words.** The Round 6 registration file is frozen and read by about 50 files. Does it stay where it is for
good?

**Status.** Open, as a confirmation. The cap gives no reason to move it: it costs 1 file and the total is 34.

**Options.**

| Option | Deletes | Keeps | Moves or merges |
|---|---|---|---|
| **A. Stay in place for good, unchanged (Recommended)** | nothing | 1 counted file | nothing |
| B. Move after X06 | the old path | the bytes | `repath.cpp` change, about 50 readers repointed, new MG id |
| C. Merge into `paper/experiments.md` and delete | 1 file | nothing | breaks every entry hash check |

**Risks.** It is in `kRegistrationFixed` and `kRegistrationWords`. `scripts/experiments/frozen.json` hashes its 42
entries. B and C need the owner's words against the never-delete rule. The final paper README lists it as read-only.

**What breaks.** Under A, nothing. Under B or C: `tools/evidence/` (experiments, freeze, registry, reproduce),
`tools/ledger/repath.cpp` and `round.cpp`, four `tools/repo_check/checks/` files, `scripts/experiments/freeze.py`,
the registry JSONs, many `tests/evidence/` and `tests/r6/` files, a frozen MG-649 record and `src/cli/studio_stats_power.cpp`.

**Earliest.** A: now. B or C: Round 8, after X06.

### Decision 3. Registered and read-only files in `docs/lab/paper/v2/`

**In plain words.** `v2/` has 20 tracked files. Four are on the owner's never-delete list. The final paper README
also marks two more as read-only. Which `v2/` files stay, and the rest merge and go?

**Status.** Open. New sub-question: keep 6 (as the final README says) or 4 (as the first packet assumed).

**Options.**

| Option | Deletes | Keeps | Count effect |
|---|---|---|---|
| **A. Keep 6 unchanged: the 4 owner-list files plus `paid-supplement-row-draft.md` and `rp031-stage1-commands.md`; merge and delete the other 14 (Recommended)** | 14 `v2/` files, after their readers move | 6 files | research 19, total 34 |
| A2. Keep the 4 owner-list files; quote the two README-listed records with their sha256 in `experiments.md`, then delete them and the other 14 | 16 | 4 | research 17, total 32 |
| B. As A2, and merge `v2/deviation-log.md` into `deviations.md` after X06 | 17 | 3 | total 31 |
| C. Quote all owner-list files with sha256 and delete them | 20 | none | total 28 |

**Why A.** The final README already lists the 6 as read-only and says none is deleted. The row draft holds text the
owner approved. The commands file was fixed before any paid call and is cited by `v2/rp031-report.md`. Keeping both
costs 2 files and leaves 5 to spare. A2 is safe too: neither file is registered and no code reads them.

**Risks.** B and C delete files on the never-delete list. They need the owner's words against that rule. B also needs
a `repath.cpp` change and changes `tests/r6/process/repath.cmake`. Under A2 the README's read-only table must drop two
rows, and the addendum's note on the commands file then holds.

**What breaks.** Under A or A2, nothing in code. `v2/deviation-log.md` is cited as provenance in
`tools/evidence/entries/e04.cpp`, `e31.cpp`, `e59.cpp` by commit; `deviations.md` is cited in
`src/analysis/metric_registry.cpp`. Of the 14 others, `equivalence-checklist.md`, `reproduction-plan.md` and
`reproduction-rules.md` have test readers and wait for Round 8 under every option.

**Earliest.** After XR-14 and XR-15 cite them, and after X06.

### Decision 4. How the research set fits the cap

**In plain words.** Do the research files count as their own files under the cap, or fold into engineering volumes?

**Status.** **Settled by the facts, not by an owner answer.** The reason to fold them was the Round 8 line "12-14
total". The owner's counting rule replaced it with a hard cap of 39 (PM relay, verbatim: "Also count tool READMEs").
The owner's landing of about 32 is this packet's option A case (17 + 9 + 6). The final paper README keeps the 11
files as their own files. Folding (old option B) would save at most 7 files and is no longer needed. `deviations.md`
could never be folded: it is registered. If the owner wants fewer files, this can be reopened in Round 8 F43.

No owner question.

### Decision 5. Stale paths inside frozen records

**In plain words.** Some frozen records name files the cut deletes. Can those names resolve by commit SHA through a
table in the paper README, with the records left unchanged?

**Status.** Open. The final paper README already reserves a history locator table in its RC1 closeout section. Option
B no longer fits the cap in the README case (34 + 6 = 40).

Paths named inside frozen records, rechecked at b2b39e3dc (each file is still tracked):

| Path to be deleted | Named in |
|---|---|
| `round7/equivalence-review-2026-12-08.md` | `paper/deviations.md`, `v2/deviation-log.md` |
| `round6/prompts.md` | `v2/decision-rules.md`, `tests/fixtures/records/MG-649/holdout-authoring.json` |
| `round6/experiments-path-map.md` | `v2/deviation-log.md`, `experiments-r6.md` |
| `round6/tools/r6_experiments.py` | `experiments-r6.md` |
| `round6/inventory.md` | `tests/fixtures/records/MG-649/holdout-authoring.json` |
| `eng-support/redteam-verification.md` | `v2/deviation-log.md` |

**Options.**

| Option | Deletes | Keeps | Count effect |
|---|---|---|---|
| **A. Locator table in the README's RC1 closeout section: each deleted path, its last commit SHA, and where its content now lives; records unchanged (Recommended)** | the 6 files, when the MAP says | records unchanged | 0 |
| B. Keep the 6 files for good | nothing | 6 more files | +6: total 40, over the cap (38 in the owner-landing case) |
| C. Edit the records to point at the new homes | the 6 files | nothing | 0, but not allowed |

**New facts.** The addendum's deletes also leave pointers in the same table. The table will hold more than the 6 rows
above. That costs no extra file.

**Risks.** C edits frozen and registered files and a pinned record. It breaks the `repath` registration checks
(`tests/r6/process/repath.cmake`), the frozen entry hashes, the MG-649 pin in `tests/fixtures/pins-manifest.json` and
the holdout-seal check. Under A the table must be written and checked before the first named file is deleted.

**Earliest.** Before any file those records name is deleted.

### Decision 6. The 400 USD study protocol

**In plain words.** When the new study protocol is registered, is it its own frozen file, or a frozen section of
`paper/candidate-studies.md`?

**Status.** Open. The final README lists 11 files; the protocol would be a 12th, read-only file beside the records.

**Options.**

| Option | Deletes | Keeps | Count effect |
|---|---|---|---|
| **A. Its own file (for example `paper/study-protocol.md`), frozen by sha256 at registration (Recommended)** | `rev14-new-study-protocol-draft.md` and `s9-s11-protocol-clauses.md` once merged | +1 file | included in the 34 |
| B. A frozen section of `candidate-studies.md` | the drafts | no new file | -1: total 33 |

**Risks.** Under B every later edit to `candidate-studies.md` risks the section hash, and a section hash needs a new
checker. Under A a whole-file hash works with existing tools. If the pin file is named `*frozen.json`, `repath.cpp`
adds the pin and the protocol to the registration list by itself.

**What breaks.** Nothing. No code reads the drafts or `candidate-studies.md`.

**Earliest.** At that study's registration.

### Decision 7. Recorded help text that names `docs/lab/p1/RESULTS.md`

**In plain words.** When `p1/RESULTS.md` is merged and deleted, is the `studio corpus` default and its recorded help
text updated, or left pointing at a missing file?

**Status.** Open. Readers rechecked at b2b39e3dc; unchanged.

**Options.**

| Option | Deletes | Keeps | Count effect |
|---|---|---|---|
| **A. Repoint the default and re-record `help.json` in Round 8, in one change (Recommended)** | `p1/RESULTS.md` after the move | nothing extra | 0 |
| B. Keep the old default as a dead string | `p1/RESULTS.md` | old help text | 0 |
| C. Keep `p1/RESULTS.md` in place | nothing | +1 file | +1: total 35 |

**What breaks.** `src/cli/studio_corpus.cpp` line 307 (default and help text); `scripts/experiments/corpus.py` line
757 (`P1_FILE`); `tests/evidence/entries/m9/real/help.json` line 23947 (recorded help, read by
`research.r7_equiv_e06`, which compares selected fields; engineering should confirm). `tests/fixtures/mgl/lint/README.md`
cites the file; under the owner's rule that README folds into the testing volume, so the citation moves with it.

**Earliest.** Round 8.

---

## 4. Owner questions (one block per open decision)

Each block stands alone. The recommended option is first.

> **Q1. E17 test inputs (decision 1).** E17's 27 input files sit under `docs/lab/round6/e17-transition-variants/`.
> Under your counting rule all 27 count, so keeping them there would put the total at about 61, over the cap of 39.
> E17 reads the folder at run time, so nothing moves before the paid runs end (Sat Dec 12 23:59 EST) and X06.
> - **A (recommended):** after X06, move the 24 plans, `manifest.sha256` and `.gitattributes` unchanged to
>   `tests/fixtures/`, check the manifest, fold the folder's README into the testing volume, delete the docs copy.
>   Engineering repoints 2 readers in Round 8.
> - C: delete with no move. E17 can no longer be replayed.
> - B: keep them in `docs/`. Breaks the cap.
>
> Answer: A, C, B or park (park keeps them in `docs/` until X06).

> **Q2. Round 6 registration file (decision 2).** `docs/lab/round6/experiments-r6.md` is frozen, registered and read
> by about 50 files. It costs 1 file under the cap; the planned total is 34.
> - **A (recommended):** it stays at its path, unchanged, for good.
> - B: move it after X06. Needs a `repath.cpp` change, about 50 readers repointed and your words against the
>   never-delete rule.
> - C: merge it into `paper/experiments.md` and delete it. Breaks every entry hash check; needs the same words.
>
> Answer: A, B, C or park (park keeps it in place).

> **Q3. Read-only files in `paper/v2/` (decision 3).** `paper/v2/` has 20 files. Four are on your never-delete list
> (`deviation-log.md`, `decision-rules.md`, `rp031-protocol.md`, `paid-supplement-draft.md`). The final paper README
> also keeps two more read-only: `paid-supplement-row-draft.md` (registration row text you approved) and
> `rp031-stage1-commands.md` (fixed before any paid call). Neither is registered and no code reads them.
> - **A (recommended):** keep all six unchanged; merge and delete the other 14. Planned total 34.
> - A2: keep the four; quote the two others with their sha256 in `paper/experiments.md`, then delete them. Total 32.
> - B: as A2, and merge `deviation-log.md` into `deviations.md` after X06. Needs your words against the never-delete
>   rule and a `repath.cpp` change. Total 31.
> - C: quote all four with sha256 and delete them. Needs the same words. Total 28.
>
> Answer: A, A2, B, C or park (park keeps all six).

> **Q5. Old paths named in frozen records (decision 5).** Six files the cut deletes are named inside frozen records
> (the two deviation logs, `experiments-r6.md`, `v2/decision-rules.md`, a pinned MG-649 record). Those records cannot
> be edited.
> - **A (recommended):** a locator table in the paper README's RC1 closeout section gives each deleted path, its last
>   commit SHA and where its content now lives. Records stay unchanged. No extra file.
> - B: keep the six files for good. Total 40, over the cap.
> - C: edit the records. Not allowed: it breaks registration checks, entry hashes and a pinned record.
>
> Answer: A, B or park (park keeps the six files until you answer).

> **Q6. The 400 USD study protocol (decision 6).** When the new study is registered, its protocol must be frozen.
> - **A (recommended):** its own file (for example `paper/study-protocol.md`), frozen by sha256. +1 file; it is in the
>   planned 34.
> - B: a frozen section of `paper/candidate-studies.md`. Saves 1 file, but later edits risk the hash and a new
>   section-hash checker is needed.
>
> Answer: A, B or park (park means A at registration).

> **Q7. Help text that names `docs/lab/p1/RESULTS.md` (decision 7).** `studio corpus` uses that file as a default
> input, and a recorded help capture names it. The file is merged and deleted in the cut.
> - **A (recommended):** in Round 8, repoint the default and re-record `help.json` in the same change. No extra file.
> - B: delete the file and leave the default as a dead string. The command must then fail clearly without `--p1`.
> - C: keep `p1/RESULTS.md`. +1 file, total 35.
>
> Answer: A, B, C or park (park keeps the file).

## 5. Answer sheet

| # | Question | Recommended | Other options | Count effect vs 34 | Registered path involved | Blocked options | Earliest | Default if parked | Status |
|---|---|---|---|---|---|---|---|---|---|
| — | Counting rule | — | — | — | — | — | — | — | Settled: owner, "Also count tool READMEs" (PM relay) |
| 1 | E17 variants leave docs? | A: move to `tests/fixtures/`, fold README | C delete; B keep | B +27 | no | B (cap) | after RC1 runs and X06 | stay in docs | decided A (owner 2026-12-09, "Accept all recommended") |
| 2 | `experiments-r6.md` stays? | A: stays for good | B move; C merge | 0 | yes | B, C (owner words) | A now | stays | decided A (owner 2026-12-09, "Accept all recommended") |
| 3 | Read-only `v2/` files? | A: keep 6 | A2 keep 4; B; C | A2 -2; B -3; C -6 | yes (deviation-log, deviations.md) | B, C (owner words) | after XR-14/15 and X06 | keep 6 | decided A (owner 2026-12-09, "Accept all recommended") |
| 4 | Research files under the cap? | A: own files | — | — | yes (`deviations.md`) | — | — | — | Settled by the facts |
| 5 | Stale paths in frozen records? | A: locator table | B keep 6; C edit | B +6 | yes | B (cap), C | before the first named delete | keep the 6 | decided A (owner 2026-12-09, "Accept all recommended") |
| 6 | Study protocol? | A: own frozen file | B section | B -1 | becomes registered if pinned | none | at registration | A | decided A (owner 2026-12-09, "Accept all recommended") |
| 7 | `help.json` default? | A: repoint and re-record | B dead string; C keep | C +1 | no | none | Round 8 | keep `p1/RESULTS.md` | decided A (owner 2026-12-09, "Accept all recommended") |

With every recommended answer: research 19 + engineering volumes 9 + public docs 6 + folded READMEs 0 = **34**, under
the cap of 39 by 5.

Decision record: the owner's words verbatim, with the EST time, relayed by the PM, go into MAP section 4 (XR-04
acceptance). No file moves or is deleted before its decision.
