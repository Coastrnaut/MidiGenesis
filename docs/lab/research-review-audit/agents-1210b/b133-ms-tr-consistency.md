# b133: manuscript vs technical report consistency (after b111, b117, b123, b127, b131)

Reviewer: doc-only, non-writer, outcome-blind. Branch research/paper at cd4b49b65. Files read: `paper/manuscript.md`
(ms), `paper/technical-report.md` (TR), `paper/deviations.md` on research/paper and on main (process text only, items
51-54). No run outputs, no rulings file, nothing under a holdout path. Line numbers are at cd4b49b65.

Counts: **major 2, medium 5, low 8** (15 findings). Cross-references: all resolve (below).

## Cross-reference check (no defect)

- ms unprefixed Section refs (1-10.3, Figures 1-2, Tables 1-11, Slots A-L) all resolve; every "technical report
  Section/Table" ref resolves (TR 1.1-12.3, T1-T15). TR "manuscript Section/limitation/item" refs (8.2 items 5, 8, 9,
  10, 11, 13, 14, 19; Section 9 item 18; 10.1; 6.2 Slot E; 6.4) all resolve. TR Slots 7, 7.1, 7.2 defined.
- ms internal item refs checked: 8.2 item 19 (U/L), 8.2 item 22, 8.2 item 23 (lane O), 8.3 items 4, 9, 23; Section 9
  items 8, 10, 11, 20. All point at the intended text (see L4 for one weak target).
- Agree in both files: 183/229 cells, 54/55/46/28, 37/9 split, 48/77/58, 125, 176, 79 of 183, 2 of 24, 22 of 24,
  2,505/57,529, 2,521, 1,096 / 360 / 2,387 / 132 s / 1,036, 392/196/317/239, 807/868, 18 of 23, 39 and 71 of 110,
  118/124, 20 of items 1-23, 62.24 USD booked + 1.21 USD, freeze 3190b5597 / 3b30d4a9b / cddd8b152 / 46 files,
  f30c9b8d, 8e671c2c, 0f939fec (23:53:39 UTC = 18:53:39-05:00), MSVC 19.51.36260.0, the 17 primaries (TR 1479-1480),
  E26 rulings §98, E39 rulings §97, OD-R8-1 / `holdout_sealed`, P2 pooled-sensitivity rule §99, method-8 / method-10
  wording (ms 1062-1066, TR 1454-1457), Laban (four GPT-family models, 6%, 20 interactions, Section 4.2), SeraEdit R1
  (180, 20/20, 3 of 20, 34 of 110), StruSpec 81.03% / 15.98%, sixteen systems, MG-769 reopen/re-record (ms 459-460
  "same evening" vs TR 1944-1947 18:31 and 20:25 EST: consistent).

## Major

**J1. Deviation count stale in both files; this branch's deviations file lags main.**
ms 539 "Summary of items 26-52", ms 1478 "(items 36-52, Table 11 ...)", ms Table 11 ends at 52 (1054); TR 670 heading
"(entries 1-22 of 50)" and TR 672-673 "As of 2026-12-10 the file has 50 entries. Entries 23-50 ...". Main's
`deviations.md` has 54 items (53, 2026-12-10: P1 funds rule as run, driver, cap 195.00 USD; 54, 2026-12-10: E39 rerun
by single-entry `mg_evidence run`, E26 not run under §98). research/paper's `deviations.md` stops at 50, so ms already
cites items 51 and 52 that are not in this branch's file. Right side: main (54). TR is the older of the two.
Proposed: TR 670 "### 5.2 Deviations (entries 1-22 of 54)"; TR 672-673 "As of 2026-12-10 the file on the main branch
has 54 entries. Entries 23-54 were added from 2026-12-07 to 2026-12-10." ms 539 "**Summary of items 26-54.**"; ms 1478
"(items 36-54, Table 11; ...)"; append to ms 565 after "(Slot D)." : "Items 53 and 54 follow up items 51 and 52: P1's
funds rule as run and its 195.00 USD cap, and how E39 is rerun as a single entry over staged records and why E26 is not
run (Slot D, Slot H)." Add Table 11 rows: "| 53 | P1 (item 51 follow-up): each row is sent while P1's room is at least
2.00 USD; cap 195.00 USD from the owner's key-4 console reading; not evidence, not RC1, not pooled | Section 6.4; SLOT
K |" and "| 54 | E39 run of record: `mg_evidence run --entry E39` on a fresh export of 3190b5597 over the closure
entries' own records, no sub-run file staged; E26 not run (frozen runner needs live sub-runs over a set that includes
sealed entries) | E39; E26; SLOT D; SLOT H |". Merge main's `deviations.md` into research/paper before this lands.

**J2. P1 cap stated conditionally in ms; item 53 fixes it.**
ms 1089-1090 "cap up to 195 USD, or key 4's verified room less a margin if lower, rulings §89"; ms 1053 "cap up to 195
USD". Main's item 53: "The P1 cap is 195.00 USD, from the owner's 14:35 EST key-4 console reading", per-row rule
§92. TR says nothing (TR 1505-1507 only names the lanes). Right side: item 53 (newer). Proposed ms 1089-1090: "cap
195.00 USD, set from the owner's key-4 console reading; a row is sent only while P1's room is at least 2.00 USD (rulings
§89, §92; deviation items 51 and 53)". ms 1053: "cap 195.00 USD (item 53)".

## Medium

**J3. Stale lane-status wording (time-bound).** ms 1392-1393 "P2 and P5 had not started when this was written (GO
conditions, rulings §99)"; ms 1356 owner session "is planned and has not run". No TR counterpart. Needs lead fact
(P2/P5 start state; packet tool state). Proposed if started: "P2 and P5 started after their GO conditions (rulings §99);
their builds are named in Slot K." Otherwise date the clause: "P2 and P5 had not started at 2026-12-10 HH:MM EST".

**J4. TR cites "rulings §N" with no definition.** TR 1472, 1475, 1490, 1507 (§97, §98, §42, §99); the definition and
pin are only at ms 940 (`rulings-2026-12-10.md` at 5c8c3bcf6, §1-§99). Proposed, append to TR 22 (Numbering):
"'Rulings §N' is section N of the research rulings file named in manuscript Section 6.1, at the commit given there."

**J5. Three names for one pilot, now beside the P1 production lane.** TR 628, 878, 1376-1396, 1416-1417, 1429 say
"P1a pilot"; TR 1131 and ms 737, 758-760, 1088 say "earlier pilot P1 (`docs/lab/p1`, before RC1)"; ms 1088 and TR
1505 use P1 for the key-4 lane. Same pilot (TR 1131 codes Q1/Q3 = TR 1386-1387 refusals). Proposed TR 1380-1381: "One is
the P1a pilot (the earlier pilot P1, `docs/lab/p1`, before RC1; not the P1 production lane of manuscript Section
6.4): ...". Optionally rename TR "P1a" to "the earlier pilot P1" throughout.

**J6. TR Section 11 lacks the ms's newer E26 and timeout statements.** ms 1738-1743 adds: no leg recomputes or
re-executes E26; E26 is backlog as a post-release reproduction run (Section 10.2 item 6); a leg call that hits an
analysis timeout the record did not hit is a mismatch, not rerun; no stored field for the 600 s timeout. TR 1951-1967
has none of these. Proposed, append to TR 1965 before "Plan:": "No leg recomputes or re-executes E26, which was not
run (rulings §98; manuscript Section 10.2, item 6). A call that hits an analysis timeout the record did not hit counts
as a mismatch and is not rerun. The frozen build stores no field for the 600 s request timeout."

**J7. E31 B vs C label differs.** TR 1489-1490 "not estimable as well ... never reported as 'no shared-bible
effect'"; ms 1010-1015 (Slot H) reports it as "no source", never as zero, null or "no effect"; ms 975-976 "cannot be
produced". ms (Slot H, newer and more specific) governs. Proposed TR 1489: "E31's B vs C (shared bible vs independent
songs) secondary has no source: B and C are equal by construction on the frozen build (rulings §42), so it is reported
as 'no source' (manuscript Section 6.2, Slot H), never as zero, null or 'no shared-bible effect'."

## Low

**L1. TR 5.2 says only "Section 6.8 cites deviation 23"** (TR 674-675), but TR also cites items 38-40 (TR 1954-1961)
and 46 (TR 1462). Proposed: "Section 6.8 cites deviation 23, Section 7.2 item 46 and Section 11 items 38-40."

**L2. Rajesh locator.** ms 1241 "(Rajesh et al. 2026, Section 3)"; ms 911 and TR 1404 "(Rajesh et al. 2026)". Not a
conflict. Proposed: add ", Section 3" at ms 911 and TR 1404 (b128 verified Section 3).

**L3. Liu and Tang locators.** ms 1231 has "Table 3" (0.160 to 0.393, untrained Qwen3-4B); TR 56 and 60 have none
(TR 60's 0.580 is the trained 4B, b128 Table 2; key/metre figures Table 23). Consistent. Optional: TR 60 "(Liu and Tang
2026, Table 2)"; TR 58-59 "(Table 23)".

**L4. Weak target for "build and gate load".** ms 554 and ms 1043 (Table 11 row 41) point to 8.3 item 4, which names
"development agents working on other branches" (ms 1402-1403) but not main-branch builds and gates beside the paid runs
from 2026-12-10. Proposed, ms 1403 after "other branches": ", and from 2026-12-10 main-branch builds and gates outside
the quiet windows (item 41)".

**L5. T1 missing from one list.** ms 55, 104, 1571 list T1 among later studies; ms 1528-1529 (8.3 item 31,
outcome-informed lines) omits T1. Needs research fact: if T1 was also designed after earlier results (e.g. MG-375),
add "T1," before "T1b"; else add "(T1's protocol was frozen before its first send at 0568fe356)".

**L6. One preprint, two names.** ms 1775 "Xu et al. (2026, arXiv:2601.12307)"; TR 2051 "OneFlow (arxiv:2601.12307)".
Proposed TR 2051: "Tran and Kiela (2026, arXiv:2604.02460) and Xu et al. (2026, OneFlow, arXiv:2601.12307)".

**L7. TR first-revision metric count.** TR 1735 "all 110 metrics" vs ms 1612 "all metrics in the current registry
(124; 110 in the unpinned inventory)". TR text is marked first revision; proposed bracket: "all 110 metrics (124 in
the current registry; manuscript Section 10.2)".

**L8. Code line ranges differ, not contradictory.** ms 729 `llm_song_plan.cpp:155-166`; TR 1162 `:161-165`; TR T13
`:159` for the 4,096 default. Optional: use one range (155-166) in both. Aside, outside the two files: TR 1394 and 1416
give "reasoning 95%" for the earlier pilot, while `docs/lab/p1/RESULTS.md:68` says 94%; needs a check of which measure.

## Not flagged

No outcome or RC1 number appears in either file (all slots empty). Lane names O, O-min, P1-P5, T1, T1b, T2, RR,
plan16k and the frozen-ring key rule (ms 1491-1494) appear only in ms; TR defers to ms 6.4 (TR 1505), so there is
nothing to contradict there beyond J2-J3.
