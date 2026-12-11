# b137: consistency fixes from b133 (manuscript and technical report)

Doc-only, outcome-blind. Applied on research/paper over 455967288. Only `paper/manuscript.md` (ms, CRLF kept) and
`paper/technical-report.md` (TR, LF kept) were edited; line endings checked with `file` before and after. Source for
items 53-54: `paper/deviations.md` items 53-54 only. Line numbers are after the edit.

## Applied (21 places: ms 10, TR 11)

- J1 ms:539 "Summary of items 26-52" → "Summary of items 26-54".
- J1 ms:565-567 after "(Slot D)." added: "Items 53 and 54 follow up items 51 and 52: P1's funds rule as run and its 195.00 USD cap, and how E39 is rerun as a single entry over staged records and why E26 is not run (Slot D, Slot H)."
- J1/J2 ms:1055 Table 11 row 51 "cap up to 195 USD" → "cap 195.00 USD (item 53)".
- J1 ms:1057-1058 Table 11: new rows 53 (P1 2.00 USD room rule, 195.00 USD cap from key-4 console reading; Section 6.4; SLOT K) and 54 (E39 by `mg_evidence run --entry E39` over staged records; E26 not run; E39; E26; SLOT D; SLOT H).
- J1 ms:1485 "(items 36-52, Table 11;" → "(items 36-54, Table 11;".
- J2 ms:1093-1096 "cap up to 195 USD, or key 4's verified room less a margin if lower, rulings §89)" → "cap 195.00 USD, set from the owner's key-4 console reading; a row is sent only while P1's room is at least 2.00 USD (rulings §89, §92; deviation items 51 and 53). P1's max_tokens was raised partway through by the owner (2026-12-10 ~17:41 EST, "Raise the token limit now"), so P1 is reported as two labelled segments, P1-a and P1-b, never pooled into one rate)."
- J3 ms:1399 "started when this was written (GO conditions, rulings §99)" → "... (as of 2026-12-10 evening; GO conditions, rulings §99)".
- J3 ms:1362 "is planned and has not run:" → "is planned and has not run (as of 2026-12-10 evening):".
- L4 ms:1409-1410 "development agents working on other branches;" → "..., and from 2026-12-10 beside main-branch builds and gates outside the quiet windows (CLAUDE.md owner amendment, ~13:20 EST; item 41);".
- L2 ms:913 "(Rajesh et al. 2026)" → "(Rajesh et al. 2026, Section 3)".
- J4 TR:22-23 appended: ""Rulings §N" is section N of the research rulings file named in manuscript Section 6.1, at the commit given there."
- L3 TR:57 "(Liu and Tang 2026)" → "(Liu and Tang 2026, Table 23)".
- L3 TR:61 "(Liu and Tang 2026)" → "(Liu and Tang 2026, Table 2)".
- J1 TR:671 "### 5.2 Deviations (entries 1-22 of 50)" → "(entries 1-22 of 54)".
- J1 TR:674 "file has 50 entries. Entries 23-50" → "file on the main branch has 54 entries. Entries 23-54".
- L1 TR:676 "cites deviation 23." → "cites deviation 23, Section 7.2 item 46 and Section 11 items 38-40."
- J5 TR:1381-1382 "One is the P1a pilot:" → "One is the P1a pilot (the earlier pilot P1, `docs/lab/p1`, before RC1; not the P1 production lane of manuscript Section 6.4):".
- L2 TR:1406 "(Rajesh et al. 2026)" → "(Rajesh et al. 2026, Section 3)".
- J7 TR:1491-1493 "is not estimable as well ... never reported as "no shared-bible effect"" → "has no source: ... so it is reported as "no source" (manuscript Section 6.2, Slot H), never as zero, null or "no shared-bible effect"."
- J6 TR:1968-1970 before "Plan:" added: "No leg recomputes or re-executes E26, which was not run (rulings §98; manuscript Section 10.2, item 6). A call that hits an analysis timeout the record did not hit counts as a mismatch and is not rerun. The frozen build stores no field for the 600 s request timeout."
- L6 TR:2056 "Tran and Kiela (arxiv:2604.02460) and OneFlow (arxiv:2601.12307)" → "Tran and Kiela (2026, arXiv:2604.02460) and Xu et al. (2026, OneFlow, arXiv:2601.12307)".

## Left unchanged, open for research

- L5: T1 missing from ms 8.3 item 31 list of outcome-informed lines (needs research fact on T1's design timing).
- L7: TR first-revision "all 110 metrics" vs ms "124; 110 in the unpinned inventory".
- L8: `llm_song_plan.cpp` line ranges differ (ms 155-166, TR 161-165, T13 :159); aside: TR "reasoning 95%" vs `docs/lab/p1/RESULTS.md:68` 94%.

## Notes

- J3 facts kept as instructed (P2/P5 not started; owner listening session not run), dated "as of 2026-12-10 evening".
- No outcome or RC1 number added. deviations.md and v2/deviation-log.md not edited. Not committed.
