# REV-17 recheck of tonight's manuscript text (2026-12-09)

Scope: text added to `docs/lab/paper/manuscript.md` by tonight's five commits d6f21f425, c11dd3f4f, f4d39b61f,
9c7fb731c and 084b19890 (diff `1bda1bbfc..084b19890`, 26 hunks). `git diff 6ebfbb92d HEAD` also holds the REV-16
split and the fix passes between REV-17 and tonight (2,507 changed lines, mostly moved text), so only tonight's hunks
are checked sentence by sentence. Plus the three REV-17 leftovers. Line numbers are manuscript lines at 084b19890 (ms:N).

Method: each changed sentence with a number, citation, locator or factual claim was checked against its repo source.
Only local files were read; no network, no builds, nothing under out/. manuscript.md was not edited.

Counts: **53 ok, 5 wrong, 0 unsourced** (55 tonight items plus 3 leftovers; full list below).

## 1. Wrong items, with fixes (old -> new)

### W1. ms:12, abstract: "test briefs"

Everywhere else the manuscript calls them "development briefs" (ms:1184, 1200), and the owner's own words were
"Exploratory, dev briefs" (candidate-studies.md:54). "Test briefs" can be read as a test set, which this study does
not have. The phrase came from study400-exploratory-design.md:720.

- Old: `It is planned as a pre-specified exploratory study on test briefs`
- New: `It is planned as a pre-specified exploratory study on development briefs`

### W2. ms:1187-1188, Section 10.3: brief authoring stated as done

"had read RC1's results and knew the planned Round 8 changes when it wrote the briefs" says the briefs exist. They
do not: readiness row R04 (dev briefs) is open (study400-readiness.md:93), and r14-brief-authoring.md:5 says "No brief
text exists yet". The same paragraph says "no part of the study has run" (ms:1181-1182). Also, "RC1's results" are not
complete yet. The source says the session wrote this report (study400-exploratory-design.md:183-185).

- Old: `The same session had read RC1's results and knew the
planned Round 8 changes when it wrote the briefs.`
- New: `The same session wrote this report and knows the
planned Round 8 changes, and will write the briefs knowing both; the direction of that bias is unknown.`

### W3. ms:1188-1190, Section 10.3: overlap check stated as done

"The briefs were checked for overlap" is past tense, but the check is a pre-freeze step (study400-exploratory-design.md
section 2.3, lines 220-229). The briefs are not written (R04 open) and the audit tool MG-1110 is only placed
(study400-readiness.md:78).

- Old: `The briefs were checked for overlap with RC1's tuning prompts, the
product's prompt kit and the request templates, but not with RC1's holdout prompts`
- New: `Before the freeze the briefs will be checked for overlap with RC1's tuning prompts, the
product's prompt kit and the request templates, but not with RC1's holdout prompts`

### W4. ms:1200-1201, Section 10.3: "releases the paid family" inverts the sealed rule

In the sealed rule, "Release" means "no F2 arm runs; all held money is released; F2 is reported as 'not run'"
(study400-funding-triggers.md:28, :154). The rule gives Release because T5 (withheld set and custodian certificate)
cannot be met (study400-exploratory-design.md:50). The manuscript sentence reads as if the rule lets the paid family
run. The next sentence then says the paid block runs only by the owner's choice, which contradicts it. The phrase came
from the proposal text at study400-exploratory-design.md:743.

- Old: `The sealed funding rule then releases the paid family,
because no withheld set exists.`
- New: `The sealed funding rule then gives "Release": under it no paid
family runs and its held money is released, because no withheld set exists.`

### W5. ms:1209, Section 10.3 table, CS-1 question: "(H2, primary)" and "(H1, tested secondary)"

The exploratory design has no primary test and no tested secondary. H2 is the headline estimate, H1 a secondary
paired difference, and p values are descriptive (study400-exploratory-design.md:43-45, :76, :106-108). The design lists
"H1 ... is a tested secondary" among the power and alpha sentences that go (study400-exploratory-design.md:773-774). The
status cell of the same row already says "exploratory".

- Old: `than regenerating the whole song (H2, primary), and does it keep locked material intact more often (H1, tested secondary)?`
- New: `than regenerating the whole song (H2, the headline estimate), and does it keep locked material intact more often (H1, a secondary estimate)?`

## 2. Advisory (not counted)

- ms:471-483, "Summary of items 26-40". deviations.md now has item 41 (Round 8 merges into main after the evidence lane;
  deviations.md:254, commit 74914b0cf, 20:47 EST, after these hunks were written). Item 41 also says reproduction steps
  W, Linux and macOS use only the frozen commit 3190b5597, the bin-root and the stored outputs, never main. Nothing
  in the summary is wrong. If the integrating agent wants it complete, a possible addition after "...reports an RC1
  result.": `Item 41 lets Round 8 merge into main once the evidence lane has ended, and keeps steps W, Linux and macOS
  on the frozen commit and stored outputs.` Then the heading becomes "Summary of items 26-41".

## 3. Items checked ok (source file:line)

Abstract and introduction
1. ms:10-12: the 400 USD study does not take up the primary question; narrower questions on scoped regeneration and
   declared context. candidate-studies.md:261-263, :512-513; study400-exploratory-design.md:43-45.
2. ms:13-14: paid pilot up to 28 USD first; further spending is a separate owner decision on fixed arithmetic.
   study400-funding-triggers-amendment-001.md:9; study400-exploratory-design.md:49-53.
3. ms:22-24: five output levels (Section 2); "sixteen systems". Table 1 rows ms:194-205 name 16 systems; ms:160.
4. ms:26-29: no matched-budget arm; arm C against arm D held in Section 6. deviations.md:233; ms:1121-1122.
5. ms:47-49: 79 of 183; 2 of 24; same-pitch overlaps. ms:580-582, ms:716-717.
6. ms:79-82: primary question quoted. researchquestions.md:3 (exact match).
7. ms:86-89: registered contrast held; SLOT G placeholder. ms:830-858.
8. ms:116-122: 183 of 229, two repair turns, 8 overlapping notes. ms:640-651, ms:713-714.
9. ms:122: planned Windows, Linux and macOS steps, none run. ms:1258-1270.
10. ms:128-130: 79 of 183 (5.8); 2 of 24 (5.5). ms:580-582, ms:716.
11. ms:131: 18 of 23 non-default names. ms:537; technical-report.md:765.
12. ms:132: post-run placeholder. Placeholder only.

Section 2
13. ms:186-189: three details not re-checked in REV-07. rev16-placement-factcheck.md:64; rev16-factcheck-recheck.md:100.
    Also present in the local extracts: ByteComposer pdf/arxiv-2402.17785.txt:420-424 ("15 volunteers", "professional
    musicians"); DAWZY pdf/arxiv-2512.03289.txt:209 ("21 participants").

Section 4.5
14. ms:471-480, items 26-35 (13 entries, 1 of 672, 30 runs, 2 of 288, 600 s, margin, measured cost, pinned id).
    deviations.md:221-236; Table 11 ms:868-877.
15. ms:479-481, item 36 (reported apart, never pooled). deviations.md:239.
16. ms:480-481, item 37 (MIDI lane, not evidence). deviations.md:242.
17. ms:481-483, items 38-40 (W same host, Linux same host, macOS second host, same team; none run).
    deviations.md:245, :248, :251; rev13-reproduction-plan.md:18-22.

Section 5.8 and 6
18. ms:662, Table 7 failed-cells source cell. ms:641-643.
19. ms:695-696, step W covers RC1, not X8; same-host repeatability. deviations.md:251.
20. ms:878, Table 11 row 36. deviations.md:239 ("recorded before any call").

Section 7
21. ms:907-913, Scope paragraph (replay, temperature 0, 400 USD study does not test the question). ms:1129-1130;
    candidate-studies.md:563-565.
22. ms:957-958, "full diagnostics and hints rather than the product's codes and locations". technical-report.md:1079,
    :1744; Table 7 ms:665.
23. ms:982-983, SLOT I re-execution sentence. Placeholder only.
24. ms:1025-1027, none of the planned steps is the same-binary second-machine test. deviations.md:245-251;
    rev13-reproduction-plan.md:20-22.

Section 9
25. ms:1130-1131, item 10: macOS leg reruns RC1 offline inputs, not X1 or X8, under tolerances.
    deviations.md:248; rev13-reproduction-plan.md:48-54.
26. ms:1132-1134, item 11: same team; A-ind is an independent host, not group. deviations.md:248.

Section 10
27. ms:1152-1154, Section 10 lead; touches 10.2 item 3 only. ms:1175; design section 1.1.
28. ms:1168-1170, item 1: not in the 400 USD study. candidate-studies.md:563-565.
29. ms:1181-1183, not registered, no money committed, 28 USD after O17. amendment-001:9;
    study400-exploratory-design.md:319, :531.
30. ms:1183-1184, staged plan, then "Exploratory, dev briefs" (2026-12-09). r14-brief-authoring.md:8;
    candidate-studies.md:54-56.
31. ms:1184-1187, research session writes every brief; same model family. study400-exploratory-design.md:178-183.
32. ms:1190-1191, holdout prompts not checked, nobody handles them. study400-exploratory-design.md:227-229.
33. ms:1191-1192, freeze by sha256 before A5 if ready, else before any A5 output and the first paid call.
    study400-exploratory-design.md:237-241.
34. ms:1193-1194, order from a hash of the frozen list; author could compute it. study400-exploratory-design.md:249.
35. ms:1194-1196, F1 B vs C at 0 USD; A5 nine briefs, engine-only. study400-exploratory-design.md:74, :312.
36. ms:1196-1198, F2 S, W, S-nolock on E. study400-exploratory-design.md:72-73.
37. ms:1198-1200, paired differences with 95% intervals; p values descriptive, no multiplicity family.
    study400-exploratory-design.md:43-45, :106-108.
38. ms:1200-1201, arm D held until A5; study arms are not RC1's arms. candidate-studies.md:512-513.
39. ms:1200, pilot on 10 development briefs within 28 USD. study400-exploratory-design.md:514.
40. ms:1201-1202, paid block only by the owner's choice in the one decision record; arithmetic fixed before A5;
    60 to 150 briefs. study400-exploratory-design.md:51-53, :473-475; candidate-studies.md:68.
41. ms:1203, results hold for this list only. study400-exploratory-design.md:745.
42. ms:1209, CS-1 status cell. candidate-studies.md:261-263.
43. ms:1210, CS-2 status cell (T3 and T4). candidate-studies.md:321-322.
44. ms:1211, :1213, :1214, CS-3, CS-5, CS-6 not in the study. candidate-studies.md:412, :563-565.
45. ms:1219, CS-11 status cell. candidate-studies.md:512-513.
46. ms:1224-1225, album study about 45 USD per album pair. candidate-studies.md:600.
47. ms:1225, any design under 60 briefs; n above 150. study400-exploratory-design.md:750; candidate-studies.md:608.
48. ms:1226-1228, T3 within-arm noise count, T4 lock-refusal share; neither a contrast. study400-funding-triggers.md:100-121.
49. ms:1230-1232, RC1 cost, guard refusals and test-retest only as sensitivity rows. study400-funding-triggers.md:112,
    :185-188.
50. ms:1233, RC1 had no matched W or S-nolock arm. candidate-studies.md:307.
51. ms:1234-1236, interval 0.09 to 0.25 wide at n = 100 (plus or minus 0.05 to 0.13). Table at
    study400-exploratory-design.md:134-141 (H2 0.12/0.21/0.25, H3 0.09/0.19/0.23 at n = 100).
52. ms:1236-1237, refused scoped plans can move H2 to zero. h2-h3-power-check.md:56, :89.
53. ms:1238-1239, F1 interval 0.05 to 0.14 at n = 100. study400-exploratory-design.md:166.
54. ms:1258-1270, reproduction order paragraph (owner order; W exact equality, zero paid cost; Linux three legs;
    macOS unpatched, tolerances fixed first; only macOS on a second machine). technical-report.md:1800-1811;
    deviations.md:245-251; rev13-reproduction-plan.md:18-22, :48-54.

Wrong items counted above: W1 (in item 2's sentence), W2, W3, W4, W5. Items 1-54 less W1's sentence give 50 ok
tonight-items; with the three leftovers below, 53 ok.

## 4. REV-17 leftovers

- **"MIDI cannot represent"**: 0 occurrences in manuscript.md (`grep -c`). ok.
- **C17 years**: the manuscript carries no C17 year range. C17.json:493 (must_answer response, fix 5 applied, wording
  log :1948), assertionoutline.md:886 and argument-nodes/C17.md:3 all say 2018-2023. The remaining "2018-2021" and
  "2018-2022" strings in C17.json are wording-log history (:1881, :1885, :1928, :1939, :1944-1948) and a red-team
  finding's own text (:534), which should stay as recorded. ok.
- **Okuda and Jo Zenodo id**: ms:1377 cites doi:10.5281/zenodo.8329764 as the concept DOI and 8329765 as the version
  read. Matches rev17-leftovers.md:54-64, sources.csv:649, SOURCES.md:973 and the local file
  pdf/zenodo-8329765-okuda-aimc2023.txt (authors Tomoki Okuda and Kazuhiro Jo, AIMC 2023). ok.
