# Count record 1: documentation count and dispositions (MG-1099 pilot, applied to nothing)

- Commit: 597bcf91886d61584134c2e1132257e5e3b81704 (`origin/round8/integ` when the pilot started, 2026-12-10)
- Rule: [contracts/counting-rule.md](contracts/counting-rule.md) version 1
- Procedure: [quickstart.md](quickstart.md) (git objects only; no working-tree walk; nothing under `out/` read)
- Lists: [disposition-list.tsv](disposition-list.tsv) (3,443 rows), [spec-folders.tsv](spec-folders.tsv) (1,143 rows)
- TSV sha256 (LF bytes as committed): section 7; quickstart steps 1-3 reproduce both files byte for byte (checked 2026-12-10)

**Nothing in this record has been applied.** No document was deleted, moved, renamed, retired or edited. Every
"merge" or "retire" below is a proposal; it can be applied only after X06, after its readers are migrated, in a small
wave, with the owner's approval for that path. Spec folders additionally need the Q6 amendment and signed waves.
Registration and deviation files, frozen records, pinned documents, gated specs, the paper and `docs/lab/pdf` are
keep untouched in every case.

## 1. Headline

| Measure | Files |
|---|---:|
| **Owner rule (2026-12-09, "Also count tool READMEs")** | **2,898** |
| Spec-inclusive master-plan union (adds 10,638 spec files) | 13,536 |
| Out of count (in scope, excluded by rule) | 545 |
| Unknown (R99) | 0 (count complete) |
| Cap | 39 |

Out of count: 507 test inputs under `tests/`, 4 CI and tool data files, 8 test inputs carrying registration names
(also keep untouched), 26 `.claude`/`.specify` tool-config files.

## 2. Owner-rule count by area and by class

| Area | Files |
|---|---:|
| `docs/lab/engineering/` | 1,842 |
| rest of `docs/lab/` | 927 |
| public `docs/` (outside `docs/lab`) | 76 |
| test READMEs (`README*`, `SOURCE*` under `tests/`) | 45 |
| root (`README.md`, `CONTRIBUTING.md`, `CLAUDE.md`, `LICENSE`), constitution, `scripts/` and `examples/` READMEs | 8 |
| **Total** | **2,898** |

| Rule and class | Disposition | Files |
|---|---|---:|
| R03 registration | keep untouched | 8 |
| R04 frozen record | keep untouched | 25 |
| R05 paper | keep untouched | 553 |
| R06 legal | keep untouched | 5 |
| R08 record evidence (ledger-cited) | keep untouched | 122 |
| R09 pinned RC1 run input | keep untouched | 58 |
| R10 governance | keep | 4 |
| R11 steering (`steer.md`) | keep | 1 |
| R12 test prose | keep | 45 |
| R14 tool prose | keep | 3 |
| R15 generated | generated | 164 |
| R16 machine-read (live reader) | keep | 1,491 |
| R17a config / R17b plan-cited | keep | 1 / 25 |
| R18 public data / public reference | keep / merge into MG-1100 reference | 5 / 2 |
| R19 closed-round history | retire | 274 |
| R20 Round 8 planning notes (the plan and master plan are ledger-cited, R08) | merge into MG-1100 engineering guide | 3 |
| R21 Round 6 evidence | retire | 1 |
| R22 engineering guide / record | merge into MG-1100 engineering guide / retire | 1 / 10 |
| R23 agent runbooks / steering history | merge into CLAUDE.md / retire | 5 / 4 |
| R25 lab reference | merge into MG-1100 reference | 9 |
| R26 composer guidance / lab README | merge into MG-1100 composer guide / research guide | 18 / 1 |
| R27 research history | retire (research to confirm) | 60 |

By disposition: keep untouched 771, keep 1,575, generated 164, merge 39 (CLAUDE.md 5, MG-1100 composer guide 18,
reference 11, engineering guide 4, research guide 1), retire 349.

By owner: engineering 1,963; research 632 protected plus 295 proposals for research to confirm; owner 7; PM 1.

## 3. Steer 11.10 Q7 measures

- No canonical manual tree exists yet, so "standalone maintained prose outside the manual" equals all in-count
  prose-like files: **1,012** (`.md`, `.markdown`, `.rst`, `.adoc`, `.txt`, licence names).
- Of these, 249 are protected and 164 carry a generated marker; 599 are ordinary maintained prose.
- Total tracked files at the commit: see `git ls-tree -r` (the in-scope set is 14,081 paths).
- Spec folders: 1,143 (931 gated pass, 152 research `rp-*`, 57 pending, 3 blocked), 10,638 files.

## 4. Navigation and steering duplicate groups (R8F43-AC06)

| Group | Paths | Proposed canonical | History kept | Loss blocker |
|---|---|---|---|---|
| Role runbooks | `docs/lab/agents/{README,build-engineer,engineering-lead,project-manager,research-lead}.md` | CLAUDE.md role sections | git history; CLAUDE.md cites the commit | none found; the research-lead runbook carries research rules that CLAUDE.md's research section must absorb first |
| Repository navigation | `README.md`, `docs/README.md`, `docs/lab/README.md`, `docs/lab/reference/README.md` (generated) | `README.md` (first-song entry) plus the MG-1100 research guide for lab navigation | git history | `docs/lab/reference/README.md` is generated; its generator must stop first |
| Steering and plans | `docs/lab/engineering/steer.md`, `round8-master-plan.md`, `round8-plan.md`, `autocreator.md`, `rounds/post-experiments-sweep.md` | `steer.md` until X06, then CLAUDE.md (operative rules) and the ledger (scope) | git history; the ledger's records | `round8-plan.md`, `round8-master-plan.md` and `autocreator.md` are ledger-cited (R08, keep untouched); `post-experiments-sweep.md` retires only after the sweep closes |
| Spec Kit process | `docs/lab/process/speckit.md` (live reader), CLAUDE.md "Spec Kit" section | CLAUDE.md | git history | reader must move first |
| Earlier documentation inventories | `docs/lab/process/cleanup-2026-12/docs-inventory.md`, `docs/lab/process/documentation-modernization.md`, research's `doc-count-40.md` and MAP (research/paper) | this count record (engineering rows) and research's MAP (research rows) | git history | none |

## 5. Projection and the gap to 39 (unapplied; record 1 as first written, superseded by section 9 for the owner's answers)

| Step (each would need X06 and per-path owner approval) | Owner-rule files |
|---|---:|
| Now | 2,898 |
| P0: apply every proposed disposition (349 retired, 39 merged into 4 new MG-1100 documents plus CLAUDE.md) | about 2,514 |
| P1: P0 plus relocating the 1,350 non-prose "keep" machine resources (register JSON, schemas, songs, data) out of `docs/` after reader migration | about 1,164 |
| Left in P1: 771 protected, 225 kept prose with readers or roles, 164 generated, 4 new MG-1100 documents | |
| **Gap to 39 after P1** | **about 1,125** |

The cap is not reachable from this pilot's dispositions. Owner decisions that would close the gap (none taken here):

1. **Protected files and the count.** 771 protected files count under the owner rule (553 paper, 122 ledger-cited,
   58 pinned run inputs, 25 frozen records, 8 registration, 5 legal). Either they are counted and moved out of
   `docs/` by an amendment after X06, or the rule reports them as a separate protected count (steer 11.10 Q7 already
   asks for protected counts to be reported separately).
2. **The paper.** The PM steer keeps all 553 paper files untouched; research's owner-approved decision packet
   (research/paper) merges them into 11 topic files plus 8 read-only records. The two must be reconciled before any
   paper row changes; the owner decides, through the PM, with research's view.
3. **Generated files.** 164 generated files count until their generators write outside `docs/` (master plan: no
   generated-file loophole).
4. **Kept prose with readers.** 171 prose files are read by code or tests; each needs its reader moved (MG-1018 and
   the other F02 work) before it can merge or retire.
5. **Test READMEs.** 45 count under the owner rule; the owner's option 2 folds them into one testing volume (MG-1100).

Research's packet case (34 planned, about 32 landed) assumes all five are resolved in favour of the cut.

## 6. Paths cited but not tracked at the commit

17 paths named by the Round 8 plan files or `steer.md` are not tracked at 597bcf918 (research and backlog files on
`research/paper` and `chore/r8-living-backlog`, for example `docs/lab/research-review-audit/rev10-round8-handoff.md`
and `docs/lab/engineering/backlog.md`). They add to the count when merged and need rows in the next record.

## 7. Integrity

- `disposition-list.tsv` sha256 (LF, as committed): ca5f7451cac0abac24e0ecd945a0b86817cc5599904fb5e96c144b3005b463f5
- `spec-folders.tsv` sha256 (LF, as committed): 064335207c2aca8b122594ba5d09c3246697234e7ca5d6880b647ed90db9a5ab
- Invariants I1-I6 of the contract hold for version 1 (I4: 0 unknown).

## 8. Owner answers to the section 5 decisions (2026-12-10, PM session, 09:26 EST, verbatim)

| # | Decision (section 5) | Owner's words | Effect on this record |
|---|---|---|---|
| 1 | 771 protected files | "Count them" | They stay in the count. They leave it only by a fold after X06 under CLAUDE.md's historical-record rule and an explicit amendment (section 10, 11). Registration files are not folded. |
| 2 | 553 paper files | "researches merge plan, but dont lose the assertion outline" | Research's merge plan governs the paper (and every research-owned row, FR-014). The AssertionOutline must survive complete (section 12, ids D0-D7). |
| 3 | 164 generated files | "Count after fixing (Recommended)" | Generators write outside `docs/`, then count. |
| 4 | 171 code- or test-read prose files | "Count after fixing (Recommended)" | Readers move first; machine-read text becomes a resource outside `docs/`, human prose merges into the manual; then count. |
| 5 | 45 test READMEs | "Count after fixing (Recommended)" | Folded into one manual testing volume; then count. |

The answers change no rule and no row: sections 1-4 and 7 (commit 597bcf918, rule version 1, both TSV hashes) stand
as recorded. Nothing has been applied. Two corrections to section 5's wording, found while projecting:
`docs/lab/songwriter-guide.md` is an R16 row (live reader), not a merge row, and research keeps it as paper file 11;
`docs/lab/engineering/reports/feature-evidence.md` is an R08 row (ledger-cited) although it is also a generated
ledger view, while `rounds/round2/owner-review.md` is the R15 one.

## 9. Projection under the owner's answers (unapplied)

Research's figures are from `origin/research/paper`: the paper-side merge map
`docs/lab/research-review-audit/agents-1210/a9-paper-merge-map.md` and rulings section 26 of
`rulings-2026-12-10.md` (both at e34ec8af3; map checked at 549c5d1ad), and `doc-cut-decision-packet.md` for the
engineering and public figures. The map gives every one of the **562** tracked files under `docs/lab/paper` one
target: 527 merge into the 10 in-folder topic files, 7 stay as byte-preserved records, 28 are deleted with history in
git. Research's final set is **19**: 11 topic files (`README.md`, `manuscript.md`, `technical-report.md`,
`assertionoutline.md`, `experiments.md`, `deviations.md` (topic 6, registration path, append-only), `sources.md`,
`reviews.md`, `candidate-studies.md`, `findings-backlog.md`, `../songwriter-guide.md`) and 8 records
(`../round6/experiments-r6.md`, `v2/deviation-log.md`, `v2/decision-rules.md`, `v2/rp031-protocol.md`,
`v2/paid-supplement-draft.md`, `v2/paid-supplement-row-draft.md`, `v2/rp031-stage1-commands.md`,
`preregistration.json`; the 400 USD study protocol takes the 8th slot when written and `preregistration.json` then
leaves after X06 with its bytes at a named commit, rulings 26.1). `assertionoutline.md` is kept whole as it stands
(20 claims, 80 reasons, evidence lines); any change of its shape is a separate owner decision (rulings 26.8).
Engineering volumes **9** (planning case, range 8-11), public **6**. Research's total of 34 leaves out the 5
engineering registration files below. A second research map, for research files outside `docs/lab/paper` (the other
`docs/lab` research folders), is still to come (rulings 26.6): **placeholder**, its rows feed steps 3, 5 and 8 below
and leave the 19 unchanged.

Record 1 (597bcf918) holds 555 paths under `docs/lab/paper` (553 R05 plus the 2 R03 deviation logs); research's map
counts 562 at 549c5d1ad, so 7 paper files were added after record 1. They add 7 when merged and research's map removes
them again, so the end total does not change; the next count record (on the merge commit) carries them.

| Step | Group (rows of record 1) | Arithmetic | Total | Earliest |
|---|---|---|---:|---|
| 0 | now | | **2,898** | |
| 1 | generated (R15) moved out: generators write outside `docs/` | 2,898 - 164 | 2,734 | Round 8 on main; `owner-review.md` needs the CLAUDE.md amendment (section 11 b) |
| 2 | non-prose machine resources moved out after readers move (R16 other 1,320, R17b other 24, R18 data 5, R17a 1) | 2,734 - 1,350 | 1,384 | Round 8 on main, per reader migration |
| 3 | code- or test-read prose (R16 prose 171) moved out after readers move; `songwriter-guide.md` stays as research file 11 | 1,384 - 170 | 1,214 | Round 8 on main for moves; merges into the manual after X06 |
| 4 | test READMEs (R12 45) folded into the manual testing volume; the 3 script and example READMEs (R14) with them (owner 2026-12-09, option 2) | 1,214 - 48 | 1,166 | the files go after X06 |
| 5 | retire (349) and merge (39) rows | 1,166 - 388 | 778 | after X06, per path |
| 6 | `steer.md` (R11, operative rules into CLAUDE.md) and `docs/lab/round8/inventory-review.md` (R17b prose) retired | 778 - 2 | 776 | after X06 and the citing items are recorded |
| 7 | paper by research's merge map (562 -> 19 on research's branch): record 1's 555 paper paths (R05 553, R03 2), `experiments-r6.md` (R03) and `songwriter-guide.md` replaced by research's final set of 19 | 776 - 557 + 19 | 238 | after the experiments end and X06; merges with code readers wait for their Round 8 reader step (section 12, D1-D6); hash-pinned working files go only after X06 plus amendment 11 a |
| 8 | protected fold ("Count them", amendment section 11 a): frozen R04 25, ledger-cited R08 122, pinned R09 58 (E17 variants move unchanged to `tests/fixtures/`, owner 2026-12-09 Q1 A) | 238 - 205 | 33 | after X06 and the amendment |
| 9 | legal: `dependencies.json` moved out after its readers, GFDL and LGPL texts folded into `THIRD_PARTY_NOTICES.md` (owner approval per path) | 33 - 3 | 30 | after X06 |
| 10 | manual volumes written by MG-1100 (research's planning case, testing volume included) | 30 + 9 | **39** | MG-1100 |

Left at step 9 (30): research 19, governance 4 (`README.md`, `CONTRIBUTING.md`, `CLAUDE.md`, constitution), legal 2
(`LICENSE`, `THIRD_PARTY_NOTICES.md`), engineering registration 5 (`rounds/round6/claim-table-rules.md`,
`contracts/order-profiles.md`, `contracts/order-profiles.frozen.json`, `contracts/seam-metrics.md`,
`contracts/seam-metrics.frozen.json`). Check: 19 + 4 + 2 + 5 = 30.

**Is 39 reachable?** Yes, but exactly at the cap with **0 files of headroom**, and only if every one of these holds:

| Condition | If it fails | Who decides |
|---|---:|---|
| MG-1100 writes at most 9 manual files (the Round 8 row says "14 final files") | +1 per extra file (14: total 44) | MG-1100 scope, lead and PM |
| `feature-evidence.md` and `owner-review.md` move out of `docs/` | +2 (41) | owner words (section 11 b); CTest `governance.owner_review` follows |
| licence texts and `dependencies.json` leave `docs/licenses/` | +3 (42) | owner (legal files are owner-owned) |
| every folded protected path resolves (no live pin, no unmigrated reader) | +1 per path left | X06 closeout, readers |
| the 17 cited-but-untracked paths of section 6, and any document added after 597bcf918, get merge or retire rows | +1 per file kept | next count record |

Levers that give headroom (none taken here): fold the 5 engineering registration files (-5; owner words, a
`repath.cpp` change, and only where the moved file is a machine input of a hash check, otherwise it still counts);
research's decision-packet Q3 option A2 (-2, records 6-7 quoted and deleted); merge `songwriter-guide.md` into the composer volume (-1); fewer
manual volumes. So the residual is the sum E + G + L + U, which must stay at most 9: E manual files, G generated
views left in `docs/`, L extra legal files, U protected or cited files left unresolved.

Steer 11.10 Q7 reading (manual pages reported separately): standalone documents outside the manual 30, manual pages
9, protected files kept 8 registration plus the 2 legal files.

## 10. Protected set after X06: what is needed, step by step

1. X06 closeout recorded, the RC1 runs of record and research's last evidence line ended (research's verdict), and the
   freeze and run records final.
2. The owner's amendment (section 11 a) recorded verbatim in CLAUDE.md by the lead.
3. Split the 771 by treatment: registration 8 stay (never folded; 3 are in research's set); legal 5 (2 stay, 3 by
   owner approval, step 9 of section 9); the paper by research's map (ids D0-D6: registration and the 8 records stay, hash-pinned working files fold under this list); fold set 205 (R04 25, R08 122,
   R09 58).
4. Readers first: every reader of a fold path in `src`, `include`, `tools`, `tests`, `cmake`, `scripts`, `.github`
   and the ledger tools is repointed or removed and gated. A check that resolves ledger-cited evidence must read it
   from git objects at the recorded commit, not from the working tree, before any R08 path goes. Pins in
   `tests/fixtures/pins-manifest.json` and the holdout-seal check must still pass.
5. Locator: one table row per fold path (path, last commit SHA, git blob id, sha256 of the bytes, where the content now
   lives), held inside an existing kept document (research rows in the paper README's RC1 closeout section, as
   research's decision 5 A; engineering rows in the engineering manual's history section), so it costs no file.
   Frozen records that name a folded path stay byte-unchanged and resolve through this table.
6. Verifier: a C++ check under `tools/repo_check` (CTest `governance.*`) reads every locator row and confirms the
   blob exists at that commit with that sha256. It passes before the first fold.
7. Archive tag: the owner authorizes it separately; it is created on the last commit holding every fold path and
   pushed only on that authorization.
8. Waves: small signed waves by area, the owner approving each path; each wave on its own commit through a batch gate,
   re-counted as a new count record (never an edit of record 1).
9. Unresolved or live-pinned files stay and count. Registration files move only by separate owner words and a
   `repath.cpp` change under its own id.

## 11. Amendment text that needs the owner's words (text only; CLAUDE.md is not edited by MG-1099)

(a) Protected documentation, to follow the Spec Kit paragraph's rule for historical spec folders:

> Owner amendment 2026-12-NN (<session>, verbatim: "<owner's words>"): protected documentation counts toward the
> 39-document cap (owner 2026-12-10 09:26 EST, PM session: "Count them"). After X06, protected documentation files
> under `docs/` (frozen records, ledger-cited evidence, pinned RC1 run inputs, legal data files, and the paper's
> hash-pinned working files named by research's merge map) may leave the tree
> in signed waves under the same rule as historical spec folders: readers are migrated first; each file's exact
> commit, path and bytes stay preserved and verifiable through a locator table and a check that resolves every row
> from git objects; an archive tag is authorized separately; the owner approves each path; unresolved or live-pinned
> files stay. Registration files (the `tools/ledger/repath.cpp` list including `paper/deviations.md`, every tracked
> `*frozen.json` and the paths those files name) are not covered: they stay at their paths, byte-unchanged, and
> count. The paper follows research's merge map; its 8 records stay byte-unchanged, and `paper/assertionoutline.md` is
> kept whole: every claim, every reason and
> every evidence line it holds before the merge stay, and any change of its shape needs a separate owner decision.

(b) Generated ledger views, replacing the two paths in the header paragraph "After every ledger update regenerate":

> Owner amendment 2026-12-NN (<session>, verbatim: "<owner's words>"): `mg_ledger evidence` and
> `mg_ledger owner-review --write` write their views outside `docs/` (to `<new path>`), and CTest
> `governance.owner_review` checks them there.

## 12. Proposed split of the Round 8 row (recommendation; the lead allocates ids and edits the ledger)

The Round 8 row gives MG-1099 the deletions themselves, so analyze kept it pending. Recommended:

| Id | Scope | Predecessors | Acceptance |
|---|---|---|---|
| **MG-1099** (this) | count record 1, disposition lists, owner answers, projection, protected steps, amendment text, this split; zero files changed outside its folder | none | R8F43-AC06 (the map is the evidence); SC-001..SC-007; branch diff outside the folder empty |
| A: generated outputs out of `docs/` | 164 R15 files plus `feature-evidence.md`: every generator (`cmake/regen_generated.cmake`, `cmake/goldens_update.cmake`, `mg_ledger evidence`, `owner-review`) writes outside `docs/`; generated goldens become test resources | MG-1099, MG-1018; amendment 11 b for the 2 ledger views | recount: 0 generated-marker files under `docs/`; regeneration byte-identical at the new paths; `governance.owner_review` green; no generated prose re-tracked under a data folder without a machine reader (R8F44-AC02 negative) |
| B: reader migration and resource moves | 1,350 non-prose resources and the 170 code-read prose files: readers repointed, machine-read files moved to resource paths, human prose queued for the manual; likely split by area (public `docs/cli`, `docs/mgl`, `docs/mcp`; `docs/lab/reference` and catalogs; engineering register and rounds data) under cycle-time rule 7 | MG-1099, MG-1018, MG-1053, MG-1086, MG-1087 | `git grep` finds no reader of any moved path; recount shows the rows gone from `docs/`; targeted tests and the batch gate green; Windows outputs byte-identical |
| C: test and tool README fold | 45 test READMEs and 3 script/example READMEs folded into the manual testing volume; files removed after X06 | MG-1099, MG-1100 testing volume (or the manual's Wave 0) | 0 `README*`/`SOURCE*`/`NOTES*` prose under `tests/`, `scripts/`, `examples/`; each folded section names its source path and commit; no test reads a README |
| D0: paper merge (research's map) | research performs the merge of research-owned text by its map (562 -> 19; 527 into topics, 7 records, 28 deleted); engineering only lands it through gates once D1-D6 below are done for the files they block; `v2/equivalence-checklist.md` content goes to engineering's testing volume (id C), not topic 5 | X06, research's closing verdict, MG-1099, D1-D6 for the files they block | research's final set present (19); `assertionoutline.md` kept whole (20 claims, 80 reasons, every E-line; census of claim ids, reason ids and evidence keys with locators identical before and after; any reshaping refused without a separate owner decision); the 8 records and `deviations.md` byte-unchanged (append-only rows excepted); hash-pinned working files deleted only after X06 plus amendment 11 a, each with a locator row whose `git show <commit>:<path> \| sha256sum` matches the recorded pin |
| D1: reproduce rules source | `mg_evidence reproduce` reads `v2/reproduction-rules.md` by a fixed path and records its sha256 (`tools/evidence/reproduce_track.h`, `reproduce_track.cpp`); give it a pinned commit-and-sha256 source, update `tests/r6/r7/reproduce_check.py` and the cite-only readers | MG-1099, B | reproduce reports byte-identical rules sha256 before and after on dev fixtures; no reader opens the working-tree path; then the file may merge into topic 3 |
| D2: citations check | the citations check (`scripts/experiments/citations.py`, `tests/r6/paper/citations/test_citations.py`, `governance.r6_citations_*`) reads `tools/integrate.py`'s counting rule, `SOURCES.md`, `sources.json`, `bibliography.bib`, `evidence-register.json` and the `C##`/`review-*.json` files; move the counting rule to its Round 8 C++ home and repoint the check to the merged topic files (`sources.md`, `assertionoutline.md`) or pinned sources; `SOURCES.md` -> `sources.md` as a two-step `git mv` with its readers in the same change | MG-1099, Round 8 C++ citations work | `governance.r6_citations_recount` gives the same counted links before and after; `integrate.py` writes nothing before its 8 outputs merge; no reader of a deleted path remains |
| D3: style-band sources | `tools/repo_check/checks/style_band_sources.cpp` (`governance.r6_style_band_sources`) reads `C13`, `C15`, `C16` JSON; repoint to the merged evidence in `assertionoutline.md` or a pinned commit | MG-1099, D2 | check result identical before and after; no read of `evidence/literature/C*.json` |
| D4: X1 census | `tests/cmake/x1_census.cmake` (`regression.x1_census`) reads `exp/briefs.json` (sha256-pinned) and cites `exp/x12_run.py`; move the input to `tests/fixtures/` unchanged or read it by pinned commit | MG-1099, B | census identical; `briefs.json` sha256 equals the `artifact-manifest.json` pin |
| D5: corpus census | `tests/r6/corpus/corpus_census_check.cpp` reads `exp/x8-results.md` (`kX8`, CC-002 plan counts); repoint to topic 5 or a pinned commit | MG-1099, B | CC-002 counts identical before and after |
| D6: manuscript readers | `tools/evidence/tables.h` (`kManuscriptFile`) and `tests/r6/paper/drift/drift.cpp` (`governance.r6_drift_*`) read `manuscript.md`; its path stays, but appendices A-J move to topic 3, so both readers are re-checked against the rewritten file | MG-1099 | `governance.r6_drift_*` and the tables output pass on the rewritten manuscript; no table source left in a moved appendix |
| D7: research files outside the paper | placeholder for research's second map (rulings 26.6: the other `docs/lab` research folders); scope, readers and acceptance taken from that map when it lands | that map, MG-1099 | to be filled from research's second map |
| E: protected fold after X06 | 205 fold paths and the 3 legal moves, by the steps of section 10, in signed waves | X06 closeout, amendment 11 a, B, D0-D6, MG-1100 (content homes) | locator check green for every folded path; owner approval per path recorded; archive tag only on its separate authorization; registration files byte-unchanged |
| F: retire and merge waves | 349 retire and 39 merge rows, `steer.md`, `inventory-review.md`, and rows for the 17 cited-untracked paths | X06, MG-1100 (merge targets), B where readers exist | owner approval per path; each wave a new count record |
| G: final count check | permanent C++ count check under `tools/repo_check` (planted 40th file fails, unknown class fails, moved or disguised prose counted) and the final recount at or under 39 | A-F, MG-1100 | R8F44-AC01/AC02; final record total at or under 39 |
