# b105 part 1: v7.0 change list (design v6.9 -> v7.0; registration b174 v6 -> b191 v7)
Doc-only, 2026-12-10 (EST), outcome-blind (no run output, cells file or MidiGenesis-out content read; nothing built,
run, sent, spent or committed; no existing file edited). Source: the research lead's ruling §130 and its addendum
(design gaps G-1..G-6, from `b183-h1-worksheet-check.md` 4.2-4.8 and `b178/h1-lock-values-v2.md`), and the owner's
standing instruction of 22:06 EST to use best judgement without pausing for owner choices. v7.0 = v6.9 plus only the
text that names, for each gap, who acts and from what. Ids: b183-G1..b183-G6.
No owner cell, lock-block field, number, estimand, money value, no-go or owner obligation changed.

## Role choices and reasons

| Id | Gap | Choice | Reason |
|---|---|---|---|
| b183-G1 | Grammar writer | research writes it before H1 from the F16 table, originality rules and §4 only (inputs logged); RT checks it before H1 | The grammar is design input fixed by hash at H1, like the q9-q11 files research wrote; the L827 cell is already research's. Brief writers must not write their own grammar. RT is a non-writer checker |
| b183-G2 | ST session starter | the PM, with a minimal start message (design path, section list, b103/b113 paths), sha256 logged; ST's comments reach research only as a file via the PM | Mirrors the custodian (PM-started, L3). The PM wrote no design text, so ST keeps "no access to the design's writers" (L2, OS-3) |
| b183-G3 | Dev seed | content: 32 OS-random bytes fixing DW's grammar choices for the 8 dev briefs; maker and holder: the PM, before H1; commitment = sha256 of the seed (the lock field); DW gets it as a logged input; reveal: in the H2 record, checked by CU | Mirrors the salt (PM holds, commitment published, later reveal). Reveal at H2 lets CU check it before seal and pilot; the dev stream is disjoint from evaluation, so an earlier reveal exposes nothing |
| b183-G4 | H1 commit maker | research makes the last pre-lock and the H1 commit and the H1 log line, filling values only from named sources; RT recomputes all, PM checks values it did not make | Research is the design's writer and already fixes the H1 cells (§23a "Fixed by"); the existing §25 checkers (RT, PM) stay separate from the maker |
| b183-G5 | Manifest-script writer | EL writes it and commits it before H1; RT checks it before H1 | Same role as the extraction script (§20 L552); keeps file selection away from design authors |
| b183-G6 | Model-id reader | EL reads, saves and hashes the models-overview page with its EST time; RT and PM check | Reader differs from the filler (research) and the existing checkers (RT, PM, §25 Timing b145-A1); EL already handles provider documentation (F0b-5) |

No role is given to the owner; the owner fallback for custody (OS-4) is untouched.

## Design (v6.9 line -> v7.0)

| Id | Place (v6.9 line) | Change |
|---|---|---|
| - | Title (L1) | "design v6.9" -> "design v7.0" |
| all | Header (L3) | adds before "**v6.9 = v6.8": "**v7.0 = v6.9 with the six actors v6.9 left unnamed now named** (G-1..G-6 of ruling §130 and its addendum ...; markers **[v7.0: b183-Gn]**; change list `b105/part-1-v7.0-changes.md`; no owner cell, lock-block field or owner obligation changed)." (3 new header lines) |
| all | Header marker list (L18) | adds "; [v7.0: b183-G1, ..., b183-G6]" (1 new line) |
| b183-G1 | §3.1 (after L66) | new bullet "**Grammar writer** = research" (inputs, no brief writing, RT check before H1, lock field "grammar hash") |
| b183-G3 | §3.1 (after L66) | new bullet "**Dev seed**" (content, maker and holder PM, commitment = sha256, DW input, reveal in H2, CU check) |
| b183-G5 | §20 (L552) | "G1 profile extraction script (§21 item 1) by EL." -> "G1 profile extraction script and manifest script (§21 item 1) by EL **[v7.0: b183-G5]**." |
| b183-G5 | §21 item 1 (L567-568) | "(no hand selection);" -> adds "written by EL and committed before H1; RT, not its writer, checks before H1 that it lists every file under the roots with mtime < T_cut and selects nothing by hand" |
| b183-G2 | §22 (L628) | after "its session id a ⟨LOCK⟩ field.": PM starts ST, start message content, sha256 logged, comments passed as a file by the PM, no design writer contacts ST |
| b183-G6 | §23 L6 bullet (L723) | inside the model-id parenthesis: EL reads, saves and hashes the page with its EST time; RT and PM check (§25 Timing) |
| - | §23a path (L737) and H1 log line (L744) | `.../b105/part-1-design-v6.9.md` -> `.../b105/part-1-design-v7.0.md` |
| b183-G4 | §23a (after L746) | new paragraph "**H1 committer [v7.0: b183-G4]** = research": fills each value from its named source, writes the H1 log line; RT recomputes and checks every value; PM checks every value it did not make |
| b183-G3 | §23a H2 list (L851) | adds "the revealed dev seed (§3.1) **[v7.0: b183-G3]**;" |
| G1-G6 | §23b order (after L855) | adds the actor note after **H1**: grammar (research, RT), both sessions (PM), dev seed (PM), H1 commit (research), manifest and extraction scripts (EL), model id (EL), all before H1 |
| all | §24 (after L888) | new "**v7.0 rows**": G1 -> header, 3.1, 23b, Appendix Z; G2 -> 22, 23b, Appendix Z; G3 -> 3.1, 23a, 23b, 26, Appendix Z; G4 -> 23a, 23b, Appendix Z; G5 -> 20, 21, 23b, Appendix Z; G6 -> 23, 23b, Appendix Z |
| b183-G1, G3 | §25 Writer isolation (CU) | ids added to the group; **[v7.0]** checks: grammar input log and writer, RT check PASS before H1, grammar sha256 = lock field; one §26 "dev seed" entry, seed log time < H1, revealed seed sha256 = lock field = DW's input hash |
| b183-G2, G4, G5, G6 | §25 Timing (RT, PM) | ids added to the group; **[v7.0]** checks (RT checks each item naming the PM as actor): ST start by the PM before H1 with the logged minimal message; research named as H1 committer and 24 of 24 values recomputed; manifest script by EL, hash = lock field, RT check PASS before H1; model-id read by EL, page hash and time = lock values, reader not RT or PM |
| - | §25 Notes (L904) | "every v6.5, v6.6, v6.7, v6.8 and v6.9 id of §24" -> "... v6.8, v6.9 and v7.0 id of §24" |
| b183-G3 | §26 (before "Reviewers") | new entry **dev seed** (2 lines) |
| all | Appendix Z (new last entry, outside H1) | history entry: v6.9 named no actor for the six items; v7.0 names them; places listed |

Not changed (checked with `python -I`): the lock block (23 lines, 24 placeholders, byte-equal to v6.9); every §23 owner
cell (24 rows, byte-equal); every ⟨LOCK⟩ use (46 in v6.9 and v7.0); the §23a "Fixed by" cells; every q9-q11 reference.

## Registration (b174 v6 -> b191 v7)

| Place (v6 line) | Change |
|---|---|
| Title (L1) | "b174: ... draft v6 ..., design v6.9" -> "b191: ... draft v7 ..., design v7.0" |
| L4 | "Replaces b165 v5 (not edited)." -> "Replaces b174 v6 (not edited)." |
| L4, L200, L207, L315 | `.../b105/part-1-design-v6.9.md` -> `.../b105/part-1-design-v7.0.md` |
| L5 | change lists add `b105/part-1-v7.0-changes.md` |
| L12 | "Where this text and v6.9 differ, v6.9 governs" -> "v7.0 ... v7.0" |
| §1 L34 | statistics reviewer: started by the PM with the minimal start message, no design-writer contact [§22, b183-G2] |
| §3 (after L69) | two new bullets: Grammar writer [b183-G1]; Dev seed [b183-G3] |
| §6 item 1 (L198-199) | actors added: sessions by the PM, model id by EL (RT and PM check), grammar by research (RT check), dev seed by the PM, scripts by EL (RT checks the manifest script) |
| §6 item 2 (L206) | H1 commit and log line by research; RT and PM checks [§23a, b183-G4] |
| §6 item 4 (L212) | manifest script "written by EL [§20, §21 item 1, b183-G5]" |
| §11 (L309) | "... v6.8 and v6.9 id" -> "... v6.8, v6.9 and v7.0 id" |
| §13 (L354-355) | adds "v7.0 adds none: its actor choices are design text (`b105/part-1-v7.0-changes.md`)" |
| §15 item 1 (L365) | grammar "written by research, checked by RT and hashed at lock" |

## Self-check (python -I, stdlib, scratch copies of the HEAD blobs)

- Design v7.0: 0 CR; exactly 1 line "## Appendix Z (not hashed)"; H1 bytes [0, that line) = **129,933** bytes (file
  137,750 bytes); pre-lock hash sha256 **d33a5784702b407e0c4067b72bf88714ec8bdbe48f624ce9051fbf9f758290a4** (v6.9's
  97108322... no longer holds). v6.9 recomputed from its HEAD blob first: 124,177 bytes, 97108322...a124 (equal).
- Diff vs v6.9: 56 lines added, 14 removed (70 changed lines).
- Scanned part (H1 bytes minus §25): banned words 0; "q9-rule-v2", "q9-cases-v2", "freeze record", "(v6.4:", "v6.3's"
  0; "draft" 23 (as v6.9). Header lines 1-13: 0 "draft", 0 "not sealed", 0 "g_max".
- §24 -> §25: each b183-G1..G6 occurs in exactly one §25 group list (G1, G3 Writer isolation; G2, G4, G5, G6 Timing).
- §26: exactly 1 "dev seed" entry.
- Registration v7: 0 CR; the design path is v7.0 in all 4 places, 0 "v6.9.md"; diff vs v6: 27 lines added, 14 removed.
- Before H1 (ruling §130): a non-writer check of v7.0 against this list.
