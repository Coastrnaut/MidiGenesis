# Contract: C12 node block

Uses the block of `specs/rp-002-argument-nodes/contracts/argument-node.md`:

```markdown
### C12 (RP-129) - Budget reservation and bounded calls
- **Claim (final):** ...
- **Warrant:** C12, because R1 ...; R2 ...; R3 ...; R4 ... Together ...
- **Qualifiers:** ...
- **Strongest counterargument:** <C12 register entry>. **Response:** concession (trade-off) ...; rebuttal (scope) ...
- **Experiments:** no X tests C12 (no network, no spend); X4 ... (substrate); §4 ... (exploratory)
- **Edges:** qualifies C04, C05, C06 (...); depends on C09 (...); depends on C11 (...); depends on C10 (...)
- **Check:** review-round6-C12 — revise, applied; closed (adversarial-review.md, Round 2 (node checks)) [updated 2026-12-03]
```

Acceptance:
1. six content fields present (Check line is extra);
2. <= ~250 words, hard limit 275, counted over the six fields: whitespace-separated tokens of the six field bodies
   including their bold labels, excluding the `###` heading and the Check line (the method of
   `lit/review-round5-C12.json` and `lit/review-round6-C12.json`, "words in the six fields including bold labels";
   spec.md Clarifications, checklist review 2026-12-03). Refreshed 2026-12-03 to match delivery; the earlier
   "counted over the whole block" is superseded;
3. every factual sentence cites a work (author year), a register entry or an experiments.md result;
4. no sentence claims a measured predictability gain or better music;
5. statements resting only on unreviewed merged links are not allowed; those that use them say "(pending re-review)".
