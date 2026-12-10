# Handoff to engineering: Q9 inputs (RP-197)

From the research lead's RP-197 run, 2026-12-10 (EST). Input files only; this is not a ledger edge. Research
implements nothing here. Files (folder `docs/lab/research-review-audit/agents-1210b/q9-q11/`):

| File | sha256 (LF bytes) |
|---|---|
| q9-rule.md | c222abda05aa008c514d1ae4ecd4e6a8101bae85e24ba7354ea27367368f3d95 |
| q9-cases.md | 3bdcf1c033cd68ebb4eebf4d744903637559d8c83908fc3e91db3c616683cf6c |
| q9-fallback-record.md (template) | 4b333c203c42b7b4e04fbcd168ac369d5e69f6737e4372873794c494c2666332 |

## Asks (placement suggested: MG-1145..1147, B2 GEN adapter; oracle work under NE5''/MG-1037/1038 as the lead decides)

1. **Census receipt (MG-1145, G1):** list every reference source the study route or its tests can load (path, sha256,
   producing build, producer), so that q9-rule §11 can check it against R_inj. Acceptance: the §11 check reports 0
   sources missing in either direction (cases Q9-L04/L05).
2. **`q9-reference-list.json` (Q9-1):** one row per reference track with the q9-rule §2 fields and the provenance flag
   (producer, handler digest, replay match). Acceptance: Q9-L01..L03 give their expected results; 0 flagged rows in R.
3. **`q9-emittability-report.json` (Q9-2):** every frozen note-producing tool of either arm over the q9-rule §9 domain
   (declared and control seed ranges), with the combination count and the collision list. Acceptance: Q9-L06/L07.
4. **Q9 oracle and fixtures:** implement q9-rule §3-§8 independently of the product reader (Q3 oracle conventions);
   build fixtures Q9-C01..C52 with the construction conventions and the builder check of q9-cases.md. Acceptance: every
   fixture gives its row's 9a, 9b, 9c and Q9 values under both columns; swapping C14's expected value makes the report
   fail (Q9-L08).
5. **`q9-calibration-report.json` (Q9-3):** the four disjoint sets of q9-rule §10 with the GEN-tool and P+ strata, the
   threshold-move log, both arms' fixture verdicts hashed.
6. **Sensitivity row:** the protocol's per-arm row "9c failures that replay from a GEN tool call" and the 9b
   GEN-replay coincidence count (q9-rule §8) need the logged tool calls and a replay on the pinned handler.

## Open point for the reviewer

q9-rule §13 item 4: under the b98 rule with the stated offset-0 comparison, b85r6's near-miss "one note in 8 altered"
fails by coverage (Q9-C21). Q9R confirms this before calibration or research revises the rule (new hash, dated note).
