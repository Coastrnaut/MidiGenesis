# REV-16 fact-check: independent re-check of the applied fixes

Research, 2026-12-09 (EST). Re-checks the fixes of [rev16-placement-factcheck.md](rev16-placement-factcheck.md)
(findings F1-F21) as logged in [rev16-factcheck-fixes.md](rev16-factcheck-fixes.md) and applied in commit 1bda1bbfc.
Text checked: `docs/lab/paper/manuscript.md` at HEAD (sha256
`3cb7c6367cdb1ced7afeb6bc58eb9a153202557d59350ccee9ed74b56e10c4d6`, the "after" hash in the fix log; no uncommitted
change). Line numbers "ms:N" are from that file. The manuscript was not edited.

Sources: `paper/technical-report.md` ("tr"), `paper/novelty-matrix.md` ("nm"), `paper/candidate-studies.md` ("cs"),
[rev08-toulmin.json](rev08-toulmin.json) ("tj"), `docs/lab/paper/deviations.md` on main at 6834610c2 ("dev", line
numbers of that copy), and the manuscript's own earlier sections.

**Verdict: PASS.** 148 of 148 claims supported, 0 unsupported, 0 contradicted. All 21 findings are fixed as written or
as adapted in the fix log, and each fixed text is supported by its source. No new error found. All six constraints
hold. Two minor wording residuals and two info notes follow (section 4); none is an unsupported or contradicted claim.

## 1. Fixes, finding by finding

| Id | Present at HEAD | Source check | New error |
|---|---|---|---|
| F1 | ms:893-895 | ms:710-714: "in PP pairs at seed 2026 ... 10, 10, 7 and 4 ... none (c = 0)"; "not a sampled effect"; PP defined at ms:691-692 | none; label removed, count kept |
| F2 | ms:887-889 | tr:94-95 "It matched the key significantly more often than the plan route did"; tj:214 | none |
| F3 | ms:161 | nm:26 "Code and licence status comes from the GitHub API (2026-12-03)"; REV-07 csv has no availability cell | see I1 (precision) |
| F4 | no text change by design | covered by F3 | none |
| F5 | ms:165 | ms:6 and the Reproducibility statement (internal); the nm:138 difference is the log's recorded choice | none |
| F6 | ms:634 | ms:606-608 "full diagnostics with hints ... only diagnostic codes and locations"; tr:1079 | none; see R1 for the matching phrase in 7.2 |
| F7 | ms:868 | the same paragraph names engine overlaps, metric failures, the parser fallback and compiler-validated constructs not generated | none |
| F8 | ms:855-856 | the paragraph pairs counts with design limits, so "rest on" holds | none |
| F9 | ms:885 | ms:21-22 "designed to match arm C's median cost (arm D) ... held in Section 6"; dev:233 (item 34) | none; no RC1 property presupposed |
| F10 | ms:892-893 | ms:610-612 "by their error strings ... in the lost raw record" | none |
| F11 | ms:903 | tj:515 and tj:598; both works concern trained generators | none |
| F12 | ms:926 | ms:1035-1036 (8.2 item 5 "no false-refusal measure"); ms:541 (5.4 "false refusals are unmeasured") | none |
| F13 | ms:933-934 | ms:589-592: 0.68 (0.64-0.71) against 0.70, permutation 0.66-0.74 | none; no null asserted |
| F14 (3 places) | ms:955-956, 968-969, 987-988 | ms:708, 768, 651-652 and 1028-1029 | none |
| F15 (2 places) | ms:953, ms:925 | E29 compares located repair and resample at matched budget (round6-plan MG-682 scope; cs:355 "the follow-up to E29"); E29 is listed in Section 6 (ms:834) | none; both sentences bounded to this report |
| F16 (9 cells) | ms:1143-1147, 1149-1152 | cs:290, 310, 330, 351, 373, 411, 433, 450, 468: each "Status: CANDIDATE" | none |
| F16 CS-1 (adapted) | ms:1142 | cs:246-249: "PRIMARY in the REV-14 draft ... Protocol drafted, not registered ... added only if the outcome-blind trigger is met" | none; the adaptation is correct (CS-1 is not CANDIDATE) |
| F17 | ms:1148 | cs:396-397 "same role partition at the same token budget" | none |
| F18 | ms:1149 | cs:411-412 "Must finish before any paid study scores outcomes" | none |
| F19 (2 places) | ms:1137, 1156-1157 | cs:48 "One brief (or one album)"; cs:544-545, two separate rejected rows | none |
| F20 | ms:447 | dev:215 "checked as pass or fail on every test run; no statistic was kept" | none |
| F21 (as instructed) | ms:451-452 | dev:239 (item 36, 2026-12-09, RC1 exploratory supplement) and dev:242 (item 37, 2026-12-09, MIDI lane, "not evidence") | none; see R2 (wording) |

The word diff of 1bda1bbfc on the manuscript holds exactly these edits and nothing else. The changes between
b2b39e3dc and the fix commit (X4/X5 wording in 5.4 and 5.5, "$400" to "400 USD") touch no claim in the register.

## 2. Claim register re-check (148 claims)

Each claim of rev16-placement-factcheck.md section 2 was re-read against the current text and its source.

| Block | Claims | Supported | Unsupported | Contradicted | Changed since the first check |
|---|---|---|---|---|---|
| §4.5 summary of items 26-35 | 10 | 10 | 0 | 0 | F20 wording; F21 sentence added (supported) |
| Table 1, four new columns | 48 | 48 | 0 | 0 | F5 cell; F3 caption |
| Table 7 rows | 6 | 6 | 0 | 0 | F6 (was C) |
| §7.1 new sentences | 4 | 4 | 0 | 0 | F7, F8 (were U) |
| §7.2 per-step paragraphs | 42 | 42 | 0 | 0 | F1 (was C); F2, F9-F15 |
| §7.3 | 18 | 18 | 0 | 0 | F14, F15 |
| §10.3 | 20 | 20 | 0 | 0 | F16 (was U); F17-F19 |
| **All** | **148** | **148** | **0** | **0** | |

Spot checks on unchanged claims: X4 240 of 240 refused and 80 of 80 controls (ms:534-537); stale edits revert every
intervening commit (ms:540); 183 of 229, 48 / 77 / 58 and 79 of 183 (ms:609-617, 684-685); X7 figures
(ms:589-596); 72 of 72 and 60 of 60 (ms:475-476); power figures (cs:56-57); album study about 45 USD per pair
(cs:549). All still hold.

## 3. Constraints

Counted with `python -I` on the file's bytes, using the DOI_RE and ARXIV_RE regexes and the normalisation of
`scripts/experiments/citations.py` (lines 273-275, 281-288).

| Check | Result |
|---|---|
| Lines equal to `## 5. Results` | 1 |
| `r6:` markers | 0 |
| HTML comments (`<!--`) | 0 |
| `[@key]` citations | 0 |
| CRLF | 1334 lines, 0 without CR, 0 stray CR, file ends in CRLF |
| Distinct identifiers | 158 (73 DOI, 85 arXiv); 158 at b2b39e3dc |
| RC1 outcome stated or presupposed | none. Every RC1 mention (ms:1, 3, 22, 41-43, 69, 77, 242, 407-408, 440-452, 788-846, 885, 925, 947-953, 1070, 1100-1103, 1154-1162) is a slot, a scope rule, a registration fact or a conditional ("may inform") |

## 4. Residual findings

### Minor (wording; no claim is wrong)

**R1. §7.2 Revision (ms:924).** After F6, Table 7 says the product sends "codes and locations"; this sentence still
says only "the product's codes", and drops the hints. Not false, but it now reads differently from Table 7 and 5.8.
- Old: `after two, with full diagnostics rather than the product's codes (Section 5.8; counts from the lost raw record).`
- New: `after two, with full diagnostics and hints rather than the product's codes and locations (Section 5.8; counts from the lost raw record).`

**R2. §4.5 (ms:451-452), F21 sentence.** The parenthetical can be read as "not evidence" for both items. Item 36
(dev:239) says the supplement results are exploratory and reported apart, not that they are "not evidence"; only
item 37 (dev:242) says "not evidence".
- Old: `Deviation items 36 and 37 (the RC1 exploratory supplement and the MIDI-lane reallocation, not evidence) were appended on main on 2026-12-09.`
- New: `Deviation items 36 (the RC1 exploratory supplement, reported apart and never pooled) and 37 (the MIDI-lane reallocation, not evidence) were appended on main on 2026-12-09.`

### Info (optional)

**I1. Table 1 caption (ms:161).** The REV-07 check covers every evaluation cell, but not three details inside them
(ByteComposer "15 professionals", DAWZY "21 participants", StruSpec "checker validated"; first report section 2.2).
For full precision:
- Old: `The edit-state and evaluation cells were re-checked against the papers in REV-07;`
- New: `The edit-state and evaluation cells were re-checked against the papers in REV-07 (except three counts and details: 15 professionals, 21 participants, checker validated);`

**I2. Table 11 (ms:829-846).** Item 36 concerns RC1 paid cells but has no row beside SLOT G. It was recorded before any
call, so the "new" placeholder row (deviations added during or after the runs) does not cover it. If wanted, add
before the `new` row:
- New: `| 36 | RC1 exploratory supplement: owner-approved extra paid cells beyond the registered RP-031 and paid-supplement plans, fixed before any call; reported apart from the registered cells and never pooled into a registered estimate | SLOT G |`

Style only, no finding: the F3 caption sentence and the F21 sentence were not re-wrapped, so ms:161 and ms:452 are
longer than the file's usual width.
