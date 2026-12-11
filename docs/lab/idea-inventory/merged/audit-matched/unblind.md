# Matched audit v2: unblinded result (Codex 11.7.69 item 1)

**Design** (design.md):
- 72 blocks: 3 readers x 3 verdicts x 8, using the same stratum mix in every cell.
- Every credible candidate was shown, with reader and verdict hidden. Abstention was allowed; the reviewer used none.
- The reviewer was a fresh agent that read packet.md only.

**Seals:**
- Scores, review.tsv sha256 4b79e1a4114c12c33b593dd3d2df263699c2c992a75a596a6cd9b7b09378def0, sealed before the key was opened.
- Key, key.tsv sha256 6dd66535f83b0ddc911b738c57a466e81abaf73f33bb627fe2c845d3acf3a438, matches SEAL.txt.

**Coverage limit:** only 3 of 21 workflow x evidence strata could be matched, because the readers' folders barely overlap. There are no literature or code/tool blocks.

## Reader verdict (rows) against the blind verdict (columns)

| Reader | Verdict | blind a | blind b | blind c |
|---|---|---|---|---|
| research Claude | a | 5 | 1 | 2 |
| research Claude | b | 0 | 7 | 1 |
| research Claude | c | 0 | 2 | 6 |
| engineering Claude | a | 2 | 2 | 4 |
| engineering Claude | b | 1 | 5 | 2 |
| engineering Claude | c | 1 | 1 | 6 |
| Codex (Claude's crosswalk of Codex rows) | a | 1 | 3 | 4 |
| Codex (Claude's crosswalk of Codex rows) | b | 0 | 2 | 6 |
| Codex (Claude's crosswalk of Codex rows) | c | 0 | 0 | 8 |

**Agreement with the blind verdict:**
- research Claude: 18/24
- engineering Claude: 13/24
- Codex rows: 11/24

## Reading (diagnostic, n = 8 per cell)

- **Verdict a is the least stable for every reader.** Only 8 of the 24 reader-a rows stay a blind. The blind reviewer moves most of the rest to c (10), because the passage is information-only, a fixture or a record, or to b (6).
- **c is stable:** 20 of 24 stay c.
- **b rows from the Codex set mostly read as c blind** (6 of 8). The blind reviewer treated many Codex-found gaps as information-only.
- **This does not show one reader is "right".** One reviewer and 8 rows per cell. The reviewer's own rule, that information-only passages are c even with partial overlap, drives many of the a/b-to-c moves.

**Implications:**
- Confirms the a-recheck direction: an `a` call needs the single-item rule plus a check that the passage is an ask and not a record.
- The a/c boundary, ask against record, is where readers most disagree. It should get its own explicit rule in the crosswalk.
