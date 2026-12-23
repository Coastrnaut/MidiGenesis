# RP-224: plain English in the research documents read today

Research group R33, 2026-12-22 (EST). The checklist, the order of work and the proof were written and committed
before the first document was changed. This page reports wording work only. No result, grade, count or claim changes.

Older preparation: [rp-224/README.md](rp-224/README.md) (first plan, 2026-12-10), [rp-224/checklist.md](rp-224/checklist.md)
(ten checks) and [rp-224/review-form.md](rp-224/review-form.md) (form for the second reader). This page uses those ten
checks and adds the rules below.

## Checklist for one document

| Check | Question | How it is answered |
|---|---|---|
| A | Is every short form or special term explained where it is first used, or in a list the first lines point to? | by reading |
| B | Is there no search pattern (regular expression) that a reader must understand? | by reading |
| C | Are the sentences in running text at most 30 words long? Tables, quotes and records are exempt. | script counts, before and after |
| D | Is a plain word used where one exists? | by reading |
| E | Does every number, date and id stand on the same line as before, unchanged? | script, line by line |
| F | Does every command, file name, link and quoted sentence read exactly as before? | script, line by line |
| G | Does every claim keep its strength: no lost "not", "only", "untested", "about"? | script lists each changed line with such a word; the writer reads each one |
| H | Do signed, dated and copied parts keep their bytes? | script, with the line ranges named |

A document passes for the writer when A to H are yes. It passes RP-224 only after a second reader, who wrote none of it,
fills the review form. That second reading is not part of this group.

## Rules for the edit

1. No line is added or removed between existing lines, because at least 1,000 records point to these documents by line
   number. New explanations go into an existing line or into a list at the end of the file.
2. An explanation comes from the document itself, from the glossary proposal or from the source it names. If the meaning
   is not known, the term is listed as open here. It is never guessed.
3. A signed record, a dated record and a part marked "holds the full text as it stood" keep their bytes.
4. Fewer documents done well is better than all documents touched.

## Proof

`compare.py` (sha256 29c46abe3ff161a33298063b7c2d6971dee40683a33e05052f947c9619ce67bc) and its test `try_compare.py`
(8b9185e4abf2a2f525d3d673414618cfa0b2d4eaf31a558dbd15cf6b6b915f3e) are in `C:/GIT/MidiGenesis-tmp/research-r/runs-33/`.
The script reads the old text (commit 4df3238a41) and the new text. It stops with an error when a number, id, word in
capitals, command, link or quote is missing from its line, when a line is missing, or when a protected line differs. It
lists everything that was added. The test uses made-up text: eight planted changes were all reported, and two
unchanged or reworded texts gave no alarm.

**Change of 20:15 EST, after five documents.** While the literature note was edited, a wrong line number filled some blank
lines, and the script did not report that part. It now stops when a blank line is filled or a text line is emptied, and two more
planted changes test this. New sha256: compare.py 74e361872aaf025abab16c3b0923be6ff7e23a376588d1f44f02f80125473c0a,
try_compare.py c630247cd308141e91b97c27833c2788ab2e09bc46172e49be38eb3fdee1ca97. All documents were compared again with
the new version, the first five included. No committed text had this fault.

## Documents and order

Target list: the 22 living documents of rulings section 211, named in
[lab-dispositions.md](../idea-inventory/lab-dispositions.md). Newcomer documents come first.

| Order | Document | Plan |
|---:|---|---|
| 1 | docs/lab/README.md | rewrite |
| 2 | docs/lab/paper/README.md | rewrite lines 1 to 113; the signed closeout record and the copied part keep their bytes |
| 3 | docs/lab/songwriter-guide.md | rewrite lines 1 to 159; the copied parts keep their bytes |
| 4 | docs/lab/engine-cookbook.md | rewrite the text; the tables are data |
| 5 | docs/lab/production-strategy.md | rewrite |
| 6 | docs/lab/history-words/README.md, docs/lab/process/speckit.md, docs/lab/agents/README.md | small edits |
| 7 | docs/lab/literature-llm-composition.md, docs/lab/paper/protocol.md, docs/lab/paper/argument-map.md | if time allows |
| 8 | docs/lab/paper/experiments.md, candidate-studies.md, findings-backlog.md, reviews.md, docs/lab/research-review.md | if time allows |
| - | docs/lab/paper/manuscript.md, technical-report.md | left out by the brief |
| - | docs/lab/paper/SOURCES.md | left: a script writes it |
| - | docs/lab/macos.md | left: the message channel to the Mac session, a dated log |
| - | docs/lab/research-review-audit/x06-research-closeout-checklist.md | left: dated closeout record |
| - | docs/lab/design/orchestration.md | does not exist yet |

## Result (2026-12-22, 20:23 EST)

Ten documents were changed. "Long" is the number of sentences over 30 words in running text, protected parts included.

| Document | Lines changed | Protected lines | Long, before and after | Numbers, ids, commands, links lost | State |
|---|---:|---|---|---:|---|
| docs/lab/README.md | 38 of 123 | none | 8, 0 | 0 | done, second reader owed |
| docs/lab/paper/README.md | 21 of 293 | 115-293 | 10, 8 (all 8 protected) | 0 | done, second reader owed |
| docs/lab/songwriter-guide.md | 53 of 317 | 161-317 | 12, 8 (one of 31 words is not protected, line 38) | 0 | done, second reader owed |
| docs/lab/engine-cookbook.md | 18 of 218 | 49-218 (tables) | 3, 0 | 0 | done, second reader owed |
| docs/lab/production-strategy.md | 33 of 164 | none | 0, 0 | 0 | done, second reader owed |
| docs/lab/literature-llm-composition.md | 64 of 372 | none | 16, 1 | 0 | done, second reader owed |
| docs/lab/history-words/README.md | 2 of 13 | none | 0, 0 | 0 | done, second reader owed |
| docs/lab/process/speckit.md | 12 of 40 | none | 3, 0 | 0 | done, second reader owed |
| docs/lab/paper/argument-map.md | 29 of 187 | 16-30 (thesis text), 69-140 (edge tables and change notes) | 15, 8 | 0 | partial: claim table not reworded |
| docs/lab/paper/experiments.md | 23 of 1423 | 169-1423 | 52, 51 | 0 | partial: sections 1 to 3 and a list of terms only |

Every number or id that was added is a pointer or an example, never a result: C13, E39 and MG-776 as examples of short forms,
C01 and C20 for "the claims C01 to C20", "section 3", and the folder name `songs2`. The term lists at the end of eight
documents are new text. All 153 relative links and their heading anchors in the changed documents exist. No search pattern was
found that a reader must understand; names such as `af_*` are now explained in words.

**Hashes.** The sha256 and git hashes of every earlier version of the 19 candidate documents (for macos.md the last three)
were looked for in the tracked files, closed folders left out. They occur only in dated inventories, read receipts and notes about a named
commit. No live check that needs the present bytes of a changed document was found.

## Left alone, and why

| Document | Reason |
|---|---|
| manuscript.md, technical-report.md | left out by the brief |
| SOURCES.md | written by a script; a hand edit would be lost |
| docs/lab/macos.md | dated log and message channel to the Mac session |
| docs/lab/agents/README.md | dated state of 2026-12-08 with standing rules for sessions; wording belongs to the leads |
| docs/lab/paper/protocol.md | fixed method text that was applied as written; not sure, so left |
| docs/lab/research-review.md | advisory review of 2026-12-07; a reviewer's text is a record |
| x06-research-closeout-checklist.md | dated closeout record |
| candidate-studies.md, findings-backlog.md, reviews.md | long lists of records with commit pins (51,000 words); no safe pass in the time left |
| signed closeout record and copied parts in changed documents | they say that they hold signed or unchanged text |

## What a second reader should check

1. The new explanations. The script cannot tell whether an explanation is right. Start with the term lists of
   `paper/README.md` (family, MDE, null, contrary, block) and `experiments.md` (p, McNemar b and c, rho).
2. Lines where one sentence became two: `songwriter-guide.md` 38-40, 58-59, 82-83, 94-96, 124-127, 148-153;
   `argument-map.md` 44-67; `literature-llm-composition.md` 22-38, 103-112, 151-152, 277-279.
3. `docs/lab/README.md` lines 52 to 77 against `src/generators/discovery_lab.cpp`, above all the sentence on Pareto fronts.
4. Whether a newcomer can now follow `paper/README.md` lines 1 to 113 without asking (review form, part A).

Not checked: nobody other than the writer has read the new text, so RP-224 stays open. The documents and governance tests were not run.
A shared glossary (MG-1169) would replace the eight separate term lists of the same words.

## Second reader

Group R41, 2026-12-22, 21:05 to 21:25 EST. The reader wrote none of the text above and is an AI agent, like the first one. Read: every
changed line of the ten documents beside its old text (commit 4df3238a41), and every row of the eight term lists. The definitions were
compared with the source each one rests on: the metric registry, the lab code, the registration, the decision rules, the source
register and the linked reports. General words (BPM, token, DOI, the names of statistical tests) were read from general knowledge only. No program was run.

**Result.** No number, id, command or link was lost. No claim became stronger. 30 places were corrected and four terms were added.
These are the ones that changed a meaning or were wrong:

| Document and line | What was wrong | Now |
|---|---|---|
| docs/lab/README.md 66 | the Pareto sentence did not say what "good" means, and "unknown values are not compared" hid that the whole pair is left uncompared | closeness to the bands; how the next front is found; the pair rule; the order inside a front |
| docs/lab/README.md 67 | "within 0.20" would also skip a candidate at exactly 0.20 | "closer than" |
| docs/lab/README.md 75-76 | "only promote decisions count" sounded as if a bad one is ignored | the promotion is refused |
| docs/lab/README.md 58, 63 | opt-in switches and the result of missing provenance were not named | both named |
| docs/lab/README.md 131 | "preset" was explained as a genre preset; the page means a promoted lab preset | engine, parameters, seed and length |
| docs/lab/process/speckit.md 9 | a gate was called the check before a merge; CLAUDE.md lets merges go on while a gate runs | the recorded build and test run |
| docs/lab/songwriter-guide.md 153 | "counting the failed tries" stood twice in one sentence | once; 0.77 USD agrees with its source (0.770) |
| docs/lab/songwriter-guide.md 326 | RC1 was "the version used for the paid runs"; study T2 ran on another build | build 3190b5597 |
| docs/lab/paper/README.md 4 | a release candidate was defined as a frozen version | a version that could be released; this one was frozen |
| docs/lab/paper/README.md 88, 302, 318 | holdout "until the end"; "-r3" as any repeat; custody as a proof only | stays closed; third attempt; place and hashes |
| docs/lab/paper/experiments.md 1443, 1450 | per protocol did not follow rule 6 of the same page; rho had no negative side | both follow the page |
| docs/lab/paper/argument-map.md 207 | an indirect link was "something similar"; the manuscript (line 104) counts analogy and background | analogy or background |
| docs/lab/literature-llm-composition.md 4, 168, 394 | "how" had become "that"; tessitura was a voice range; degeneracy was only "dull" | corrected |

**The lab index against the code** (read, not run). Lines 52 to 77 agree with `src/generators/discovery_lab.cpp`: sampling 288-302,
checks 327-336 and 384-409, shortlist 216-221 and 445-463, promotion 700-716. The ranking is in `src/analysis/ranking.cpp`: lines 81-92
(dominance, unknown values) and 212-220 (order inside a front).

**Split sentences.** All places named under "What a second reader should check" were read. The splits keep the meaning, apart from the
places in the table.

**Proof.** The first reader's `compare.py` (same sha256) was run again on all documents against commit 4df3238a41: 0 problems, protected
lines unchanged, no document has more long sentences than the first reader left. The count of lines with a history word is the same in
all ten documents. Scripts: `C:/GIT/MidiGenesis-tmp/research-r/runs-41/`. Fifteen code, test or script files name one of these documents. In the
places read they only cite it, except the check for deleted script names, which reads speckit.md; no script name was added there.

**Old statements that may be out of date** (not caused by this pass and not changed):
- production-strategy.md 145: `analyze` reads only the first LEAD track. The metric registry says that all lead tracks are merged (MG-617).
- production-strategy.md 137: gate ranges are set by role and not by PROGRAM. songwriter-guide.md 94 says that PROGRAM comes first.
- speckit.md 7: constitution v2.3.0 is right on this branch; CLAUDE.md names 3.1.0 for main.

## Documents still open

| Document | What is open |
|---|---|
| docs/lab/paper/argument-map.md | the claim table was reworded on 2026-12-23 and read by a second reader (last section of this page); 8 long sentences, in the thesis text and the change notes |
| docs/lab/paper/experiments.md | the merged parts (lines 1242 to 1423) stay as they are; sections 4 to 9 were done on 2026-12-23 (last two sections of this page); all were read by a second reader |
| candidate-studies.md, findings-backlog.md, reviews.md (in docs/lab/paper) | not started |
| docs/lab/paper/protocol.md, docs/lab/research-review.md, docs/lab/agents/README.md | left; the leads decide whether they are records or living text |
| manuscript.md, technical-report.md, SOURCES.md, macos.md, x06-research-closeout-checklist.md | outside this pass, reasons above |

The other eight documents are done for wording. The corrected sentences of this section have had one reader only. Not checked: the papers
behind the literature note (only old against new wording), the documents and governance tests, and whether a person new to the project
can follow the text.

## Run inventory, sections 4 to 6 (group R54, 2026-12-23, 00:55 to 01:10 EST)

Document: [docs/lab/paper/experiments.md](../paper/experiments.md), lines 124 to 1198. Old text: commit 8ef1506256. Sections 6, 5 and 4 were done
in that order, one commit each. The writer read all three sections in full. No program was run and no result file was opened.

| Section | Lines | Lines changed |
|---|---|---:|
| 4 | 124 to 451 | 49 |
| 5 | 452 to 988 | 53 |
| 6 | 989 to 1198 | 40 |

The list of terms at the end of the document has 28 new rows, and its first line now says which parts keep their wording. The work stopped at
line 1198, the end of section 6. Sections 7 to 9 and the merged parts (lines 1199 to 1423) were not in this task.
Long sentences, counted by a script that also splits at a semicolon or colon: 35 before and 31 after. 20 of the 31 are committed disclosure lines or their
dated notes, and 4 are in section 5.3.2; both keep their wording.

**Check.** `multi.py` (sha256 ae9f1be8dc6cad73d289e7fa59a4dc3d31c79e5a5217d7d70b7ead09fbce373d) compares old and new text line by line, and then
the whole range. It covers everything in backticks, every token with a digit, every link target, the content of each table cell by its column, the headings, the verdict words
(support, null, contrary, not run, not estimable) and every quotation. It was proved first with planted changes: one digit of a cost,
one digit of a commit, one verdict, one moved table bar and one word in a quotation. The first version did not report the moved bar.
The comparison by table cell was then added, and all five planted changes were reported. Result on the final text:
0 differences in 7,714 tokens (lines 1 to 1424). The planted digit was tried again on the final text and was caught. `compare.py` of the first group
also ran: its only report is line 1427, the first line of the term list, where "Sections 4 to 9" was changed on purpose. All 44 links and
their anchors exist. No line was added or removed above the term list. Scripts and edit lists: `C:/GIT/MidiGenesis-tmp/research-r/runs-54/`.

**The ten riskiest rewrites, for the second reader**

| Line | Old text | New text | Question |
|---:|---|---|---|
| 1063 | The longest prefix whose planned cost plus a 50.00 reserve fits R0 is logged before R-1; Effort blocks are metered after their first 6 briefs or cells | the list of included blocks starts at the first rank and goes on for as long as the planned cost plus a 50.00 reserve fits R0; metered: the measured cost decides how many more may run | same rule as the spend plan, section 4, points 2 and 4? |
| 1083 | drift is confounded with effort | a change at the provider over time (drift) cannot be told apart from an effect of effort | is "at the provider" the drift that was meant? |
| 1174 | M5a's settings went on as M6a and M6b | M5a's settings were used later for M6a and M6b | same settings? |
| 1034-1036 | Requests and cost do add up; Failures are ITT | Requests and cost are added; failed cells stay in the total as failures | ITT as in rule 6 of section 2? |
| 631-634 | parts not run: E32 whole entry, E31 primary not estimable | Parts not run: the whole of E32. For E31 the primary is not estimable. | E31 is no longer in the list of parts not run |
| 581 | "Active agents" also takes the concurrent paid line | is also the place for the paid line that ran at the same time | the cells of most entries hold only a number |
| 521-525 | Exclusion codes with an equals sign | The codes say what may be excluded | H: "the one recorded for their cell" is added |
| 344 | a weak, thresholded control of density | a weak control of density that works only above a threshold | not stronger than the data? |
| 211 | passed known groups | passed the known-groups test (they fall in most pieces when the pitches are shuffled, as they should) | the explanation is new; it follows section 4.7 and the plan |
| 136 | 360 second `analyze` runs | 360 repeat runs of `analyze` (each call was made a second time, outside the log) | rests on deviation item 9 |

**Left alone, and why**

| Place | Reason |
|---|---|
| sections 5.4.1, 6.5 and 6.6: committed disclosure lines and their notes of 2026-12-12; line 733 to 753 | quotations and dated records |
| section 5.3.2 (lines 666 to 710) | written before the runs; its terms are now partly in the list at the end |
| section 5.5 and the rows of E43 and E63 | fixed wording |
| tables 4.3, 4.4 (X8), 5.1, 5.2, 5.3, 5.6, 5.7, 6.1 and 6.3 | data and registered text; only single cells of 4.1, 4.6, 6.2 and 6.5 were reworded |
| line 376, "Refusal holds only at the granularity checked" | not sure which unit is meant |
| lines 727 to 730: "input list names an rc1/offline path", "hand-over gap" | not sure what the lead's check looked at |
| line 726, "(rule B, for E13 and E26)" | the rule itself was not read; only the words around it changed |
| line 1039, "go in tables T1-T7" | not checked whether the tables are filled |
| line 280, "interval unit" | short for deviation item 15; not reworded |

One thing seen and not changed: line 458 says that the output files were not opened, while section 5.3 was filled from them later. Line 32 explains this.
Not checked: whether another document quotes one of the reworded sentences word for word, and the documents and governance tests.

**Second reading (research lead, 2026-12-23, 01:10 EST).** All changed lines and the 28 new terms were read, old text beside new text. A separately
written count of numbers, ids, hashes and paths found only moved punctuation. The counts of "not", "no", "never" and "only" differ where a phrase was
rewritten, and each of those lines was read. Checked against its source: line 136 (deviation item 9), line 211 (table of section 4.7), line 1063 (spend plan
section 4, points 2 and 4) and line 1083 (spend plan line 107; the report also says "provider drift"). Two rewrites were corrected: line 651 ("for a
reason with two parts" is "because" again) and line 994 ("was meant to go" said more than the source; it is now "the decision to use research money").
Not checked: the other rows of the list of ten that need a run record, and whether another document quotes a reworded sentence.

## Argument map claim table, and run inventory sections 7 to 9 (group R54, 2026-12-23, 01:13 to 01:20 EST)

**What changed.** [argument-map.md](../paper/argument-map.md): 19 of the 20 claim cells, four rows of the pillar table, one line under "Known weak
points" and 16 new terms. Each claim cell was read beside the final wording of its node (`docs/lab/paper/argument-nodes/`). Task and status cells were not
touched. [experiments.md](../paper/experiments.md): 13 lines in sections 8 and 9. Section 7 is a list of pointers and was left.

**Check.** The same `multi.py`: 0 differences in 784 tokens (argument map, lines 1 to 188) and 0 in 7,714 (run inventory, lines 1 to 1424).
Two planted changes in the claim table, a wrong claim id and a wrong count, were both reported. A third planted change, "named tool" for
"named tools", was not: the check covers numbers, ids, paths, quotations and verdict words, not ordinary words. The claim cells were therefore compared by reading.

**The five riskiest rewrites, for the second reader**

| Place | Old text | New text | Question |
|---|---|---|---|
| C12 | Caller-side reservation and bounded calls bound requests and output tokens by construction; no net predictability claim | The caller reserves budget before a call, and the calls are bounded. By construction this limits the requests and the output tokens. No net gain in predictability is claimed | "gain" comes from the node |
| C01 | mainly on validity and bar bookkeeping; untested compiler | bar bookkeeping (the lengths and number of bars). The compiler's advantage is untested | both come from the node |
| C07 | under stale or locked proposals, at the checked granularity | when a proposal is stale (made from an older version) or touches something locked. This holds at the checked granularity | the node says "only at"; the old cell did not |
| C06 | can raise checked-constraint satisfaction | can raise how well the checked constraints are met | same measure? |
| C19 | not overlap-risk assessment | It is not an assessment of overlap risk; Provenance is explained as the record of where material comes from | is the explanation right? |

**Left alone, and why**

| Place | Reason |
|---|---|
| C13 | already plain |
| C01, "two preprints" | the cell does not say what the two preprints support |
| C11, "make stated configurations comparable" | the node is more careful: it says "can make comparisons more interpretable" and "Untested". The meaning was not changed here; the leads may want to bring the cell in line |
| Known weak points, "intrinsic self-critique" | not explained in the file or found in the node of C06 |
| thesis text, edge tables, change notes of phase 11 and earlier | fixed text, data and dated records |
| run inventory, section 7 and the merged parts | pointers; copied text |

**Second reading (research lead, 2026-12-23, 01:25 EST).** All changed lines were read, old text beside new text. The cells of C01, C06, C07, C11, C12, C16
and C19 were compared with the final wording of their nodes. Six agree. C11 did not, before this pass either: the cell said more than the node. It now
follows the node ("can make comparisons more interpretable", untested), as does the technical report (section 3.3). The papers needed no change.
