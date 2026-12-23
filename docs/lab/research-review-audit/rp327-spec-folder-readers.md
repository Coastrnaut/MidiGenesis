# Who still reads the spec folders? (RP-327) And are the human-only checks named as not observed? (RP-690)

Reading only. Nothing was deleted, moved, built or run from the product.

## The pilot rule, written and committed before the readers of any single folder were looked at

1. Start with the features on `origin/main` whose engineering ledger state is `pass` and whose `spec_path` folder exists there.
2. Drop a feature when its ledger entry has a blocker, or its `real_validation` state is something other than
   `not_applicable` or `pass`, or its notes, divergence or next action say parked, blocked, open, pending or unresolved.
3. Drop a folder when any file in it is pinned by a hash: a SHA-256, SHA-1 or Git blob id of one of its files (with
   either line ending) stands in any file outside `specs/` on either branch; or a line that names the folder has a
   40 to 64 digit hash within three lines of it (the engineering ledger is left out of this second test, because every
   entry there has log hashes); or a frozen or registered record names the folder (file name contains `frozen`,
   `preregistration`, `registration`, `registry`, `experiments-r6`, `claim-table-rules`, `decision-rules`, `deviation`,
   `protected`).
4. Sort what is left by MG number and cut it into five equal parts. In each part take the two folders with the smallest
   SHA-256 of the text `R49:` plus the folder name.

One fault after the rule was committed: the first run missed Markdown links that end in a bracket. The name reader was
repaired and the rule run again. It chose the same ten folders (1,953 passed folders, 1,212 left after steps 2 and 3).

## How the search was done

Names came from git first, for `origin/main` and `origin/research/paper`. Closed and owner-only paths were taken out of
the name lists before any file was opened. Then every file outside `specs/` was searched for four things: a path below
`specs/` (also with a wildcard), the plain name of a spec folder, the ledger field `spec_path`, and the SHA-256, SHA-1 or
Git blob id of any spec file (either line ending). Hashes of the empty file and C++ variables called `specs` were removed.
Programs that build the path in pieces were found by reading the code. Links from one spec folder to another are **not**
in the counts. The full list (branch, kind, effect, file, lines, folders) is `readers.tsv` in the work folder
`MidiGenesis-tmp/research-r/runs-49`, 3,087 rows, SHA-256 `7a05ce0c…`; it is not committed.

Size: 2,253 spec folders on main (1,953 of passed features), 1,470 on the paper branch, 214 research folders (`rp-*`).

## The count: files that read or name a spec folder

A file is counted once, under its worst effect. "By hand" means that no registered test runs it on main today.

| Kind (main) | Fails | Fails when run by hand | Weaker result, no error | Wrong statement | Nothing | All |
|---|---:|---:|---:|---:|---:|---:|
| program | 3 | 10 | 3 | 971 | 22 | 1,009 |
| test | 3 | 3 | 0 | 342 | 58 | 406 |
| CMake (tests included) | 11 | 3 | 2 | 93 | 21 | 130 |
| script | 0 | 0 | 0 | 13 | 5 | 18 |
| frozen record | 0 | 0 | 0 | 3 | 0 | 3 |
| living document | 1 | 0 | 1 | 29 | 11 | 42 |
| history | 1 | 0 | 0 | 80 | 9 | 90 |
| **All, main** | **19** | **16** | **6** | **1,531** | **126** | **1,698** |
| **All, paper branch** | **15** | **10** | **4** | **1,192** | **168** | **1,389** |

Kind and "wrong statement" were set by a program from the path and the line, not one by one by a person. Most wrong
statements are one comment line such as "Contract: specs/…" in a source file (680 passed folders are named that way in
`src/` or `include/`). 803 of the 1,953 passed folders are named only by the engineering ledger or by generated or append
lists. The "fails" and "weaker" files were each read in the code; none was run.

## Readers that fail today if the folder goes (main)

| Reader | Spec folder | Test that fails |
|---|---|---|
| `tools/repo_check/checks/claims_docs.cpp:38-39` | 215 (spec, amendment) | `docs.r6_spec215_soft_tempo` |
| `tests/fixtures/native/mutation_groups.cmake:17` | 978 (wildcard) | `governance.r8_e07_mutation_groups` |
| `tests/governance/CMakeLists.txt:804` | 2765 (wording note) | `backlog.r8_492.ac01`, `backlog.r8_493.ac02` |
| `tests/r6/e14/test_e14.cpp:37` | 777 (contract; feature pending) | `research.r6_e14` |
| `tests/r6/mgl/grammar/fresh_check.cpp:77` | 149 (text grammar) | `governance.r6_mgl_grammar_fresh` |
| `tools/repo_check/checks/research_map_readers.cpp:37` | 1122 (tables; feature pending) | `governance.r8_research_map_readers` |
| `tools/repo_check/checks/interface_index.cpp:343-350,441-446` | 207 folders whose `spec.md` gives rows; 374 folders own rows (these fail once the ledger row is shortened too) | `governance.interface_index` |
| `docs/mgl/README.md:434` | 3790 (link) | `docs.check` |
| `docs/lab/engineering/rounds/round3/handoff.md:149` | 480 (research note) | `governance.handoff` |
| `tests/ledger_cpp/ledger_cases.cmake`, 8 case files, `expected/lint/06-frozen-drift.txt` | 144, 327, 836, 838 copied; 576 folders checked | `governance.ledger_validator`, `governance.r6_ledger_cpp_validate_diff` |

The last row matters most. Those tests start from the ledger of one old commit but look for the folders in the live
checkout, so **any** of 576 passed folders (MG-137 to MG-869) breaks them when it goes. These tests
and the index together hold 822 of the 1,953 passed folders; 1,131 are free of both.

**Fail only when run by hand:** `mg_ledger validate`, `lint --frozen` and `wording` (`tools/ledger/validate.cpp:817-865`,
`commands.cpp:631-687`) for every passed feature from MG-137 on, unless its ledger row is first shortened with
`mg_ledger compact`; no row has been shortened yet. `mg_ledger premerge` (`premerge.cpp:246-340`) calls the deleting branch
stale. Also in `tools/repo_check/checks/`: `freeze_pass.cpp:90` (769),
`handoff_record.cpp:74` (612 to 643), `moved_paths_unread.cpp:38` (1113), `prompt_kit_ab.cpp:23` (625),
`songwriter_guide_ab.cpp:24` (628), `removed_pages.cpp:25-32` (1099, 3459), `song_craft_register.cpp:99` (1099); and
`cmake/docs_count_record.cmake:23` and `tests/repo_check/batches/r8-g12.cmake:8` (1126),
`tests/r6/seams/seam_contract_frozen.cmake:236` (760, 766), `tests/r6/e14/test_e14.py:18` (777), and the hash row
`tests/governance/repo_structure/python_exceptions.tsv:54` with `python_census.tsv:107` (rp-158).

**Weaker result without an error** (the dangerous kind, because nothing turns red): `accessibility_claims.cpp:212` (527 to
541, fewer pages scanned), `contract_options_commands.cpp:101` with `tests/evidence/CMakeLists.txt:595` and
`contract_options_known.txt:5` (fewer contracts), `tests/r6/runner/residual_python.cmake:45` (converted tests count as
pending),
`tools/ledger/reports.cpp:573` (link dropped).

**Hash pins of spec files, off limits:** 18 wording notes in `.autonomy/ledger.json`;
`tests/mgl/chart_analysis_check.cpp:389` (3637); `docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md:104`
(728); `tests/fixtures/pins-manifest.json:7457` and `python_exceptions.tsv:54` (rp-158);
`tests/fixtures/orchestration/s5a/reference-3190b5597.tsv:4` (1196). Frozen or registered records that name a folder:
`docs/lab/paper/v2/decision-rules.md:5,128` (rp-184) and `docs/lab/paper/v2/deviation-log.md:23,31,38`.

**Research's own readers:** one script really reads spec files, `docs/lab/eng-support/tools/rp173_trace.py:205-309` (612 to
643, at a chosen commit, so an older commit still works); `rp167_mine.py:208` reads only their git history. The rest is
text: `docs/lab/paper/ledger.json` (259 lines), findings, review and inventory pages. The research ledger names 200 of the
214 `rp-*` folders. No research page fails a test; they would state a path that is gone.

**Engineering already has a list** (`tests/governance/repo_structure/spec_readers.json`, MG-1003, marked incomplete; 59
readers on main). By reading its rule, four readers are missing: `tests/governance/hashed_files_lf.cmake`,
`tests/ledger_cpp/bind_quotes.cmake`, `interface_index.cpp`, `research_map_readers.cpp`. Its rule also cannot see programs
that join the word `specs` without a slash or go through `spec_path`. Its check is not a registered test on main.

## Pilot: ten passed folders, nothing deleted

| Folder | Must be changed first | Only wrong text or history |
|---|---|---|
| MG-013 | nothing that fails | `feature-evidence.md:47` |
| MG-421 | the ledger tests | `feature-evidence.md:455`; two removed-page tables name its `research.md` as the new home of a deleted note |
| MG-448 | the ledger tests; interface index (2 rows, fails once the ledger row is shortened) | comments `include/midigenesis/composer/quickstart.h:2`, `src/composer/quickstart.cpp:1`; `feature-evidence.md:482`; specs/1114 |
| MG-582 | the ledger tests | `feature-evidence.md:616`; specs/612 |
| MG-1009 | nothing that fails | `backlog.md:405`; `design-questions.md:241`; `feature-evidence.md:1037`; specs/1188 |
| MG-1397 | nothing that fails | ledger path note |
| MG-1590 | nothing that fails | append list (paper branch) |
| MG-1604 | nothing that fails | comments `include/midigenesis/midi/smf.h:64`, `src/midi/smf.cpp:206`; `feature-evidence.md:1632` |
| MG-3675 | nothing that fails | amendments in specs/3656 and specs/3669 |
| MG-3721 | nothing that fails | none |

Every one of these readers is **engineering's**; research has none for these ten. Before any of them goes, engineering must
also (1) shorten the ledger row with `mg_ledger compact` (all but MG-013, which is older than the check's start), (2) commit
the owner's written permission that the deletion tool asks for, and (3) settle the older table
`specs/1099-…/spec-folders.tsv`, which still marks every passed and `rp-*` folder of its time "keep untouched". MG-421 also
needs a new home for its note. So three of ten are blocked by a test today, and none can go without steps 2 and 3.
Suggested order: free the ledger tests from the live folders, then the index, then the comments in one change.

## Checks of the list

- **By hand:** 15 entries drawn at random (fixed seed) from every effect group except "nothing" were opened. All 15 files
  do read or name a spec folder with the stated effect. In one (`backlog.md`) two of the listed lines (44, 67) speak of
  `specs/` in general, not of a folder.
- **Planted:** three made-up readers were given to the same search as extra files outside the repository: a C++ path (421), a CMake
  wildcard (582) and a JSON line holding only a hash (3721). All three were found; a fourth file with only a variable
  `specsCount` was rightly not listed.

## RP-690: are the human-only and hardware-only checks named as "not observed"?

**Papers: yes, in one place.** `docs/lab/paper/manuscript.md:1879-1884` (Section 8.2, item 24) names every check below by MG
id under "were not observed" and says that automated tests are not passes. The technical report points to that list
(line 21) and does not repeat it. **Release documents: no.** They never say "not observed"; they say "pending" or
"owner-pending", and only for six of the sixteen ids. Places are in `docs/lab/engineering/release/`; "RR" is the generated
`tests/resources/generated/engineering/release/release-readiness.md`.

| Check | MG id | Release documents, old text | Proposed new text |
|---|---|---|---|
| Person with Narrator, contrast themes | MG-540 | `packaging.md:141`, `final-reconciliation.md:339`, RR:68 "owner-pending" / "pending" | "not observed (owner-pending)" |
| Same, evaluation plan | MG-315 | not named | "MG-315 walkthrough: not observed" |
| Other screen-reader checks | MG-308, 477, 481, 525, 590 | not named as open; MG-481 only in "Journeys … go" (RR:26) | "Screen reader with a person (MG-308, 477, 481, 525, 590): not observed" |
| Real power cut | MG-351 | `packaging.md:137`, `final-reconciliation.md:88,331`, RR:62 "owner-pending" / "pending" | "real power cut: not observed; tests only kill processes" |
| Power cut in the fault tests | MG-561, MG-562 | only inside "Fault suites … go, 10/10" (RR:25) | add "real power cut not observed" to that row |
| GPU and Remote Desktop | MG-429 | `packaging.md:139`, `final-reconciliation.md:86,333`, RR:63 "pending" | "not observed (timings discarded)" |
| Editing over Remote Desktop in playback | MG-549 | not named | "MG-549 over Remote Desktop: not observed" |
| Real MIDI output device | MG-523 | `packaging.md:138`, `final-reconciliation.md:85,337`, RR:66 "pending" | "not observed" |
| Transfer to another machine and account | MG-567 | `final-reconciliation.md:341`, RR:70 "pending" | "not observed" |
| First start on a clean machine | MG-579 | `packaging.md:135`, `final-reconciliation.md:87,344`, RR:73 "pending" | "not observed" |
| Do people recognise the icons | MG-403 | not named | "MG-403 icon recognition: not observed" |

**Wording that can be read as a pass:**
1. RR:24-26 "Accessibility … go, 6/6", "Fault suites … go, 10/10", "Journeys … go, 9/9", and RR:21 for the workspace. The
   same rows count 2, 1, 2 and 1 owner-pending checks, but the word is "go". New: "go for automated tests; human checks not observed".
2. `final-reconciliation.md:46-51` repeats "go" for these areas with no pending column. Same new text. Both tables are
   generated, so the generator must change, not the page.
3. In the ledger all sixteen features are `pass`; only MG-351, 429, 523, 540, 567 and 579 carry a separate pending real check.
4. `docs/lab/paper/technical-report.md:2849` calls "other human gates" not applicable by owner decision, while the six above
   are pending. New: "… not applicable; the checks in manuscript Section 8.2, item 24 are not observed."

Among the open human checks in the release documents that item 24 lacks are MG-521 (MIDI input), MG-541 and MG-608 (more
accessibility walks), MG-294 and MG-526 (loudspeakers), MG-609 (looking at screenshots), MG-123 and MG-299 (clean Windows).
So RP-690 is **not met** for the release documents. Nothing was edited in engineering's documents; point 4 (technical report) was corrected by the research lead at 23:14 EST, who also opened six of the listed readers and the release table: all as described.

## Not checked

No test or program was run, so every "fails" is read from the code. Files outside git, the two private repositories, other
branches and the closed paths were not searched. Spec-to-spec links were looked at only for the ten pilot folders. A program
that gets a folder name in a way none of the four searches knows could still be missed.
