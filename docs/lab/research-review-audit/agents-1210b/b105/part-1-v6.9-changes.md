# b105 part 1: v6.9 change list (design v6.8 -> v6.9; registration b165 v5 -> b174 v6)
Doc-only, 2026-12-10 (EST), outcome-blind (no run output, cells file or MidiGenesis-out content read; nothing built,
run, sent, spent or committed; no existing file edited). Source: the research lead's ruling §127, as given in the brief:
"design v6.9 = v6.8, with every q9-rule/q9-cases reference pointing at v3; the C52 builder condition (RA 2-8's IOIs
plus the repeat gap must exceed 16 steps) added to the case file's builder rules by reference; change ids tagged as
usual." Ids: b169-C1, b169-N1, b169-N3 (`b169-v6.8-readiness.md` §4, fixed in `q9-q11/q9-rule-v3.md` and
`q9-q11/q9-cases-v3.md`, see `q9-q11/q9-v3-changes.md`) and b170-C52 (b170 recheck in `q9-q11/q9-v3-changes.md`).
No owner cell, lock-block field, number, estimand, money value, no-go or owner obligation changed; q10/q11 stay v2.

## Design (v6.8 line -> v6.9)

| Id | Place (v6.8 line) | Old | New |
|---|---|---|---|
| - | Title (L1) | "design v6.8 of the 400 USD study" | "design v6.9 of the 400 USD study" |
| b169-C1 | Header (L3) | "... never by this header. **v6.8 = v6.7 with the b164" | adds before it: "**v6.9 = v6.8 with every q9-rule/q9-cases reference pointing at the v3 files** (`q9-q11/q9-rule-v3.md`, `q9-q11/q9-cases-v3.md`; research lead's ruling §127 on `agents-1210b/b169-v6.8-readiness.md` C1, N1, N3 and the b170 recheck in `q9-q11/q9-v3-changes.md`; markers **[v6.9: id]**; change list `b105/part-1-v6.9-changes.md`)." (4 new header lines) |
| - | Header marker list (L14) | "[v6.8: b164-B1, B2, A1-A4, C1-C4, SE]." | "...; [v6.9: b169-C1, b169-N1, b169-N3, b170-C52]." |
| b169-C1, N1, N3 | §6 (L108) | "**[v6.8: b164-B2]** ... six files `q9-rule-v2.md`, `q9-cases-v2.md`, `q10-rule-v2.md`," | "**[v6.8: b164-B2; v6.9: b169-C1, b169-N1, b169-N3]** ... six files `q9-rule-v3.md`, `q9-cases-v3.md`, `q10-rule-v2.md`," (rewrapped onto 2 lines) |
| b170-C52 | §6 (after L112) | - | "**[v6.9: b170-C52]** The builder rules of `q9-cases-v3.md` include, by reference, the C52 condition: the IOIs of RA events 2-8 plus the repeat gap (RA event 8 of one repetition to RA event 1 of the next) must sum to more than 16 grid steps (b170 recheck, `q9-q11/q9-v3-changes.md`); it is checked with the other builder checks." |
| b169-C1 | §8 (L148, L149, L150-151) | "of q9-rule-v2 recorded"; "(q9-rule-v2 §12)"; "(q9-rule-v2 §2, §9) **[v6.8: b164-C2]**" | "of q9-rule-v3 recorded"; "(q9-rule-v3 §12)"; "(q9-rule-v3 §2, §9) **[v6.8: b164-C2; v6.9: b169-C1]**" |
| b169-C1 | §23 Q9 fallback, Note column only (L678) | "(q9-rule-v2 §12) **[v6: M2; v6.8: b164-C1]**" | "(q9-rule-v3 §12) **[v6: M2; v6.8: b164-C1; v6.9: b169-C1]**"; owner cell "none (research row)" unchanged |
| - | §23a path (L730) and H1 log line (L737) | `.../b105/part-1-design-v6.8.md` | `.../b105/part-1-design-v6.9.md` |
| b169-C1 | §23a F7 (L814) | "(q9-rule-v2 §10)" | "(q9-rule-v3 §10)" |
| b169-C1 | §23a "Q9-Q11 rule files" (L815) | "q9-rule-v2, q9-cases-v2, q10-rule-v2, ... a change after H1 is a new design \| research" | "q9-rule-v3, q9-cases-v3, q10-rule-v2, ... a change after H1 is a new design **[v6.9: b169-C1]** \| research" |
| b169-C1 | §24 v6.8 rows (L878-879) | "b164-C3 -> rule files only (q9-rule-v2 §13.4, q9-cases-v2 C21)" | "b164-C3 -> rule files only (q9-rule-v3 §13.4, q9-cases-v3 C21)" |
| - | §24 (after L879) | - | "**v6.9 rows** (b169, b170; ruling §127): b169-C1 -> header, 6, 8, 23, 23a, 24, 25, 26, Appendix Z; b169-N1 -> 6, rule file only (q9-rule-v3 §5); b169-N3 -> 6, rule files only (q9-rule-v3 §13.4, q9-cases-v3 C21); b170-C52 -> 6." |
| b169-C1, N1, N3, b170-C52 | §25 Endpoint (L891) | group list ends "b164-C4**"; b164-C1/C2/C3 checks cite "q9-rule-v2 §12", "q9-rule-v2 §9", "q9-cases-v2 row Q9-C21" | group list adds "b169-C1, b169-N1, b169-N3, b170-C52"; new **[v6.9]** checks: b169-C1 (§6 and the §23a row name the v3 files; scanned-part count of "q9-rule-v2" and "q9-cases-v2" = 0; the q9 hash fields equal the v3 git blobs at H1; q9-rule-v3 §9 contains "Changing R, and re-hashing it, is not allowed"), b169-N1 (q9-rule-v3 §5 bound 1 <= p <= L - 1, first IOI_in not compared; Q9R recomputation gives every v3 expected value), b169-N3 (C21 row and §13.4 list the same 15 near runs; Q9R finds exactly those), b170-C52 (§6 contains "more than 16"; the C52 builder log shows the sum > 16 grid steps); the three b164 checks cite q9-rule-v3 / q9-cases-v3 |
| - | §25 Notes (L895) | "every v6.5, v6.6, v6.7 and v6.8 id of §24" | "every v6.5, v6.6, v6.7, v6.8 and v6.9 id of §24" |
| b169-C1 | §26 (L922-923) | "the six q9-q11 v2 files named in §6, whose sha256 values are lock-block fields, §23a." | "the six q9-q11 files named in §6 (q9 v3; q10, q11 v2), whose sha256 values are lock-block fields, §23a **[v6.9: b169-C1]**." |
| b169-C1 | Appendix Z (L994, outside H1) | "automatic at H2 (q9-rule-v2 §12)" | "automatic at H2 (q9-rule-v3 §12)" |
| b169-C1 | Appendix Z (new last entry, outside H1) | - | history entry: v6.8 named `q9-rule-v2.md` and `q9-cases-v2.md` in the places above; replaced by the v3 files (ruling §127); the v2 files stay unedited |

The 11 v6.8 lines naming q9-rule-v2/q9-cases-v2 (L108, 148, 149, 150, 678, 814, 815, 878, 879, 891, 994; 14
occurrences) all now name v3. Not changed: the lock block (24 fields, all placeholders, byte-identical), every §23
owner cell (byte-identical), every q10-rule-v2/q10-cases-v2/q11-rule-v2/q11-cases-v2 reference.

## Registration (b165 v5 -> b174 v6)

| Place (v5 line) | Old | New |
|---|---|---|
| Title (L1) | "b165: ... draft v5 ..., design v6.8" | "b174: ... draft v6 ..., design v6.9" |
| L4 | "Replaces b160 v4 (not edited)." | "Replaces b165 v5 (not edited)." |
| L4, L200, L207, L315 | `.../b105/part-1-design-v6.8.md` | `.../b105/part-1-design-v6.9.md` |
| L4-5 | "change list `b105/part-1-v6.8-changes.md`" | "change lists `b105/part-1-v6.8-changes.md` and `b105/part-1-v6.9-changes.md`" |
| L6-7 | `q9-q11/q9-rule-v2.md`, `q9-cases-v2.md`; "(changes in `q9-q11/q9-q11-v2-changes.md`)" | `q9-q11/q9-rule-v3.md`, `q9-cases-v3.md`; "(changes in `q9-q11/q9-q11-v2-changes.md` and `q9-q11/q9-v3-changes.md`)" |
| L12 | "Where this text and v6.8 differ, v6.8 governs" | "Where this text and v6.9 differ, v6.9 governs" |
| L109-110, L123, L369-370 | q9-rule-v2 / q9-cases-v2 | q9-rule-v3 / q9-cases-v3 |
| L309 | "every v6.5, v6.6, v6.7 and v6.8 id" | "every v6.5, v6.6, v6.7, v6.8 and v6.9 id" |
| L354 | "v6.8 adds none (`b105/part-1-v6.8-changes.md`)." | adds "; v6.9 adds none (`b105/part-1-v6.9-changes.md`)." |

## Self-check (python -I, stdlib, scratch `b174/`)

- Design v6.9: 0 CR; exactly 1 line "## Appendix Z (not hashed)"; H1 bytes [0, that line) = **124,177** bytes, ending
  ".\n\n"; pre-lock hash sha256 **97108322ee718e44eb3443ceb31164e6355f75b85350f99075154ddc0a65a124** (v6.8's
  e90605ec... no longer holds, ruling §127 option a). Diff vs v6.8: 32 lines added, 20 removed (52 changed lines).
- Scanned part (H1 bytes minus §25): "q9-rule-v2" 0, "q9-cases-v2" 0; banned words 0; "freeze record", "(v6.4:",
  "v6.3's", "(OS-4, §23a)" 0; "started" in §6 0; "draft" 23 (as v6.8). Header lines 1-13: 0 "draft", 0 "not sealed",
  0 "g_max".
- §23 owner cells equal to v6.8 (byte-equal); lock block equal to v6.8 (24 placeholders).
- §24 -> §25: every v6.5-v6.9 id of §24 occurs in exactly one §25 group (4 new ids, all in Endpoint).
- Registration v6: 0 CR; 0 "q9-rule-v2"/"q9-cases-v2"; the design path is v6.9 in all 4 places.
