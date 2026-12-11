# Blind 40+40 audit: unblinded result (diagnostic only)

- Sample: Codex's fixed sample (reader-receipts/codex-audit-sample-001.tsv:2-81).
- Packet: packet.md, A01..A80 shuffled with Random(4040). Each block shows only the source passage and the candidate item's scope and acceptance.
- Reviewer: a fresh agent with no inventory context, reading the packet alone.
- Key: key.tsv, never shown to the reviewer.
- This is diagnostic only and does not estimate the rate gap. All 40 codex rows were originally b and all 40 research rows a, so the arm and the verdict are confounded.

## Specified scope (blind) against the original verdict

| Arm (original verdict) | full | partial | none |
|---|---|---|---|
| Codex (b) | 9 | 10 | 21 |
| Research (a) | 21 | 16 | 3 |

## Implementation evidence in the passage (blind)

| Arm | yes | partial | no | unclear |
|---|---|---|---|---|
| Codex | 19 | 7 | 6 | 8 |
| Research | 11 | 8 | 18 | 3 |

## Reading

- **Research a-rows:** the reviewer agreed with full coverage on 21 of 40, partial on 16 and none on 3. That matches the bundled-split finding: about 40% of research `a` rows are partial under the single-item rule. Only 3 look wrong outright.
- **Codex b-rows:** the reviewer found full coverage on 9 of 40. Codex may have under-credited some coverage, for example by checking a different or second candidate (26 codex rows checked two items, and the packet showed only the first). 21 of 40 had no coverage.
- **Gap:** the two arms differ in both directions. Research over-credits bundled findings, and Codex appears to under-credit some single-item matches. That fits a gap made of two opposite biases, not one reader being wrong.
- **Implementation:** research's a-rows often cite pending items (18 "no"). This supports the two-verdict rule: specified scope is not implementation.
- Two blocks (A32, A48) show data that argue against the item (a motif floor not met; WAV export refused). They are routed as findings.
- Limits: one reviewer, one candidate per block, and a confounded design.
