# b105 part 1: v6.8 change list (design v6.7 -> v6.8; registration b160 v4 -> b165 v5)
Doc-only, 2026-12-10 (EST), outcome-blind (no run output, cells file, rulings file or MidiGenesis-out content read).
Source of every item: `agents-1210b/b164-v6.7-h1-readiness.md` (B1, B2, A1-A4, C1-C4, §5 SE_r12 note), read as a git
blob at HEAD with `b136-h1-literals.md` at HEAD (0da9bbdac, 18:49 block). No owner literal, estimand, formula, money
value or verified number changed; no owner obligation, no-go or owner-words requirement was added. Rule-file changes
(C1-C4) are in `q9-q11/q9-q11-v2-changes.md`.

| Id | Fix | Section (design v6.8; reg = b165) |
|---|---|---|
| B1 | OL check restricted to b136's 17:50 (with the 18:03 line), 18:19 and 18:40 code blocks (b136's first three, 12 + 3 + 1 = 16 lines, 16 cells). b136's 18:49 block is outside it: its OS-5..OS-9 lines fill the five lock fields "OS-5 owner words" to "OS-9 owner words", one each; its T1-T6 line is outside the design. §23 preamble, §23a owner-sight text and OS table, §23a "Owner sight" cell and §23b order record the owner's 18:49 acceptance | §23, §23a, §23b, §25 Timing; reg §1-§3, §6, §12, §13 |
| A3 | Each OS field's line must begin "OS-n =" for its own n (5 fields, 5 distinct lines) | §23a, §25 Timing; reg §6, §12 |
| B2 | Six lock-block fields "q9-rule hash", "q9-cases hash", "q10-rule hash", "q10-cases hash", "q11-rule hash", "q11-cases hash" (sha256 of each v2 file's git blob at the H1 commit); §6 L104 sentence: these files decide Q9-Q11; a change after H1 is a new design; H2 holds only the F7 thresholds (with the Q9 branch they imply), the reference-list hash and the Q11 variant. New §23a row "Q9-Q11 rule files"; F7 cell names the branch rule; H2 list adds the Q9 branch and the reference-list hash | §6, §23a, §25 Endpoint, §26; reg §4, §6, §12, §15 |
| C1 | §8: fairness shown = Q9R PASS on Q9-1..Q9-3 before H2, else the automatic fallback, no choice and no owner words; "dated before the pilot" -> "recorded in H2 before the seal and the pilot"; §23 Q9 fallback Note column (owner cell stays "none (research row)") | §8, §23, §23a; reg §4, §12 |
| C2 | §8: 9d screen on the final binary before H2; R_inj's MG-060 row = that binary's output | §8; reg §4 |
| C3 | Q9-C21 ruled outcome (fail by coverage), confirmed by Q9R's recomputation; rule files only | q9-rule-v2 §13.4, q9-cases-v2 |
| C4 | §7: the frozen rule is q10-rule-v2 §6 / q11-rule-v2 §8; missing wire record = instrument; exporter defect = model with a product-defect flag; `ambiguous`, instrument flag, `halt` add no no-go beyond G2 and §11/§17; §18: ambiguous counted as instrument in the instrument-excluded estimate only | §7, §18; reg §4, §8 |
| A2 (N3) | The 7 non-field token uses reworded: §23a "draft ... values in the lock block" sentence, the "outside the lock block" rule (heading and body), the lock-block preamble (2), §26 "lock block" entry; the §26 "⟨LOCK⟩" entry stays (the §25 Notes glossary check needs it) and is exempt by name in the §25 Guards check. Self-check: 42 tokens in the scanned part, 24 in the lock block, 18 outside: 17 name a field, 1 exempt | §23a, §25 Guards, §26, App. Z |
| A1 | §22 "(OS-4, §23a)" -> "(OS-7, §23a)" for the Annex F/G step | §22, §25 Timing |
| A4 | Appendix Z "moved to §25 Notes" -> "moved to the §25 preamble" (outside the hash) | App. Z, §25 Notes |
| SE | §25 Guards RP-201-1: discloses that max(0.005, 3 x SE_r12) was set after the three rows outside 0.005 were seen; SE_r12 ranges 0.00184-0.00287 over the 120 rows | §25 Guards |
| - | Title, header (v6.8 line, change list, marker list), §23a path and H1 log line -> part-1-design-v6.8.md; §24 v6.8 rows; §25 groups hold every b164 id once; §26 terms "Q9-Q11 rule files", "automatic Q9 fallback"; Appendix Z history entries for the replaced wording | header, §23a, §24, §25, §26, App. Z; reg header, §6, §11, §12 |

Interpretations (reversible, reported): (1) b164's sentence for §6 is used verbatim except "the F7 thresholds" reads
"the F7 thresholds (with the Q9 branch they imply, §8)", because under the automatic fallback the branch is fixed at H2
from Q9R's record and must have a home among the H2 values. (2) The brief's "the pinned final binary's MG-060 output,
hashed before writer input at H2" is implemented as: R and every other R_inj row hashed before the first writer input;
the MG-060 row added with the final binary hash before the 9d screen; the whole list hash an H2 value (writers run
before the final binary exists, so the MG-060 bytes cannot be hashed before writer input). (3) The OS table "Owner
sight" column for OS-5..OS-9 now reads "owner 18:49 EST (b136)" (b164 §3: the lines exist and accept each item).

## Self-check (python -I, stdlib, against git blobs at HEAD)

- Design v6.8: 0 CR; exactly 1 line "## Appendix Z (not hashed)"; H1 bytes [0, that line) = **122,211** bytes, ending
  ".\n\n"; pre-lock draft hash sha256 **e90605ec1874ba5e8b2b344a91c6a41b5c778d69f9ac13c7c8009cefe8448830** (v6.7's
  116,599 / 5c1658...61ae recomputed first and equal to b164's statement). The hash does not depend on the rule-file
  bytes (their fields are placeholders until H1).
- Header lines 1-13: 0 "draft", 0 "not sealed", 0 "g_max".
- §25 greps over the scanned part, every count equal to v6.7's: 0 each for the seven ZM figures, "120 unreachable",
  "second pilot only", "past T_b halts", "x 4/3", "<= 9 per window", "Owner literal required", "Research proposal",
  "freeze record", "(v6.4:", "v6.3's", the four banned words, "OWED", "started" in §6/§16/§17, and "16U_dev" lines
  without "2sU_dev"/"s = 8"; "1,500,000" 1; "1,102,941" 3; content-refusal row 1; "disclosed-context note" 1; "McNemar
  1947" 2; "Fagerland" 2; "b98 part 2 §3" 1; "study's own lemma" 1; "Horowitz and Manski" 1; "0.164" 1; ST-4 strings 1
  each; "realized" 10; "settled B_ue plus w_ue of every unsettled" 1; "No dispatch happens while any billed check is
  open" 1. "(OS-4, §23a)" 0.
- OL check (v6.8 wording) against b136 at HEAD: 4 code blocks (12, 3, 1, 6 lines); the 16 owner cells each equal
  exactly one b136 line; the 16 lines of the first three blocks each used once; L6 confirmation substrings in the 18:23
  line; no literal contains "|". 18:49 block: exactly one line begins "OS-n =" for each n = 5..9; T1-T6 outside.
- §24 -> §25: all 70 v6.5-v6.8 ids each in exactly one group. §26: each new or reworded term has 1 entry.
- Registration v5: 0 CR; no "owner sight outstanding", "before freeze" or "decided before the pilot"; the design path
  is v6.8 in all 3 places.
- Rule and case files: see `q9-q11/q9-q11-v2-changes.md` (0 mismatches).
