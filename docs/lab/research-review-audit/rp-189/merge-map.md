# RP-189: docs/lab inventory and merge plan toward fewer than 40 documents

**Section 3 was replaced on 2026-12-12:** the current list of living documents is in
[lab-dispositions.md](../../idea-inventory/lab-dispositions.md) (22, records counted apart). The rest stands as a dated plan.

Research draft, 2026-12-10 (EST). A plan only: no file was moved, renamed, deleted or edited. Walk commit
`23c675bff2ca2ea24a11fde3973211ce7db58757` (research/paper). File list:
`git ls-files -- docs/lab ':(exclude)docs/lab/engineering/**' ':(exclude,icase)*holdout*'` (tracked files only; the
holdout was never listed, opened or searched). Per-file table: [inventory.tsv](inventory.tsv). Registration list:
[registration-paths.txt](registration-paths.txt).

Owner basis (verbatim, PM relay, 2026-12-10 EST): 18:11 "we need to make sure we have captured all the refacotinrg and
simplification requirements for the code and documentation. the repo needs to be easier to read and understand, it
shouldnt expect an understanding of regex to understand, it should only require english and basic programming skills";
18:19 "Yes, parked records only (Rec.)" (only the parked documentation-system records are protected from "delete, not
archive"; goal fewer than 40 documents); steer §11.10 Q7 "A One manual, honest count (Rec.)".

## 1. Honest counts today

| Count | Number |
|---|---:|
| Tracked files under `docs/lab/` outside `docs/lab/engineering/` | **1,422** |
| of which `.md` pages | **731** (590 research-owned) |
| of which other files (data, scripts, songs, MIDI) | 691 |
| Protected files (registered 3, frozen or hash-pinned 46, parked 1) | **50** |
| Owner: research / engineering / shared / owner | 1,236 / 181 / 3 / 2 |
| Class: data / dated-record / living / frozen / generated / registered / parked | 648 / 489 / 225 / 46 / 10 / 3 / 1 |

Briefs and the allocation said "687 .md today" (an earlier commit); this walk counts 731 `.md` files because research
records were added on 2026-12-10. Spec folders under `specs/` are not in this count and not in the 40 (one-home rule,
owner 2026-12-10 15:14 EST: spec files stay only in `specs/NNN-…`; nothing here copies or mirrors them).

## 2. Actions

| Action | Files | Meaning |
|---|---:|---|
| keep | 10 | the file is itself one of research's topic files |
| keep-protected | 11 | registered, frozen record or parked: never merged, edited or deleted by a wave |
| merge | 949 | content goes into the target topic in a consolidation wave (RP-223); the file then retires after X06 (RP-194) |
| retire-after-X06 | 267 | no content moves (or the numbers are already in a topic); history stays in git |
| engineering-decides | 183 | engineering-owned files under docs/lab; engineering's MG-1099 map decides |
| owner-decides | 2 | `owner/` notes |

Of the 267 retirements, 39 are the a9 Q10-Q14 hash-pinned working files (`artifact-manifest.json`, `exp/*`,
`archive/reread-audit/` pins). They retire only after X06 plus an explicit amendment, with their bytes kept at a named
commit (a9 §2.1). They are not merged or edited before then.

107 rows have code readers (a file under `src/`, `tools/`, `tests/`, `scripts/`, `cmake/` or `.github/` names them);
55 of these are merge or retire rows. A wave must skip such a row until engineering has moved its readers (a9's "after
readers move"). Reader counts are a lower bound: links written as `../x.md` that do not repeat a folder name are not
always found.

## 3. The 19 research files after the cut

| # | File | Kind |
|---|---|---|
| T1 | `docs/lab/paper/README.md` | topic (also the closeout record and history locator table) |
| T2 | `docs/lab/paper/manuscript.md` | topic |
| T3 | `docs/lab/paper/technical-report.md` | topic |
| T4 | `docs/lab/paper/assertionoutline.md` | topic |
| T5 | `docs/lab/paper/experiments.md` | topic |
| T6 | `docs/lab/paper/deviations.md` | topic and registration file (appended rows only) |
| T7 | `docs/lab/paper/SOURCES.md` (to become `sources.md`, a9 open question 9) | topic |
| T8 | `docs/lab/paper/reviews.md` | topic |
| T9 | `docs/lab/paper/candidate-studies.md` | topic |
| T10 | `docs/lab/paper/findings-backlog.md` | topic |
| T11 | `docs/lab/songwriter-guide.md` | topic |
| R1 | `docs/lab/round6/experiments-r6.md` | record (registration) |
| R2 | `docs/lab/paper/v2/deviation-log.md` | record (registration) |
| R3 | `docs/lab/paper/v2/decision-rules.md` | record (sha256-frozen) |
| R4 | `docs/lab/paper/v2/rp031-protocol.md` | record |
| R5 | `docs/lab/paper/v2/paid-supplement-draft.md` | record |
| R6 | `docs/lab/paper/v2/paid-supplement-row-draft.md` | record |
| R7 | `docs/lab/paper/v2/rp031-stage1-commands.md` | record |
| R8 | `docs/lab/paper/preregistration.json` | record (a9 open question 1: may give way to the 400 USD study protocol) |

**Total.** Research 19 + engineering volumes 9 + public root documents 6 = **34**, under the cap of 39 and the goal of
fewer than 40 (2026-12-09 decision packet §2, "Accept all recommended"; engineering's 9 is that packet's planning
case, and engineering's MG-1099 map sets the real number). This feature counts only research's side.

Two more files are protected but not among the 19:

- `docs/lab/paper/v2/reproduction-rules.md` (a9 Q15): read and hashed by `mg_evidence reproduce`; target T9 once its
  readers move (a9 open question 4). Until then it stays as is.
- `docs/lab/process/documentation-modernization.md`: the parked documentation-system record (DOCMOD and DM lists), kept
  under owner 18:19. The other parked records, steer §11.10 and the DV list, live in `docs/lab/engineering/steer.md`
  (engineering-owned, outside this inventory) and are kept the same way. The parked Sphinx manual starts after the next
  release candidate; nothing here deletes or archives these records.

## 4. Folder rules (outside `docs/lab/paper/`)

`docs/lab/paper/` follows the a9 map file by file (a9 §3; all 562 files matched an a9 rule, none needed a new target).
Everything else follows these rules (first match wins):

| Files | Target | Action |
|---|---|---|
| `round6/experiments-r6.md` | R1 | keep-protected |
| `round6/round6-plan.md`, `prompts.md`, `power-recheck.md`, `experiments-path-map.md`, `inventory.md` | T5 | merge |
| `round6/paper-code-mismatches.md` | T10 | merge |
| `round6/ledger*.json`, `round6/tools/**` (C++ port) | none | retire after X06 |
| `round6/e17-transition-variants/**` | T5 | numbers in T5; files retire after X06 (code readers: tests read `main-01.mgl`, so readers move first) |
| `round7/study-draft.md` | T9 | merge |
| other `round7/**`, `round8/**` | T8 | merge (dated records) |
| `research-review.md` | T8 | merge |
| `research-review-audit/rev01-*` | T7 | merge |
| `research-review-audit/rev02-fixes-*`, `rev08-toulmin.json` | T4 | merge |
| `research-review-audit/rulings-*` | T5 | merge (run decisions cited by deviations) |
| `research-review-audit/x06-research-closeout-checklist.md` | T1 | merge |
| other `research-review-audit/**` | T8 | merge (`.md`); data files retire after X06 |
| top-level notes | PLAN §6.2 | `engine-cookbook.md`, `production-strategy.md` to T11; `ai-songwriting-agenda.md` to T9; `mcp-trial.md` to T3; `engineering-plan.md` to T10; `clean.md` to T8; `literature-llm-composition.md`, `pipeline-map.md`, `keep_songs.py` retire |
| `songs/`, `songs2/`, `ep-pilot/`, `prompt-kit/`, `cookbook/` | T11 | prose merges; scripts, MGL and MIDI retire after X06 (several `ep-pilot/*.mgl` have test readers) |
| `params/`, `mg621-sentence/` | T3 | prose merges; scripts and data retire |
| `p1/` | T5 | prose merges; script retires |
| `process/documentation-modernization.md` | parked | keep-protected |
| `process/cleanup-2026-12/**` | T8 | dated records |
| other `process/**`, `macos.md`, `eng-support/`, `cycles/`, `reference/`, `design/`, `catalog/`, `agents/`, `promoted.json` | engineering | engineering decides |
| `README.md` (lab index), `.gitignore` | engineering | shared; engineering decides |
| `owner/**` | owner | owner decides |

Every research-owned Python script (`.py`) has target none and retires after X06: a script is never a topic (its
numbers or method, where needed, are already in a topic).

## 5. Checks

- Rows = listing count: 1,422 = 1,422.
- Every row has a target and an action (0 empty).
- Protected files in a merge list: **0**. No registered or parked row has any action other than keep-protected; frozen
  rows are keep-protected except the 39 a9 Q10-Q14 files, which retire only after X06 plus an amendment.
- Registration paths: the rule of `tools/ledger/repath.cpp` gives 25 paths on the walk commit (6 fixed, 8 more
  `*frozen.json`, 11 named inside them, counting object keys as the code does), the same 25 as the 2026-12-09 decision
  packet. The name-word rule refuses 10 more planted copies under `tests/`, for 35 in all. Briefs quote 23; the
  difference is reported here, not forced. Three of the 25 are in this inventory's scope (`round6/experiments-r6.md`,
  `paper/deviations.md`, `paper/v2/deviation-log.md`); none is in any merge or retire list.
- 47 files have no reader at all (no code or document names them).

## 6. reviews.md open items 21 and 22

- **Item 22** (placement of inputs outside the split map: `novelty-matrix.md`, `baseline.md`, `exp/x8-results.md`,
  `v2/*`): **closed by this map.** `novelty-matrix.md`, `baseline.md` and `exp/x8-results.md` go to T3; the `v2/` files
  go to T1 (`README.md`), T2 (`narrative-plan.md`, `sections-5-7-draft.md`, `limitations-prerun.md`), T3
  (`regrade-worksheet.*`), T5 (`equivalence-checklist.md`, `reproduction-C.md`, `rp031-report.md`), T8
  (`factcheck-brief.md`, `redteam-brief.md`), T9 (`reproduction-plan.md`); `placeholders.md` retires; the records stay
  (R2-R7) and `reproduction-rules.md` stays protected.
- **Item 21** (owner adds the RP-001 PDF): **carried**, still waiting on the owner; nothing in this map changes it.
- The one-line status update in `reviews.md` §6 is left to the next consolidation wave (RP-223); this feature edits no
  document.

## 7. For RP-233 and later waves

- RP-233 uses `inventory.tsv` (same walk commit) as its file list and the `class` and `protected_reason` columns as its
  file-level classes, with no second walk.
- RP-223 waves take `merge` rows by target, skip rows with code readers until engineering moves them, and never touch a
  keep-protected row. RP-194 deletes only after X06 and per-path owner approval.
