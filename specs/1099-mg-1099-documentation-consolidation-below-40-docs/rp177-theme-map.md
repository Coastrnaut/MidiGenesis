# RP-177 theme set: where each item lands

Read at 6486ee3b9. The merged file is `docs/lab/eng-support/opportunities.md`. In the tables, `a:32` means line 32 of
`opportunities-a.md`. Every row was matched by a script: the ids through the "From" line of each OPP entry, the
rejected candidates by their exact title.

## Counts

| Item | Theme files (before) | `opportunities.md` (after) | Difference |
|---|---:|---:|---|
| Directions | 26 (A 6, B 6, C 8, D 6) | 26 OPP entries | 25 come from the theme files. C-08 is a row of "Strengthens Round 6" instead. OPP-14 is new: the lead wrote it as D-07 from RP-176 note C08-1, and no theme file has it |
| Rejected candidates | 32 (A 9, B 7, C 9, D 7) | 32 rows | none |
| Side finding (prompt-kit text) | 1 (A) | 1 chore row, and the text of OPP-03 | none |
| **Items mapped** | **59** | **59** | **0 without a landing place** |

Files and bytes do not change in this part. The folder `docs/lab/eng-support` holds 45 files and 1,744,996 bytes
before and after. The later MG-1125 step would remove 5 files and 132,911 bytes:

| File | Bytes |
|---|---:|
| `opportunities-a.md` | 31,762 |
| `opportunities-b.md` | 26,504 |
| `opportunities-c.md` | 30,913 |
| `opportunities-d.md` | 27,027 |
| `tools/check_opportunities.py` | 16,705 |
| `opportunities.md` (stays) | 174,467 |

## Directions

The last column lists only changes of content. All 25 carried entries keep their title, all their sources with
locators, and every field. They also gained the fields From and Score, and some gained Lead notes. Small wording
changes (a tense, a source label, the Placement line) are not listed.

| Id | Theme line | Lands in | Line | Content changed by the merge |
|---|---|---|---:|---|
| A-01 | a:32 | OPP-10 | 396 | none |
| A-02 | a:74 | OPP-01 | 65 | none |
| A-03 | a:115 | OPP-20 | 713 | one quote dropped |
| A-04 | a:153 | OPP-02 | 109 | none |
| A-05 | a:196 | OPP-11 | 440 | one quote dropped |
| A-06 | a:239 | OPP-03 | 154 | the guide-text fix moved to the chore table |
| B-01 | b:12 | OPP-23 | 826 | none |
| B-02 | b:52 | OPP-16 | 600 | one quote dropped |
| B-03 | b:92 | OPP-21 | 754 | none |
| B-04 | b:132 | OPP-04 | 201 | none |
| B-05 | b:176 | OPP-24 | 868 | none |
| B-06 | b:215 | OPP-26 | 940 | none |
| C-01 | c:19 | OPP-12 | 486 | one quote dropped |
| C-02 | c:52 | OPP-06 | 284 | none |
| C-03 | c:86 | OPP-07 | 320 | none |
| C-04 | c:119 | OPP-22 | 796 | none |
| C-05 | c:147 | OPP-05 | 248 | none |
| C-06 | c:181 | OPP-17 | 643 | the calibration regroup moved to the chore table |
| C-07 | c:210 | OPP-25 | 909 | none |
| C-08 | c:238 | "Strengthens Round 6", first row | 978 | body not carried, see below |
| D-01 | d:13 | OPP-18 | 675 | one quote dropped |
| D-02 | d:30 | OPP-13 | 522 | one quote dropped |
| D-03 | d:46 | OPP-15 | 580 | one quote dropped; the slider wiring moved to the chore table |
| D-04 | d:63 | OPP-08 | 356 | none |
| D-05 | d:80 | OPP-09 | 376 | none |
| D-06 | d:97 | OPP-19 | 695 | none |

## Rejected candidates

All 32 are in the table "Theme-agent rejections (carried over unchanged)". One note differs in wording only: the C row
"Brief-paraphrase robustness of the parser".

| Theme | Theme line | Merged line | Title |
|---|---:|---:|---|
| A | 286 | 1089 | Constrained (feasible-infeasible) MAP-Elites "variation map" for section alternatives |
| A | 287 | 1090 | Multi-objective (Pareto) melody harmonisation search |
| A | 288 | 1091 | Tension-conditioned dual-level beam search |
| A | 289 | 1092 | Theme-conditioned or cascaded whole-song generation |
| A | 290 | 1093 | Max-order Markov constraint against copying during generation |
| A | 291 | 1094 | Phrase-level repetition labels (AABA per section) as a plan field |
| A | 292 | 1095 | Film "clause" theme type for phrase_architecture |
| A | 293 | 1096 | Album-wide tonal plan solved as a CP model (Harmoniser layer 1) |
| A | 294 | 1097 | Unary-constraint neural sampling (Anticipation-RNN, rule-guided diffusion) |
| B | 249 | 1098 | Self-critique revision loop without an external verifier |
| B | 250 | 1099 | LLM repair vs resample for failed plans |
| B | 251 | 1100 | Artifact-exclusive role communication (AECP) |
| B | 252 | 1101 | Learned small/large router for role requests |
| B | 253 | 1102 | Automatic provider drift canary on a paid probe set |
| B | 254 | 1103 | Tool-call budget and denial-of-wallet guards |
| B | 255 | 1104 | LLM judge as completion monitor |
| C | 265 | 1105 | Frechet Music Distance or kernel distances on CLaMP embeddings as a set metric |
| C | 266 | 1106 | Learned per-sample music quality score as a guard |
| C | 267 | 1107 | Originality as a function of training epoch |
| C | 268 | 1108 | Metamorphic testing of generators, analyzers and metrics |
| C | 269 | 1109 | Brief-paraphrase robustness of the parser |
| C | 270 | 1110 | Power and MDE calculator, TOST, multiverse |
| C | 271 | 1111 | Published POP909 structure statistics (50-90% repeated coverage, 15-35% new material) as hard style bands |
| C | 272 | 1112 | LLM-based monitor for metric gaming transcripts |
| C | 273 | 1113 | Known-groups construct validity of metrics |
| D | 116 | 1114 | Editable intermediate steps of the AI song chain (run step by step, edit intermediate data) |
| D | 117 | 1115 | Echo the resolved target of a natural-language edit before applying it |
| D | 118 | 1116 | Soft-prior semantic sliders over a generative model's sampling distribution |
| D | 119 | 1117 | Catchiness classifier to pre-filter generated melodies before curation |
| D | 120 | 1118 | In-DAW plugin or REAPER script integration of the generator |
| D | 121 | 1119 | Haptic waveform or force-feedback device support |
| D | 122 | 1120 | Mandatory local-LLM rewrite of every prompt for privacy |

## Content held only by the theme files

Nothing is lost now, because the theme files stay. MG-1125 settles each row before it deletes them: research either
carries the content over or accepts that it stays in git history only.

| Content | Where | Proposal |
|---|---|---|
| The C-08 body: code gap, change, acceptance test, size and risks. The merged row keeps only the new evidence, its sources and R6-219 | c:238 to c:260 | carry it over as a short entry; it is the only direction without its acceptance test in the merged file |
| 15 literature query records (A 7, C 5, D 3) | file headers | git history |
| File-hash prefixes of 5 downloaded PDFs | a header | git history, or the private MG-doc repository that holds the PDFs |
| The list of plan features read for the duplicate check, per theme | file headers | git history; the merged Method section has the lead's own list |
| 7 source quotes (A-03, A-05, B-02, C-01, D-01, D-02, D-03) | source lines | git history; the merged file allows one quote per source and keeps every locator |

## Who still names the theme files

After the repoint of the engineering backlog, `git grep "opportunities-[abcd]"` finds no live reader in code, tests or
CI. What is left:

- `opportunities.md` line 4 (its origin line) and the usage text of `check_opportunities.py`. Both belong to the set.
- Records that resolve in history: `docs/lab/paper/ledger.json`, `docs/lab/history-words/wave-3-record.md`,
  `lab-inventory.csv`, the research review audit folder, `specs/rp-177-*` and this feature's lists.

## The checker

`check_opportunities.py` is named by `python_census.tsv` line 18 only; no test, build or CI step runs it. Run by hand
at this base, the default mode reports 26 entries, 26 new entries, 70 source lines and 8 handoff tasks, and then fails
with 15 errors. Every error is a cited `src/` path that has moved since 2026-12-04. The mapping is not affected.
MG-1053's link check covers references to `opportunities.md` after the checker retires.
