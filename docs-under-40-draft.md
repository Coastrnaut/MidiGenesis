# From 563 documents to fewer than 40

Counted on 12 December 2026, 23:30 EST, on integ/build-1000 (560446bf3). Spec folders are not in this number. Nothing has been removed for this page.
"Frees" means: files that leave the count. Their text is folded into a page that stays, lives on in another place, or stays in the git history.

## In one line

With the five decisions below and the folds that need none, 563 becomes **about 36**. No backlog item and no planned feature is dropped.

## Decisions only the owner can take

| | Question in plain words | Recommendation | Frees |
|---|---|---|---|
| 1 | **May the final manuals be written now?** You parked them on 10 December until after the next release candidate. Most engineering and reference pages can only go when there is a manual to put them in: one for users, one reference, one for engineering. | Yes, right after the full test run. It includes your yes to putting the two licence texts into the notices page, with their wording unchanged. | 181 |
| 2 | **May the research papers and notes leave the main line?** They all stay on the research branch; the main line keeps one page that says where. The branch must then never be deleted. About 50 of these files are named by a program or test; those get their own small copy first. | Yes, when research has finished its closing review. | 121 |
| 3 | **May the result files of the experiments move to the private results repository?** Two small files per experiment, plus the release evidence. The main line keeps one page with a line per experiment. They are protected until the reproduction review ends. | Yes, when research says that review is done. | 82 |
| 4 | **Do short notes inside test data count as documents?** 38 notes lie in folders whose content is frozen by a checksum, are test input themselves, are named by the data beside them, or are a statement the checks of the independent test programs demand. | No: count them as test data. | 38 |
| 5 | **May the old round plans leave the documents, and two large reports no longer be stored?** A program reads the plans, so they would lie beside that program as its data (16 files, 6.8 MB). The two reports (2.2 MB) can be made from the ledger at any time. Your rules in CLAUDE.md name these files, so the rule text changes too. | Yes. | 18 |

Decisions 1 and 2 matter most: without them we can't get below about 340. All five together with the folds below: 36.

## What needs no decision of the owner

| What | Who | Frees |
|---|---|---|
| 42 short notes beside test data become one page, `tests/README.md` | engineering, now | 41 |
| 47 proof notes of the move from Python to C++ become one page | after research has read the repeated runs | 46 |
| Some of the 181 of decision 1 can be folded into pages that exist already | engineering, now | part of the 181 |

## All groups

| Group | Files | Who reads them | Way out | Stays |
|---|---|---|---|---|
| Public pages, licences, instructions (README, guides, CLAUDE.md) | 28 | 23 a program, 4 a test, 1 nobody | keep; fold two licence texts, two language pages and small readmes | 20 |
| Short notes beside test data | 42 | 1 a program, 18 a test (nearly always only the list of checked pages), 1 a record, 22 nobody | fold into one page | 1 |
| Notes inside frozen test data | 15 | 3 a program, 11 a test, 1 nobody; a checksum holds the folder | keep as test data (decision 4) | 0 |
| Test input that looks like a page, or a note its data names | 18 | the checks read them as planted cases, or the data beside them points to them | keep as test data (decision 4) | 0 |
| Independence notes of the five independent test programs | 5 | a check demands one per program | keep as test data (decision 4) | 0 |
| Experiment results and release evidence | 83 | 4 a program, 1 a test, 40 a record, 38 nobody; all 83 protected | decision 3 | 1 |
| Proof notes of the move from Python to C++ | 47 | 3 a program, 7 a test, 37 a record | fold into one page, later | 1 |
| Descriptions of formats and measures | 32 | 28 a program (mostly named in comments), 1 a test, 3 a record; 6 fixed by checksum | fold into the reference manual (decision 1) | 2 |
| Plans that the ledger program reads | 16 | 15 a program | move beside the program (decision 5) | 0 |
| Generated reports | 2 | the program that writes them | stop storing them (decision 5) | 0 |
| Research: papers, reviews, audit notes | 107 | 18 a program, 22 a test, 54 a record, 13 nobody; 19 protected | research branch (decision 2) | 1 |
| Research in other folders (guides for songwriting, pilots) | 15 | 7 a program, 2 a test, 5 a record, 1 nobody | same | 0 |
| Long reference pages | 57 | 19 a program, 8 a test, 12 a record, 18 nobody | manuals (decision 1) | 3 |
| Engineering working pages | 70 | 38 a program, 7 a test, 8 a record, 17 nobody | fold into five pages (decision 1) | 5 |
| Other engineering pages (roles, process, Mac channel) | 26 | 10 a program, 9 a record, 7 nobody | fold into two pages (decision 1) | 2 |
| **Sum** | **563** | | | **36** |

"A record" means the ledger or a deviation record names the file. Many files named by a program are only mentioned in a comment; that costs one
changed line per mention, not a new program.

## Metric cards, strategy list and other generated pages

159 generated files (2.1 MB) lie in `tests/resources/generated`. They are not in the 563, because tests compare the program's output with them.
Could the program make them when somebody asks?

| Pages | On demand today? | What would be needed to stop storing them |
|---|---|---|
| 133 metric cards | Yes: `studio metrics card --all --markdown <folder>` | The test would compare one checksum instead of 133 files. The validity results inside come from recorded runs, so those must stay available |
| List of the AI tools | Yes: `midigenesis_mcp --print-catalog` | same, one checksum |
| Strategy list, engine limits, metric list | Only through test programs; the main program holds all the data | one small command each, or one `docs export` command for all |
| Command list, window pages, backlog, threat model and others (20) | Only through test or maintenance programs | as above; a threat model or a backlog is also read by people on GitHub, so it is worth keeping |

Recommendation: after the full test run, build one command that writes all generated pages into a folder, and keep only checksums in git. A change then
shows as a changed checksum, not as a readable difference; that is the price. It removes about 155 files but doesn't change the 563.

## How sure this is

- The readers come from a text search over all tracked files. A path that a program puts together from parts can be missed.
- "Stays 36" is a plan, not a result: it assumes that each manual really becomes one page.
- The order matters: decisions 2 and 3 wait for research, so fewer than 40 can't be reached before that.
