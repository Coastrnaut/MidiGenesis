# Blind re-judge of 40 crosswalk `a` calls

Input: merged/ideas.tsv, 2,851 rows whose crosswalk (column 9) starts with `a:`. Sorted by id, then
`random.Random(20261211).sample(rows, 40)`, sorted by id. Each row was judged from summary, evidence, detail
and source only; columns 9 and 10 were sealed until all 40 calls were written. Rule: `a:<id>` only when one
ledger item's scope and acceptance together cover the whole finding. MG items from main's ledger at 69bdf1c16,
RP items from docs/lab/paper/ledger.json. Row-level calls: a-rejudge-40.tsv.

## Agreement

- Exact code: 25 of 40 (62.5%).
- "Is it `a` at all": 26 of 40 (65%).
- In 10 of the 14 `a`->`b` cases the blind primary id is the original id: research found the right item, but
  that item covers only part of the finding.

| original \ blind | a | b | c |
|---|---|---|---|
| a | 26 (25 same id, 1 other id) | 14 | 0 |

## Disagreements

- R-IDEA-22202 a:RP-118 -> b:RP-118: the round-3 C01 fixes span the reason records (RP-038..041) and the node.
- R-IDEA-22501 a:MG-648 -> a:MG-830: MG-830 item 3 gives the overlap report on every export path. MG-648 is defensible.
- R-IDEA-22519 a:MG-667 -> b:MG-667: MG-667 leaves legacy `analyze` unchanged, and `studio analyze --all` is R6-069.
- R-IDEA-22627 a:MG-677 -> b:MG-677: MG-677's scope says latency predates it (791e516d). No item has time to first token.
- R-IDEA-30209 a:MG-818 -> b:MG-818: also needs MG-800 (graded), MG-710 (zero counts) and the invariance assignments.
- R-IDEA-30930 a:MG-1137 -> b:MG-1137: the missing `album links` command is in no item.
- R-IDEA-40258 a:MG-848 -> b:MG-844: the finding is the whole MG-844..859 + MG-862 port, not one batch.
- R-IDEA-40406 a:MG-233 -> b:MG-041: six rhythm items (MG-038/041/209/231/232/233).
- R-IDEA-40408 a:MG-237 -> b:MG-053: six generator items (MG-052/053/237..240).
- R-IDEA-41701 a:MG-634 -> b:MG-634: MG-634 covers preset words only. Key, tempo (MG-886), metre and duration need other items.
- R-IDEA-42628 a:MG-1141 -> b:MG-1141: four prerequisites over MG-1141/1142/1129/1096.
- R-IDEA-6453 a:MG-496 -> b:MG-128: LLM planning, smoke runs and plan-vs-tool comparison span MG-128/181/375/496.
- R-IDEA-7197 a:MG-897 -> b:MG-897: the duplicate census and the no-duplicate sensitivity are outside MG-897's scope.
- R-IDEA-7372 a:MG-617 -> b:MG-617: theme recurrence for MGL songs is MG-615.
- R-IDEA-7512 a:MG-660 -> b:MG-660: MG-170 (endpoint policy) is needed too, and server access control is in no item.

## Reading

Every row that was a mapped proposal with the same name and scope (R6-xxx -> MG-yyy) agrees, and so do the
single-ask findings. The disagreements come from findings that bundle several asks: research coded them `a`
against the item that covers the main ask. 22501 and 7002 are borderline. Under the single-item rule, about a third of the `a` population is probably `b`. No row
moved to `c`.
