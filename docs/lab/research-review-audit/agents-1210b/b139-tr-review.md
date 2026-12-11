# b139: peer-style line review of `docs/lab/paper/technical-report.md`

Reviewer: doc-only research agent, non-writer (AI-assisted, internal; not peer review). 2026-12-10. Input: TR at
research/paper HEAD e63f64930 (2,062 lines; line numbers below are at that commit, after b138's 75b5553dc). Rules kept:
outcome-blind (no RC1 outputs, no `cells.jsonl`, no MidiGenesis-out, no rulings file); no holdout path; no builds,
binaries, tokens or commits; no existing file edited. Findings already raised by b115 (TR line review) or b133
(manuscript/TR consistency) are not repeated; manuscript-only issues (b118) are not repeated.

## Counts

| Item | Count |
|---|---|
| Findings | 17: blocker 0, major 5, minor 12 |
| Numbers / locators spot-checked against the cited file, line or sha | 61 (58 verified, 3 refuted: F7, F8, F9) |
| Reproduction paths and presets checked (`ls`, `git show`) | 41 paths resolve; presets `windows-msvc(-release)` at f30c9b8d and `linux-gcc(-release)`, `macos-appleclang(-release)` at 3190b5597 exist |

## Major

**F1. No reading guide for the two evidence bodies (structure).** Lines 3-23. The title says "RC1 technical report",
but Sections 1-6 and 8-10 are the first-revision offline audit (X1-X8, pin f30c9b8d, 2026-12-03/04) and Section 7, the
only RC1 section, is three empty slots. An outside reader meets X1-X8, P1a, MG-286, RC1, the frozen build 3190b5597 and
E-numbered entries with no map. Proposed, insert after the Numbering paragraph (line 23):
"**Reading guide.** This report holds two bodies of evidence. (1) The first-revision offline audit, X1-X8, run on the
pinned build `f30c9b8d` on 2026-12-03 and 2026-12-04 (UTC): Sections 2-6 and 8-10. No language model was called;
X8 replays recorded plans. (2) The RC1 exploratory runs on the frozen build `3190b5597`: Section 7 (filled after the
runs) and Section 11. Section 1 (related work) and Section 12 (verification notes) serve both. Read the manuscript
first; this report holds the detail."

**F2. Internal identifiers used without definition (readability).** Undefined at first use: REV-16 (5), REV-04 (1093),
REV-13 (1971), 10A.4-4 (850), 10A.4-6 (1975), EP-25 (1419), OD-R8-1 (1489), R6-242 (1468), RP-179/RP-185 (327), C12-R3
(639), P1a (629), "reason", "counted link" and "argument node" (157, 501, 1849), O-1..O-6, M-1..M-4, RL-1, G-1/G-2
(1449-1506), "bin-root" (1944), Track A/A-L1..A-L3/A-ind (1958-1965), MG-NNN ids throughout. Proposed: add a
"Glossary" subsection after the Terminology line (25) with one line each, e.g. "REV-N: research review item N of
2026-12-09, file `docs/lab/research-review-audit/revNN-*.md`"; "10A.4-N: item N of steering section 10A.4";
"reason: one of the four supporting propositions of a claim C01-C20; a counted link is a literature work that passed
the link review (Section 10)"; "O-, M-, RL-, G- rules: the rules of `v2/decision-rules.md`"; "P1a: the earlier pilot
P1 (`docs/lab/p1`), not the P1 production lane"; "bin-root: the folder of frozen RC1 binaries listed in manifest
`cddd8b152`". Then use the glossary term at first use.

**F3. The per-role silent offline fallback already exists at the pin; the TR scopes it to RC1 only.** Limitation 14
(1657) says the defect is "in the RC1 build" and "does not touch X1-X7". At f30c9b8d the same path exists:
`src/orchestration/role.cpp:400` (`failWith("answer truncated at the token budget")`), `role.cpp:260` (provenance
label "; fallback: <reason>"), `src/orchestration/specialist_util.cpp:162-165` (sets `ProvenanceSource::Offline`). So the
exploratory provider counts of Section 6.11 and Table T10 (MG-375 "merged" windows, P1a and MG-607 "proposals
applied", role tool calls) may include offline-filled role parts; Section 2.5 (roles) and 2.1 step 5 do not say so.
X1-X8 are unaffected (no model call; X8 replays plans). Proposed: (a) in limitation 14 replace "in the RC1 build" by
"in the RC1 build, and by the same code path already at the pin (`role.cpp:400`, `:260` at f30c9b8d)"; (b) append to
the Table T10 caption: "Role outcomes may include parts filled by the offline generator after a refused role answer;
the records do not count them (limitation 14)"; (c) append to Section 2.5: "A role answer refused by the provider path,
for example one truncated at the token limit, is replaced by the role's offline generator; the provenance label
records it, but the run records do not count it (Section 9.2, limitation 14)."

**F4. Section 11 contradicts Table T2 and the repository (reproducibility).** Line 1927: "Running the X1 census in CI
is future work." T2 row "(reproducibility) X1 census in CI" (641) says abe6b4e4 added `regression.x1_census`; it is
registered at `tests/regression/CMakeLists.txt:94` with `tests/fixtures/x1_census/hashes_v1.tsv` and `hashes_v2.tsv`.
Line 1930: the fixture hashes "fail on a default Windows checkout"; T2 row 640 says `.gitattributes` (abe6b4e4) fixed
this (20 of 20 match). Line 1923: CI is "windows-2022, Visual Studio 2022"; now only the build job is windows-2022 and
the test job runs on windows-2025 because "on windows-2022 core.r7_stats_portable_math, ... fail by one ulp"
(`.github/workflows/windows-ci.yml:153-156`), a measured runtime-library dependence that bears on limitation 10.
Proposed for 1923-1931: "At the pin, continuous-integration builds (windows-2022, Visual Studio 2022, Qt 6.8.3) and
study builds (Visual Studio 2026, Qt 6.11.1) passed the same pinned MIDI hashes when CI was green: 21 SMF hashes of the
MGL corpus (2 using `contour_wave`) and 26 song hashes through default humanisation. This is agreement across two
toolchains on one operating system family, not a cross-machine study (deviation 18). Since then the CI test job runs
on windows-2025, because four statistics tests differ by one ulp under the windows-2022 runtime library
(`.github/workflows/windows-ci.yml:153-156`); output identity therefore depends on the runtime library, as limitation
10 states. The X1 census now runs in CI for the current main build, not the pinned one (Table T2). At the pin the
fixture hashes were of LF files and failed on a CRLF-converting checkout (0 of 20); `.gitattributes` now keeps them LF
(Table T2)."

**F5. Audit items 24 and 25 are unlabelled in Table T2, so the T2 counts contradict Section 6.10.** Line 612: "The
22 rows cover 21 audit item numbers and seven changes without one." Section 6.10 (1350, 1364) says items 24 and 25
came from the X8 analysis and are fixed. In `docs/lab/round6/paper-code-mismatches.md:233` item 24 is the "X8
rule-parser key and tempo reading" and `:239` item 25 is "Decompile drops same-pitch overlaps": the T2 rows at 636
"(X8)" and 638 "(X5, X8)". Proposed: label those rows "24 (X8): rule-parser key and tempo reading" and "25 (X5, X8):
decompile of same-pitch overlaps", and replace the sentence at 612 with: "The 22 rows cover 23 audit item numbers
(items 1-25 except 16 and 17, which need no code change) and five changes without one."

## Minor

**F6. Liu and Tang locator attached to the wrong numbers.** Line 57: "(Liu and Tang 2026, Table 23)" closes the
0.970 / about 0.38 sentence, but the evidence register places those in Fig. 1 and Sec 5.2, and Table 23 holds the metre,
length and key figures of the next sentences (`paper/evidence/literature/C01.json`; b128 lines 62-65). Proposed:
"... only about 0.38 (Liu and Tang 2026, Sec 5.2). Across families ... scored at most 0.248. On length they scored at
most 0.281. ... the two strongest scored 0.719 and 0.767 on it (Table 23)."

**F7. Locator off by two (refuted).** Line 413: `src/gui/mainwindow.cpp:1342`. At f30c9b8d the account pool is wired
at `:1344` (`o.accounts = pool;`); `:1342` is `o.claude = jc;`. Replace with `src/gui/mainwindow.cpp:1344`.

**F8. "passed 2007 of 2007" (refuted as worded).** Line 1946. CTest prints "100% tests passed" with skipped tests in
the total; the sibling gate log on the same line of builds skips 4 Release tests and 1 core test by design
(`paper/v2/reproduction-C.md:64-66`). Replace "passed 2007 of 2007 Release and 921 of 921 core tests" with "reported no
failed test of 2007 Release and 921 core tests (tests skipped by design are in these totals)".

**F9. Untraceable count, and a possible conflation (refuted as sourced).** Line 913-914: "The X8 plans wrote 6 of 21
PARAM energy values and 468 of 899 section ENERGY values at 0.5 or lower, where drum output is identical." No result
file or script holds 21, 6, 899 or 468; they appear only in review notes (`archive/review-wave2/answers-H3.md:58`).
X3's threshold is for the drum `energy` parameter in isolated previews; that section ENERGY reaches it 1:1 is not
shown. Proposed: cite the computation (script and commit) or replace with "Many X8 plans wrote energy values at 0.5
or lower, where X3 found drum output identical in isolated previews (count not recomputed from a committed file;
whether section ENERGY maps 1:1 to the drum `energy` parameter is not checked)."

**F10. Stale scope sentence.** Line 608: "Every experiment ran on the pinned build `f30c9b8d`". RC1 entries ran on
3190b5597 (Section 11). Replace with "Every X1-X8 experiment ran on the pinned build `f30c9b8d`".

**F11. Table T11 status undated.** Line 1517: "eight arms that this paper could not run" and "Blocked (provider)" in
rows RQ01, RQ04, RQ05, RQ11. Paid caps were later approved for RC1, so "for want of a cap" no longer explains why they
did not run. Proposed for 1517: "At the first revision (2026-12-04), the analysis plan listed eight arms that could not
run. None became an RC1 entry, except that E31 registered the RQ18 arms (row RQ18). Five needed provider calls or a
product feature at that time; three are deferred." Rename the column value to "Blocked at the first revision
(provider)".

**F12. Overclaim in the first-revision conclusion.** Line 1776: "Everything after the model's output can be
re-executed on the same build and machine." Role tasks after the plan call the model again (Section 2.1 steps 5-6), and
X8 re-executed compiles only. Replace with "The compile step after an accepted plan can be re-executed on the same
build and machine (X1, X8)."

**F13. Unsourced assertion.** Line 826: "but LM Studio is not such a design." No source. Replace with "and we found no
documentation that LM Studio serves deterministically."

**F14. Ambiguous cell.** Table T6, line 1016: "no (11/24)" while the text (1028) says 13 of 24 moved. Replace with
"no (11 of 24 within 0.05)".

**F15. Present tense for fixed or unknown-state items in the wave-1 list.** Line 1818: "the four chaotic maps and at
least six further generator files call library transcendental functions": b9fd5893 replaced them in the sampler and the
four chaotic engines (T2 last row). Line 1822: "A fix and an end-to-end refusal test are planned after the pin": no
status given. Proposed: "called (at the pin; the sampler and the four chaotic engines were replaced by a portable
implementation after it, Table T2)"; and "A fix and an end-to-end refusal test were planned after the pin; their
status is not reported here."

**F16. Limitation 14 is misplaced and cites a working note as code evidence.** Line 1657 sits under "9.2 Limitations
(first revision)" (X1-X7) and is one 1,600-character line. Its code reading cites
`agents-1210b/b81-mg1141-1142-acceptance.md`, an agent note. Proposed: move it to a new "9.2a RC1 limitation" heading
(or mark it "(RC1)"), wrap it, and cite the code directly: "`src/orchestration/role.cpp:265-276` (fallback label),
`coordinator.cpp:312-321` (offline engine as proposal author) and `coordinator.cpp:518-535` (first provenance only) at
3190b5597", keeping b81 as a secondary pointer.

**F17. Which is the sixteenth?** Line 37-38. Replace "We read SeraEdit (Gao 2026) from the author's deposit" with
"The sixteenth, SeraEdit (Gao 2026), we read from the author's deposit".

## Numbers and locators spot-checked (verified unless marked)

- Sec 2: 1,059/468 at 8e738030 = parent of f30c9b8d; 292; 126 = 101+9+16; 70 = 65+5, README 69; 66/5/108 (`baseline.md:16,
  53-59`); both exe sha256 and "MSVC" in `artifact-manifest.json`; `llm_song_plan.h:46-50`; 21 `FailureKind`s
  (`provider.h:83-88`); `keyfile.cpp:373-392`; `retry_policy.cpp:60-76, 94`; `ranking.cpp:142-157`;
  `model_parameters.cpp:242-246`; `diversity_search.cpp:187`; `campaign.cpp:159`; `mainwindow.cpp:1342` (refuted, F7);
  62.24, 9.46/21.72 USD (`baseline.md:160-162`); 148,284/156,372 and Q1/Q3 codes (`p1/RESULTS.md:14-17`).
- Sec 4-5: T2 date split 10/8/4 (19 commit dates); 8e671c2c 04:36:45Z; 54 deviation entries; 1,096 = 336+144+616,
  26.8 s, 2,387, 132 s (`experiments.md:134-136`); `preregistration.json:10, 23-28`; `stats.py` two-sided;
  `x12_analyze.py:53-73`; `x12_run.py:52` at 1420d236b, `:57` at HEAD.
- Sec 6: McNemar 7.6e-6/0.00195/0.0156/0.125 and 8.13 expected non-dominated (recomputed); X7 0.68 (0.64-0.71), tau
  0.42, 62%, null 0.663-0.737 (`experiments.md:214-216`); `x8-results.json:2-25` inputs per arm, measure-5 realised
  28/26/30/25/23/19/13/12, 229 unique keys; `x8_run.py` d666df97 = CRLF bytes at f35e7e9c5 (recomputed), lines 35-51,
  41-44, 62-65, 95, 166-170; taxonomy 9/37 (`:375-379`), claude 2, qwen 7; census 46; T8 b-c = LLM minus proxy in 16
  rows; `fact-audit-D.json:877`; 0f939fec, d1a4b24a, 826ebb787 times; diff 10 files +164/-19, 315/233 commits, 186
  files; 79 = 38+23+5+13; 137 = 54+40+26+17; 8 = 3+5.
- Sec 10-11: `validation-report.md:6-9`; `research.md:21`; `search-design.md:46`; `integrate.py:278-284, 364, 482`;
  `claim-evidence-matrix.csv:96, 122`; 63, 49, 586 sums; blob 874881e3, sha256 f3557d99, 47 lines / 46 files at
  cddd8b152; 2007/921 (wording refuted, F8); 3f9a0d94f 18:31, 6834610c2 20:25 EST.
- Literature (register): Liu and Tang nine values (`C01.json`; locator F6); Zhang 14.2% (`C04.json`); Pillai 60 in 11
  (`C09.json`); Rover 22.1/95.6% (`C20.json`); Atil up to 15% (`C01.json`).
