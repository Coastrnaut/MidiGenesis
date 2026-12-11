# REV-16 fact-check fixes applied to the manuscript

Research, 2026-12-09 (EST). Applies the findings of [rev16-placement-factcheck.md](rev16-placement-factcheck.md)
(which checked the text at b2b39e3dc) to `docs/lab/paper/manuscript.md`. The manuscript had changed since b2b39e3dc
(money wording; X4/X5 lines in Sections 5.4 and 5.5), so each fix was located by its old text, not by line number.
Every old text was found exactly once in the current file. Line numbers below are those of the edited file.

- Before: sha256 `73d4511f5cfd8b11301428590abadb3df8f07ad51eb46c000381526dcfbe1271`
- After: sha256 `3cb7c6367cdb1ced7afeb6bc58eb9a153202557d59350ccee9ed74b56e10c4d6`

Method: one Python pass, file opened with `newline=''`; old texts matched with a space or CRLF between words, and the
replacement re-broken at the nearest word boundary to each original line break. Only the manuscript and this log were
edited.

## 1. Checks after the edit

| Check | Result |
|---|---|
| Every line ends in CRLF (no bare LF) | yes (0 bare LF; file ends in CRLF) |
| Lines equal to `## 5. Results` | 1 |
| `r6:` markers | 0 |
| HTML comments (`<!--`) | 0 |
| `[@key]` citations | 0 |
| Distinct identifiers by citations.py's DOI and arXiv regexes | 158 before, 158 after |
| RC1 outcome stated or presupposed | none (F9 removes a presupposition; F15 bounds two sentences to this report) |

## 2. Fixes applied

Each fix was re-checked against its cited source before it was applied; the source checked is given in brackets.

| Id | Line | Old | New |
|---|---|---|---|
| F1 (major) | 893-895 | `*Exploratory association:* key adherence was higher in this sample for the LLM arms than for the parser: in paired prompts at seed 2026, the LLM arm alone met ... in none (Section 5.8).` | `In per-protocol pairs at seed 2026, the LLM arm alone met ... in none (Section 5.8); this is a count, not a sampled effect.` The *Post-hoc explanation* sentence after it is unchanged. [ms Section 5.8 line 714 "not a sampled effect"; "PP" defined as per-protocol at line 692] |
| F2 (major) | 887-889 | `... on every valid output but wrote valid ABC for only half the prompts, against a plan executed by a trained decoder.` | `... on every valid output, and the key significantly more often than their plan executed by a trained decoder, but wrote valid ABC for only half the prompts.` [technical report lines 94-95; rev08-toulmin.json counterexample "key significantly above the plan route"] |
| F3 (major) | 161 | `(full table with ... technical report Table T1).` | same, followed by `The edit-state and evaluation cells were re-checked against the papers in REV-07; the code column and parts of the validation column come from the novelty matrix (GitHub API and paper reads, 2026-12-03) and were not re-checked.` [report section 2.2 coverage table] |
| F5 | 165 | `Internal repository, MIT licence; release tag on hold` | `Internal repository for this report, MIT licence; release tag on hold` |
| F6 | 634 | `the harness sent full diagnostics, the product sends codes only` | `the harness sent full diagnostics with hints, the product sends codes and locations only` [ms 5.8 "full diagnostics with hints ... codes and locations"; technical report "carries only codes and locations"] |
| F7 | 868 | `The audit found defects at each stage.` | `The audit found defects in the engines, the metrics, the parser and the compiler.` [the same paragraph names each of the four] |
| F8 | 855-856 | `... both are observed counts on that build.` | `... both rest on observed counts on that build.` |
| F9 | 885 | `its one matched-cost contrast is part of RC1 (Section 6).` | `its one registered contrast, arm C against arm D designed to match arm C's median cost, is held for RC1 (Section 6).` [abstract line 22 "match arm C's median cost (arm D)"; deviation 34] |
| F10 | 892-893 | `... and 4 on syntax.` | `... and 4 on syntax (by error strings from the lost raw record).` [ms 5.8 "by their error strings ... in the lost raw record"] |
| F11 | 903 | `These are trained systems, so they bear on MGL only by analogy.` | `Both concern trained generators, so they bear on MGL only by analogy.` |
| F12 | 926 | `(Sections 5.4, 10.2).` | `(Section 5.4; Section 8.2, item 5).` [8.2 item 5 "no false-refusal measure"; 10.2 does not mention false refusals] |
| F13 | 933-934 | `which did not differ from the 0.70 a random ranking gives in expectation (permutation 95% 0.66-0.74; Section 5.7).` | `which lay inside the range of a random ranking (0.70 in expectation, permutation 95% 0.66-0.74; Section 5.7).` |
| F14 | 955-956 | `..., not with a benefit of the plan layer (Section 5.8).` | `..., and so say nothing about a benefit of the plan layer (Section 5.8).` |
| F14 | 968-969 | `consistent with settings, not task need, driving tool use` | `consistent with settings rather than task need driving tool use` |
| F14 | 987-988 | `..., not with robustness of the design (Section 5.8).` | `..., and so says nothing about robustness of the design (Section 5.8).` |
| F15 | 953 | `No run has tested any of them.` | `No completed run in this report has tested any of them; registered RC1 entries that bear on them are held in Section 6.` |
| F15 | 925 | `... equal-budget resample is untested,` | `... equal-budget resample is untested in this report (the registered RC1 entry E29 is held in Section 6),` [E29 in Table 11; candidate-studies CS-5 "the follow-up to E29"] |
| F16 | 1143-1147, 1149-1152 | `Kept` at the start of the CS-2 to CS-6 and CS-8 to CS-11 status cells (nine cells) | `Candidate` in each [candidate-studies.md: "Status: CANDIDATE" for each of the nine] |
| F16 (adapted) | 1142 | CS-1: `Kept; protocol drafted; a paid family, added only if an outcome-blind trigger is met` | `Primary in the REV-14 draft; protocol drafted, not registered; a paid family, added only if an outcome-blind trigger is met` (see section 3) |
| F17 | 1148 | `compared with one agent at the same token budget?` | `compared with one agent following the same role partition at the same token budget?` [candidate-studies CS-7 question] |
| F18 | 1149 | `needed before any study scores metrics` | `must finish before any paid study scores outcomes` [candidate-studies CS-8 status] |
| F19 | 1137 | `In every candidate the unit is one brief;` | `In every candidate the unit is one brief (or one album);` [candidate-studies section 1 "One brief (or one album)"] |
| F19 | 1156-1157 | `product metrics or an LLM judge as primary endpoints without an independent checker;` | `product metrics as primary endpoints without an independent checker; an LLM judge as the primary endpoint;` [candidate-studies section 5, two separate rejected rows] |
| F20 | 447 | `and its pass or fail was seen on every test run (E04).` | `and its pass or fail was checked on every test run, with no statistic kept (E04).` [deviation 28 "checked as pass or fail on every test run; no statistic was kept"] |
| F21 (as instructed) | 451-452 | `... and the model pinned by id. None of these items reports an RC1 result.` | `... and the model pinned by id. Deviation items 36 and 37 (the RC1 exploratory supplement and the MIDI-lane reallocation, not evidence) were appended on main on 2026-12-09. None of these items reports an RC1 result.` [deviations.md on main, items 36 and 37, both dated 2026-12-09]. The report's longer F21 sentence was not used; the short sentence given in the brief replaces it, and "None of these items reports an RC1 result." stays last. |

## 3. Fixes not applied as written

- **F4**: no text change by design (covered by the F3 caption).
- **F16, CS-1 cell**: the report lists "CS-1 to CS-6 and CS-8 to CS-11" (ten cells) as "nine cells". The register's
  CS-1 status is not CANDIDATE but "PRIMARY in the REV-14 draft ... Protocol drafted, not registered ... CS-1 is the
  paid family F2, added only if the outcome-blind trigger is met" (candidate-studies.md, CS-1). So the nine CANDIDATE
  cells got `Candidate`, and the CS-1 cell was set to the register's own status wording instead of `Candidate`.
