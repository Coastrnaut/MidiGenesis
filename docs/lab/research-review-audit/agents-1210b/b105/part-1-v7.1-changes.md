# b105 part 1: v7.1 change list (design v7.0 -> v7.1; registration b191 v7 -> b195 v8)
Doc-only, 2026-12-10 (EST), outcome-blind (no run output, cells file or MidiGenesis-out content read; nothing built,
run, sent, spent or committed; no existing file edited). Source: the research lead's ruling §134 on
`agents-1210b/b194-v7.0-readiness.md` (C1, N1, N2, N3), under the owner's 22:06 EST standing authority (reversible,
before H1). v7.1 = v7.0 plus only these four items. Ids: b194-C1, b194-N1, b194-N2, b194-N3; tag
**[v7.1: b194-C1, N1, N2, N3]**. No owner cell, lock-block field, number, estimand, money value, no-go or owner
obligation changed. The writer of this list did not write v7.0 or b194.

## Items

| Id | Finding (b194) | v7.1 change | Reason |
|---|---|---|---|
| b194-C1 | Research, a design author with RC1 exposure, chose the "manifest roots"; RT checked only files under the given roots | §21 item 1 "Roots rule": the roots are the output of a stated rule over the committed RC1 request-record path classes taken from the design's own definitions: (a) the key ring's lane (§13 "booked"), (b) lane O and (c) lane P1 (§23 X exposure and floor rows), (d) every further exploratory lane under the owner's 7A per-lane key rule (§11), one class per lane, each class with its same-cell reruns; one root per class, "none" when a class has no committed record with mtime < T_cut; mock, zero-send and all study requests outside. EL writes and commits the **roots record**; research copies it byte for byte and chooses nothing. RT roots-completeness check before H1 (every RC1 lane of the 7A mapping and the lane logs has exactly one class; 0 committed request-record files with mtime < T_cut outside their root; paths and counts only) | Fixes C1 by rule, not by disclosure alone (ruling §134); the effect was arm-neutral |
| b194-N1 | "The PM wrote no design text" rested on the change list | §25 Timing check: the H1 record lists git author, committer and first-parent membership of every commit touching a `b105/part-1-design-v*.md` file, and states the claim against that list and ST's access log | Ruling §134 N1. Disclosed limit: all sessions on this machine commit under one shared git identity (13 of 13 b105 commits so far), so the author field alone does not tell sessions apart; the branch line and ST's access log carry the check |
| b194-N2 | A hex-text seed would hash differently from the 32 raw bytes | §3.1: DW gets a file of the 32 raw bytes; DW's input hash, the lock value and CU's check are all sha256 of the raw bytes; hex renderings are decoded first; §25 Writer isolation check | Ruling §134 N2 |
| b194-N3 | Only a rule stopped several seed draws | §3.1: the PM's seed log records exactly one draw; a second draw voids the seed and is disclosed (before H1: in the H1 record, then one replacement draw in a new log (RD); after H1: deviation-log entry, voided seed never used, §25 check FAIL); "The seed is never re-drawn" -> "The committed seed is never re-drawn"; §25 Writer isolation check | Ruling §134 N3; the pre-H1 replacement keeps H1 possible after a disclosed void and is research's one new reversible default |

**v7.0 change-list claim, reworded to what is true (C1).** `b105/part-1-v7.0-changes.md` (not edited) gives as the
b183-G5 reason "keeps file selection away from design authors". True wording for v7.0: "keeps the manifest script's
selection of files under the given roots away from design authors; the roots and T_cut stayed research's choice". True
wording from v7.1: "the roots are fixed by the §21 item 1 roots rule and checked complete by RT; T_cut stays research's
choice, bounded by 'already past at H1'". v7.1 records this in Appendix Z (outside the hash).

## Design (v7.0 line -> v7.1 line)

| Id | Place | Change |
|---|---|---|
| - | Title (L1 -> L1) | "design v7.0" -> "design v7.1" |
| all | Header (L3 -> L3-6) | adds "**v7.1 = v7.0 with the manifest roots fixed by a stated rule, an RT roots-completeness check and three seed and authorship checks** (ruling §134 ...; markers **[v7.1: b194-id]**; change list `b105/part-1-v7.1-changes.md`; no owner cell, lock-block field or owner obligation changed)." |
| all | Header marker list (L22 -> L25) | adds "; [v7.1: b194-C1, N1, N2, N3]" |
| N2, N3 | §3.1 Dev seed (L82 -> L85-92) | "The seed" -> "The committed seed"; new **[v7.1: b194-N2]** and **[v7.1: b194-N3]** sentences |
| C1 | §21 item 1 (after L596 -> L607-622) | new paragraph "**Roots rule [v7.1: b194-C1]**" with classes (a)-(d), the roots record and the RT roots-completeness check |
| - | §23a path (L761, L768 -> L787, L794) | `.../part-1-design-v7.0.md` -> `.../part-1-design-v7.1.md` |
| C1 | §23a H1 committer (L772-773 -> L798-799) | source of the roots: EL's roots record under the §21 item 1 roots rule (T_cut and script hashes unchanged: G1 row and §21 item 1) |
| C1 | §23b actor note (L888 -> L914-915) | adds "**[v7.1]** roots record by EL ... RT roots-completeness check PASS, b194-C1, before H1" |
| all | §24 (after L924 -> L952-953) | new "**v7.1 rows**": C1 -> header, 21, 23a, 23b, 26, Appendix Z; N1 -> header, 25, Appendix Z; N2 -> header, 3.1, Appendix Z; N3 -> header, 3.1, Appendix Z |
| N2, N3 | §25 Writer isolation (CU) | ids added; **[v7.1]** checks: seed input a 32-byte file and all three hashes over the raw bytes; exactly one draw entry before H1, voids disclosed, 0 draws after H1 |
| C1, N1 | §25 Timing (RT, PM) | ids added; **[v7.1]** checks: roots record by EL, committed < H1, byte-equal to the lock field, classes (a)-(d) in order, RT completeness PASS < H1 (lanes without a class 0, with two classes 0, files outside roots 0), RT not its writer; git-author list of design commits, first-parent line, claim stated, shared-identity limit disclosed |
| - | §25 Notes | "... v6.9 and v7.0 id" -> "... v6.9, v7.0 and v7.1 id" |
| C1 | §26 (after L970 -> L1000-1001) | new entry **roots record** |
| all | Appendix Z (new last entry, outside H1) | history: v7.0 roots by research's choice and the partly true change-list claim; v7.1 changes; the old seed sentence |

Not changed: the lock block (byte-equal to v7.0, 23 lines, 24 placeholders); §23 owner choices (whole section
byte-equal); the OS-1..OS-9 table and the §23a H1 table (byte-equal, the G1 row "Fixed by: research" included: research
now applies the rule and chooses no root); ⟨LOCK⟩ count 46 in both; T_cut, every number, formula and no-go.

## Registration (b191 v7 -> b195 v8)

| Place | Change |
|---|---|
| Title | "b191: ... draft v7 ..., design v7.0" -> "b195: ... draft v8 ..., design v7.1" |
| L4 | "Replaces b174 v6" -> "Replaces b191 v7 (not edited)" |
| 4 design paths | `part-1-design-v7.0.md` -> `part-1-design-v7.1.md` |
| Change lists | adds `b105/part-1-v7.1-changes.md` |
| "governs" sentence | v7.0 -> v7.1 |
| §3 Dev seed bullet | raw-byte rule [b194-N2]; one-draw log rule, void and disclosure, pre-H1 replacement (RD) [b194-N3] |
| §6 item 1 | roots record by EL under the roots rule; RT roots-completeness check PASS [b194-C1] |
| §6 item 2 | roots copied from EL's roots record, chosen by no one; git-author list and the PM claim with the shared-identity note [b194-C1, b194-N1] |
| §6 item 4 | roots = the rule's (class, root) pairs, classes listed [b194-C1] |
| §11 | "... v6.9 and v7.0 id" -> "... v6.9, v7.0 and v7.1 id" |
| §13 | "v7.1 adds one: after a pre-H1 second seed draw, one replacement draw in a new seed log (b194-N3)" |

## Self-check (python -I, stdlib; v7.0 and b191 read from their HEAD blobs a32b3a0e8)

- v7.0 control: 129,933 hashed bytes, d33a5784702b407e0c4067b72bf88714ec8bdbe48f624ce9051fbf9f758290a4 (equal to the
  stated value).
- Design v7.1: 0 CR; exactly 1 line "## Appendix Z (not hashed)"; file 144,136 bytes; hashed bytes [0, that line) =
  **135,481**; pre-lock hash sha256 **66d1fc940532b7a9045b173ea8f155d199cbb349198bcf4a4fabf37e95508b08**.
- Diff vs v7.0: 50 lines added, 12 removed.
- Lock block, §23, OS table and §23a H1 table byte-equal to v7.0; ⟨LOCK⟩ 46 in both.
- Scanned part: banned words 0; "q9-rule-v2", "freeze record", "(v6.4:", "v6.3's" 0. Header lines 1-13: 0 "draft",
  "not sealed", "g_max". §26: 1 "dev seed" entry.
- §24 -> §25: b194-C1, b194-N1 in Timing only; b194-N2, b194-N3 in Writer isolation only (1 group each).
- Registration v8: 0 CR; design path v7.1 in all 4 places, 0 "v7.0.md"; diff vs v7: 25 lines added, 14 removed.
- Before H1 (ruling §134): a short non-writer check of v7.1 against this list.
