# b118: line-by-line internal review of the manuscript

Reviewer: doc-only research agent b118 (internal, AI-assisted; not peer review). Date 2026-12-10, about 15:45-16:20 EST.
Target: `docs/lab/paper/manuscript.md` on research/paper at 2b53c3a4d (1,887 lines), all sections read; numbers
checked against cited sources. Outcome-blind: no run output, result table, cells file or MidiGenesis-out path was
opened; no result value is added or inferred. Rulings read only §79-§99 (by line range). No holdout path opened.

Severity: blocker 0, major 8, minor 21. Number checks: 52 (V 44, R 5 with one also U, U 3: outside the readable
rulings range or not re-derivable). Line numbers are manuscript lines at 2b53c3a4d.

## Findings

### Major

1. **§6.1 (l. 934), rulings pin predates the cited sections.** "rulings §N is section N of ... `rulings-2026-12-10.md`,
   at 4227c8866". At 4227c8866 the file ends at §82, yet the text cites §86, §87, §89 (implicitly), §94-§99. Every such
   citation is unverifiable at the stated pin.
   Replace: "at 4227c8866" -> "at <the research/paper commit that contains §99 or later; re-pin at each fill>".

2. **§4.5 (l. 539 "Summary of items 26-50"), Table 11 (l. 1013-1046), §8.3 item 19 (l. 1464): deviation items 51 and
   52 are missing.** main's `deviations.md` has item 51 (P1 lane on key 4, patched optimised build, cap up to 195 USD)
   and item 52 (E39 runs its dependency closure as sub-runs; E39-r2 stopped before E43/E63; owner disclosure, §94/§95).
   Replace: heading -> "Summary of items 26-52"; add after the item 50 sentence: "Item 51 records the P1 production
   lane on key 4 (Section 6.4). Item 52 discloses that the frozen runner runs E39's registered dependency closure as
   sub-runs, against its registered 'no new CLI run'; E39-r2 was stopped before E43 and E63 (Slot D)." Add Table 11
   rows: `| 51 | P1: MIDI production lane on key 4, separate p1 stream on the patched optimised build 65bcd68d7 + 0a05f7f21, cap up to 195 USD; not evidence, not RC1, not pooled | Section 6.4; SLOT K |` and `| 52 | E39: the frozen runner sub-runs E39's registered dependency closure, contradicting "no new CLI run"; E39-r2 stopped before any E43/E63 sub-run; no sub-run is reported as its entry | E39; SLOT D |`.
   §8.3 item 19: "(items 32-50, Table 11)" -> "(items 36-52, Table 11; items 32-35 were fixed before any paid call)".
   Slot D (l. 954-956): add "(deviation item 52)" after "stopped before any sealed entry started".

3. **§4.5 l. 551 and Table 11 item 41 (l. 1036): the merge condition is stated as current, but the owner superseded its
   timing on 2026-12-10.** Rulings §80 records the owner's "Now, beside the runs (Rec.)" (13:21 EST): gating and
   consolidation into main started beside the runs, with gates avoiding quiet windows and never touching the bin-root.
   The text still says merging waits until R-1..R-6 and all 40 offline entries are recorded.
   Add after the item 41 sentence (l. 552): "On 2026-12-10 the owner moved this start forward: merges and gates run
   beside the runs, outside the quiet windows and never on the frozen bin-root (rulings §80). Build and gate load
   beside offline entries is covered by Section 8.3, item 4." Same clause in the Table 11 row; if a deviation item
   records it, cite that number.

4. **§8.3 item 23 (l. 1483-1485): the cost gap does not add up.** "exceed the key-ring total by about 12.57 USD: about
   4.20 is T2's 22 zero-token credit refusals ... and about 6.40 USD is still unexplained". 12.57 - 4.20 - 6.40 = 1.97
   USD is neither explained nor called unexplained. (§62 not readable under this review's scope; R.)
   Replace with the §62 breakdown in full, e.g. "about 4.20 is ...; about 1.97 is <named item from §62>; about 6.40 is
   still unexplained", or correct the 12.57 total. Align Slot G (l. 994-996) with the same figures.

5. **§6.4 P lanes (l. 1083-1084) contradict l. 1081 and rulings §99.** "never pooled with RC1, with each other or with
   any study above" vs "one labelled pooled sensitivity row only, §99" (P2 with O). TR Section 7.2 (l. 1508) states the
   exception correctly.
   Replace: "never pooled with RC1 or with each other, and never with any study above except P2's one labelled pooled
   sensitivity row with O (rulings §99)".

6. **§6.4 P1 (l. 1078-1080): the cited rulings do not support the stated cap and build.** Cited "§80-§87 and §99"; §85
   sets P1 at 120 USD; the 195 cap is §89, the patch label §90-§91 (0a05f7f21 in §91), and §89/§91 make it "195.00 or key
   4's verified room less 2.00 [or 5.00], whichever is lower".
   Replace: "research rulings 2026-12-10 §80-§87, §89-§92 and §99; deviation item 51" and "cap 195 USD" -> "cap up to
   195 USD (key 4's verified room less a margin if lower)".

7. **§8.3 item 13 (l. 1432-1433): claim stronger than the evidence.** "X8 replays answers from one older version of
   each model". The MG-286 Claude cells and the paid lines carry the same id string `claude-opus-5-5` (Section 5.8,
   item 35); the same item says identity behind an id cannot be checked. "Older version" is not shown.
   Replace: "X8 replays answers recorded on 2026-12-01/02 under the same Claude id string (and one Qwen build); whether
   the model behind that id changed since cannot be checked".

8. **§3.5 (l. 339): wrong code locator for the role fallback.** `specialist_util.cpp:163-164` at f30c9b8d is
   `providerCommentary` (commentary text marked offline when the answer fails), not the role's musical part. The musical
   fallback sites are e.g. `src/orchestration/melody_specialist.cpp:218-222` (fallback lambda) and
   `lead_composer.cpp:543-547`. (Severity major because §8.2 item 19 and Slot fill-ins lean on this disclosure.)
   Replace: "(`src/orchestration/specialist_util.cpp:163-164`; ...)" -> "(for example `src/orchestration/melody_specialist.cpp:218-222` at f30c9b8d; commentary text falls back the same way, `specialist_util.cpp:162-164`; ...)".

### Minor

9. **§10.3 (l. 1677): width does not follow the stated formula.** "about 0.09 to 0.25 wide ... (D of about 0.07 to
   0.43; ... 1.96 sqrt(D/n))". At n = 100 the formula gives 0.104 to 0.257. Replace "0.09 to 0.25" -> "0.10 to 0.26"
   (or give the D that yields 0.09). The F1 figures (0.05 to 0.14) check.
10. **§10.3 (l. 1666): "about 45 USD per album pair, so 10 albums exceed the cap".** 10 albums = 5 pairs = about 225 USD,
    under 400. Source (`candidate-studies.md:600`) has the same wording. Replace "10 albums" -> "10 album pairs (about
    450 USD)".
11. **§8.2 item 18 (l. 1354): "all 807 cached PDFs".** TR Table T12 row: 868 archived files, 807 distinct contents.
    Replace -> "all 807 distinct cached PDFs (868 files)".
12. **§10.2 item 4 (l. 1598): stale count.** "all 110 metrics" -> "all metrics in the current registry (124; 110 in the
    unpinned inventory)", matching §8.2 item 16.
13. **Undefined "T6" (l. 944, 971, 999, 1499),** easily read as TR "Table T6". Define at first use: "T6 (the research
    closeout review step at which slots are filled)" or name it "the T6 closeout".
14. **Undefined acronyms/ids:** DAW (l. 177: "digital audio workstation (DAW)"), GM (l. 380: "General MIDI (GM)"), MOS
    (Table 1: "mean opinion score (MOS)"), MDE (l. 960: "minimum detectable effect (MDE)"), RP-031 (l. 54: "RP-031 (the
    registered paid research run)"), OD-R8-1 (l. 971: "owner decision OD-R8-1"), REV-nn (l. 95: "REV-09, an internal
    review audit"), M3 (l. 1043: "frozen-build MIDI batch M3 (20 briefs x seeds 4-5)"), R-1..R-6 (l. 551: "paid
    supplement blocks R-1 to R-6").
15. **Used before defined:** "Slot K" (l. 993, 1040; defined l. 1087), "A5" (l. 1627; defined l. 1632), "T3 and T4"
    (l. 1652; defined l. 1669). Add a forward pointer at first use ("Slot K, Section 6.4"; "A5, the free engine-only
    pilot below"; "pilot triggers T3 and T4 (below)").
16. **Path bases are mixed:** `research-review-audit/...` (base docs/lab), `v2/...`, `exp/...` (base docs/lab/paper),
    `paper/final-audit.md` (base docs/lab), `agents-1210b/...` (base research-review-audit), `llm_song_plan.cpp:155-166`
    (no directory). State once "paths are relative to docs/lab unless they start with src/ or scripts/" and write
    `paper/v2/...`, `paper/exp/...`, `research-review-audit/agents-1210b/...`, `src/orchestration/llm_song_plan.cpp:155-166`.
17. **Slot D (l. 946): "and is not rerun (rulings §79)"** describes E44-r2-analysis, which is itself the rerun. Replace
    -> "and is not rerun a second time (rulings §79)". Its placeholder "[post-run: the rerun's status.]" should read
    "[T6: the one sentence fixed in rulings §79.]" (same at §8.3 item 27, l. 1501).
18. **E52 asserted vs conditional.** Slot E (l. 972-974) keeps p = 1 "if the result file confirms that no estimate
    exists", but §8.3 item 15 (l. 1444) asserts "E52 has no estimate: its registered guard refused the cluster
    bootstrap". Make item 15 conditional to match: "E52's registered guard can refuse the cluster bootstrap; its status
    and reason are taken from its result file (Slot H)", or cite the ruling that fixed it.
19. **"30 development prompts" (§5.8, §8.1) vs "30 tuning prompts" (abstract l. 45, §7.1 l. 1118, §8.3).** If these are
    the same P001-P030 set, say so once at §5.8: "30 development prompts (the tuning prompts P001-P030 of RC1)".
20. **§8.3 item 1 (l. 1381): "The P lanes ran on the builds their rulings name".** P2 and P5 GO were still conditional
    under §99. Replace "ran" -> "run (or are set to run)".
21. **§8.3 items 2 and 29 (l. 1382-1384, 1509):** P1 and P2 briefs come from the isolated brief writer (§85, §86), not
    the research session, and number about 280 + 50. Add: "P1 and P2 briefs came from a separate isolated brief-writer
    session that saw no run output (rulings §85-§86)"; item 29 -> "thirty tuning prompts, twenty MIDI-lane briefs and the
    P-lane brief pools".
22. **§6.1 (l. 927): label list omits "not run / not estimable".** Replace "observed, product test or exploratory
    association" -> "observed, product test, exploratory association or not run / not estimable".
23. **Duplicated passage x3:** "RR's A, B, C and D lines are post-RC1 samples. They are reported only in Slot K, never
    added to Slot G's arm rows ..." at l. 993, 1069 and Table 11 item 45. Keep it in §6.4 RR and Table 11; in Slot G
    replace with "RR lines: Slot K only (Section 6.4)".
24. **Repeated 400 USD re-scoping sentence** (l. 12, 31-32, 86-88, 1134, 1564, 1575, 1609-1620). Keep the full text in
    §10.3 and Section 9 item 24; elsewhere use "its primary is not yet decided (Section 10.3)".
25. **Front-matter pronouns (l. 12):** "It is the next study. After RC1 the owner steered its primary ... It is a draft"
    - "It" switches referent. Replace the second "It is a draft" -> "The 400 USD study is a draft".
26. **§5.12 (l. 915): "needed 23 corrections"** while the count is 23 items for 20 distinct issues (l. 911). Replace ->
    "needed 23 corrections (20 distinct issues)".
27. **Owner listening protocol cite:** §6.4 (l. 1093) "amendments O4 and O8" vs §8.2 item 16 (l. 1345) "amendment O4".
    Use "O4 and O8" in both.
28. **TR alignment (§3.6, l. 352-353):** manuscript "at least 18 repository tests (13 recovery, archive and crash tests
    and 5 journal and checkpoint tests)"; TR Section 3 (l. 455) gives only "13 recovery and archive tests". Add the 5
    journal and checkpoint tests to TR l. 455 (TR fix, not a manuscript fix).
29. **§1 line 9 and §6.4 l. 1092: status of the listening session.** §8.2 item 16 says it "cannot start until its
    listening packet tool exists" (§66, §67), §8.3 item 9 repeats it; the front matter and §6.4 describe it as planned
    without that gate. Add "(gated on the packet tool, Section 8.3 item 9)" at l. 9 and l. 1092.

## Number-check table

V = matches cited source; R = recomputed or source mismatch noted; U = not verifiable within scope.

| # | Section, quoted number | Source checked | Result |
|---|---|---|---|
| 1 | Abstract/§1: 392 links, 196 indirect, 118 analogy, 78 background | rev09 l. 13-14 | V |
| 2 | §8.2-15: 317 works, 239 capped, 8 of 80 reasons with no direct work (8 ids) | rev09 l. 13, 210, 289 | V |
| 3 | §8.2-15: 240 links, bounds 120-300; 10 unreviewed | rev09 l. 221; validation-report l. 5-8 | V |
| 4 | §8.2-15: weakest C07, C09, C08, C19, C03 | rev09 §3 | V |
| 5 | §4.1: 8e671c2c 2026-12-03 04:36 UTC | git (23:36:45 EST 12-02) | V |
| 6 | §5.8: 0f939fec 23:53:39 UTC; 1,036 commands; 26 s; 187 inputs | git; x8-results.md setup | V |
| 7 | Table 7: 229 cells; 56/55/59/59; failed 2/0/13/31 | x8-results.md Inputs | V |
| 8 | Table 7: 48/77/58 and by-arm splits | sums consistent; source lost (stated) | U (internally consistent) |
| 9 | §5.8: 37 / 9 failure split | mgl-error-taxonomy.json at 3b75143aa (status_failed 37/9) | V |
| 10 | Table 8: 183 valid, 183 identical rerun, 181 roundtrip, min 0.989 | x8-results.md measures 1-4 | V |
| 11 | §5.8: 79 = 38/23/5/13 | x8-results.md unrealized line | V |
| 12 | §5.8: 8 lost notes in 2 plans | x8-results.md roundtrip line | V |
| 13 | Table 9 all cells | x8-results.md measure 5 table | V |
| 14 | §5.8: b = 10, 10, 7, 4, c = 0 | x8-results.md paired table | V |
| 15 | §1/§5.8: 176 scored; 10 metre plans | x8 table (94 + 82; metre PP 10) | V |
| 16 | §5.8: median scale share 0.98-1.00; 2 of 45 Qwen direct | x8-results.md l. 81 | V |
| 17 | §5.8: seed 7 "25-26 prompts" | x8 table (26, 25, 25, 25 cells) | V |
| 18 | §5.8: 315 commits d1a4b24a..pin | git rev-list --count | V |
| 19 | §5.8: 10 files, +164/-19 | TR l. 1174-1177 (scope incl. headers) | V (TR) |
| 20 | §5.5: 2,505 of 57,529 = 4.4% | arithmetic 4.35% | V |
| 21 | §5.7: 8.13 non-dominated of 10 (5 obj.) | recomputed A(10,5) = 8.130 | V |
| 22 | Table 10: 20.2 of 32 | recomputed A(32,5) = 20.17 | V |
| 23 | Table 5: 240 faults, 12 types, 4 paths | arithmetic 80x3; 1+1+10 | V |
| 24 | §8.1: 190 of 240 composites | 19 x 10 | V |
| 25 | §3.2: 126 = 101 + 9 + 16; 78 MGL tests; 32 of 53 keywords | TR l. 351, 358, 361 | V |
| 26 | §3.3: 5 of 7 lead engines ignore chords | params/REPORT.md l. 52 ("five chord-blind engines" of seven) | V |
| 27 | §3.5: 20 roles, 9 run, <=16 tools, <=20 strict | TR l. 437-439; CLAUDE.md | V |
| 28 | §3.7/§8.2-4: 110 metrics, 39 by analyze, 71 unreachable | TR l. 464; 110 - 39 | V |
| 29 | §8.2-16: 116 of 124; 8 with construct evidence | rev12 l. 437 at 3a90162ba | V |
| 30 | §8.2-18: 547 files, 807 PDFs | rev11 l. 546; TR T12 (868 files, 807 distinct) | R (finding 11) |
| 31 | §4.2/Repro: 46 frozen files | bin-root-release-manifest.txt (47 lines incl. header) | V |
| 32 | §4.2: MSVC 19.51.36260.0, ucrtbase 10.0.26100.10248, Python 3.12.10, 3190b5597 | freeze-env.json | V |
| 33 | Repro: 7 of 8 binaries differ | v2/reproduction-rules.md:76 | V |
| 34 | §3.5: role.cpp:400 truncation refusal | f30c9b8d source | V |
| 35 | §3.5: specialist_util.cpp:163-164 | f30c9b8d source (commentary path) | R (finding 8) |
| 36 | §5.8: llm_song_plan.cpp:155-166 codes and locations only | f30c9b8d source | V |
| 37 | §4.5: item 26 covers 13 entries | Table 11 row lists 13 | V |
| 38 | Table 11: file order 42, 44, 45, 43, 46 | deviations.md l. 257-269 | V |
| 39 | Table 11 items 43-50: builds, caps, dates | deviations.md items 43-50 | V |
| 40 | §8.3-26: 24 of 96 rows, 6 of 24 blocks | item 43 (24 blocks, 96 songs) | V |
| 41 | §8.3-22: frozen ring key 3 -> 5 after O, P5, P2; P1/P2 never switch | rulings §86, §87 | V |
| 42 | §6.4: P2 batches 01-02, key 5, cap 60; P3 key 3 cap 60; P5 optimised build | rulings §85, §86, §82, §99 | V |
| 43 | §6.4: P1 cap 195, patch 0a05f7f21 | rulings §89, §91 (not the cited §80-§87) | R (finding 6) |
| 44 | Slot D/H, Repro: E39 single-entry run; E26 reason text | rulings §96-§98 | V |
| 45 | §4.5/T11 item 49: E44 one rerun, 900 s, class D final | rulings §79, §87; item 49 | V |
| 46 | §8.3-23: 12.57 = 4.20 + 6.40 | arithmetic (1.97 gap); §62 out of scope | R/U (finding 4) |
| 47 | §10.3: widths 0.09-0.25 and 0.05-0.14 | recomputed 0.104-0.257; 0.055-0.141 | R (finding 9) |
| 48 | §5.12: 23 items = 10 + 7 + 4 + 2; 20 fixed + 16, 17 + item 1 | arithmetic | V |
| 49 | §1: 16 systems (15 full text, 5 added after review) | Table 1 rows; TR l. 32-37 | V |
| 50 | §6.1/§6.2: rulings §70.3, §62, §64, §66, §67, §69, §72, §20.6, §20.7, §25, §29 | outside §79-§99 | U |
| 51 | §6.4: plan16k "§1 and §27" | §27 excluded from this review | U |
| 52 | §6.2 Slot E: 17 primaries; E43/E63 OD-R8-1 in experiments.md §5.5 | experiments.md l. 490, 662 | V |

## Not checked

Sections 1-10, the reproducibility statement, ethics and AI-assistance statements were read in full. The References
list was not checked entry by entry. Literature claims (for example Rover et al. 2026's 22.1% / 95.6%, Ding 2026's
81.03% / 15.98%) were checked only for agreement with the technical report, not against the PDFs.
