# T-crit: restating claims that used `response.tool_input` (Codex 11.7.77, item 3, parts 1-2)

Written 2026-12-11 (EST) by a read-only research agent. Offline and doc-only: no provider call, no binary run, nothing
committed. Holdout paths were never opened, listed or hashed. **No original file was edited**; each restatement below
is the wording to use from now on, beside the original.

**Basis.** [truncation.md](truncation.md) §4 found that all 1,126 aisong role runs labelled `response.tool_input` contain
a request that stopped at `max_tokens`, and the 3 bench cells with that error all ended on an 8,192-token
`max_tokens` stop. [tool-input-crosstab.md](tool-input-crosstab.md) confirms it: 1,126 of 1,126 runs truncated, 0
complete; 0 tool proposals in any of them. The product's own meaning of the label is "tool arguments are not a JSON
object, exceed the limits, or do not match the offered tool's schema" (reference/guides/provider-operations.md:531). A
tool call cut off mid-write fails that check, so the label is mechanically right but names the symptom. In these
records its cause is always truncation, never a malformed request the model finished.

**Search.** docs/lab for `response.tool_input`, `tool_input`, "tool input", "malformed tool", "bad tool", "invalid
tool", "tool protocol", "failed loop", "role-loop failure", "loop failure" and Qwen-with-tool wording, leaving out
owner files, steer.md, codex files, holdout paths, the PDF cache, the idea inventory, engineering and reference specs,
and this folder. Literature counts of other systems' malformed tool calls (for example counterarguments.md:195,
Who&When) are out of scope: they are not our data.

**Headline.** No claim found used `response.tool_input` as evidence that the model wrote malformed tool requests. The
research that read the label closely already called it truncation (midi-tooluse-*). What changes is wording (bench
closeouts, T1 report), one definition (the truncation lower bound L, which leaves the label out), one role-success
implication (M3) and the mechanism reading of T2's cap result.

## A. Claude-vs-Qwen comparisons

| # | Claim (file:line) | Quote (≤15 words) | Count under the original label | Reclassified | Conclusion survives? | Revised wording |
|---|---|---|---|---|---|---|
| A1 | paper/manuscript.md:733 (same claim: :1166; technical-report.md:1158-1170; experiments.md:225; research-review-audit/rev04-x8-disclosure.md:49) | "37, all Qwen, failed ... on the output budget or the tool protocol" | 37 Qwen failures with no diagnostic; split by reason words 18 truncated, 12 tool-loop limit, 1 uncertain, 6 no MGL document (paper/assertionoutline.md:22). No `response.tool_input` label in it (Qwen; raw strings lost) | 0 moved: no tool_input in the split. The X38 regeneration of the same four arms (not the lost record) shows Qwen-with-tools cell failures 30 `response.truncated` + 15 `tool.loop_limit`, 0 `response.tool_input`; Claude with tools 0 failed | Yes. Claude 2 vs Qwen 44 failures stands; nothing in it rests on malformed calls | "... 37, all Qwen, failed with no compiler diagnostic (by their lost error strings: 18 truncated answers, 12 tool-loop limit stops, 1 uncertain, 6 with no MGL document)". Replace "the tool protocol" with "the tool-loop limit"; it was never a malformed-call count |
| A2 | paper/scope.md:26 | "Qwen tool-loop failures in MG-286 and MG-375" | not a tool_input count | Regeneration: loop limit and truncation only | Yes | unchanged; optionally "(tool-loop limit and truncated answers; no malformed-call label)" |
| A3 | paper/technical-report.md:2580 | "failures mostly output cut off by reasoning" (Qwen, MG-375) | not a tool_input count | already truncation | Yes | unchanged |

No Claude-side `response.tool_input` enters any Claude-vs-Qwen table: in the joined X38 lines (MG-286, MG-375, MG-642)
the label occurs 0 times for either model.

## B. Cap and turn conclusions

| # | Claim (file:line) | Quote (≤15 words) | Count under the original label | Reclassified | Conclusion survives? | Revised wording |
|---|---|---|---|---|---|---|
| B1 | research-review-audit/midi-tooluse-synthesis.md:25 (also midi-tooluse-traces.md:221-226, :284-285; midi-tooluse-evidence.md:180, :232; steer12-6-research-input.md:82) | "70 were tool calls cut mid-write (response.tool_input)" | 70 tool_input of 73 `max_tokens` stops, 491 role requests (RC1 stage 2, 22 briefs) | 70 truncations (traces.md:222 matched each one to a `max_tokens` stop). Join, all of stage 2 in the inventory: 152 tool_input entries in 288 role runs, every one in a truncated run | Yes; already stated as truncation | unchanged; add "(the label is the truncation symptom; 0 untruncated tool_input runs in 1,126)" |
| B2 | research-review-audit/midi-tooluse-evidence.md:232 | "A tool call cut at 400 fails as `response.tool_input`" | mechanism statement | confirmed on 1,126 / 1,126 runs | Yes | unchanged |
| B3 | research-review-audit/rulings-2026-12-10.md:663-664 (same definition: midi-lane-studies-protocol.md:76; lanes/t1-t2-analysis-plan.md:63; rc1-disclosure-register.md:1262-1263; agents-1210b/b4-analysis-prep-t1b-t2-rr-o.md:263) | "entries ... whose code is `response.tool_input`, `response.truncated`, `tool.loop_limit`" | T2 f numerator: three codes (plus A4 `budget.tokens`) | Two causes, not three: truncation (`response.tool_input` + `response.truncated`) and loop limit (`tool.loop_limit`) | Yes; f is unchanged in value | "Failed role loops = truncation failures (codes `response.tool_input` or `response.truncated`, both `max_tokens` stops) plus loop-limit failures (`tool.loop_limit`), plus A4 `budget.tokens`" |
| B4 | research-review-audit/agents-1210b/t2-result/t2-analysis.md:10-13, :32, :41 | "Tokens effect on f (400 minus 1500) ... 0.4508" | failed loops by cell (tool_input / truncated / loop_limit): (400,4) 31/2/7; (400,8) 33/4/10; (1500,4) 1/0/24; (1500,8) 3/0/8 | truncation / loop limit: (400,4) 33/7; (400,8) 37/10; (1500,4) 1/24; (1500,8) 3/8. Join check: 31, 26 runs (33 entries), 1, 3; all truncated | Yes, and sharper: the tokens effect is a truncation effect. The failed rule "mean f at 1500 ≤ 0.30" (0.48) fails on loop-limit stops, not truncation | "At a 400-token role cap, 70 of 87 failed role loops were truncated tool calls (labelled `response.tool_input` or `response.truncated`); at 1,500, 4 of 36 were, and the rest were loop-limit stops (24 at 4 turns). Raising the cap removed truncation and exposed the turn limit." |
| B5 | research-review-audit/midi-tooluse-synthesis.md:70 | "role-loop failure rate falls from the stage-2 level (about 78%)" | 105 failed / 135 loops (70 tool_input, 32 loop_limit, 3 truncated) | 73 truncation, 32 loop limit | Yes | "... from the stage-2 level (about 78%: 73 truncated tool calls and 32 loop-limit stops in 135 loops)" |
| B6 | research-review-audit/t1-report.md:42 | "5 `tool.loop_limit` ... and 1 `response.tool_input`" | 1 tool_input cell (claude-tools P019 s2) | 1 truncated answer: request 2 stopped at 8,192 of 8,192 output tokens, ok=true, cell failed | Yes. Rule (a) counts loop_limit (5, fails) and rule (b) counts acceptance; neither moves | "5 `tool.loop_limit` (1 in seed 2, 4 in seed 3) and 1 answer truncated at 8,192 output tokens (recorded as `response.tool_input`)" |
| B7 | research-review-audit/lanes/exploratory-closeouts.md:230 | "had one sent request fail (response.tool_input, checkpoint :96)" | 1 (P42@6 claude-tools P010 s42) | 1 truncation: 8,192 of 8,192, ok=true on the wire | Yes (cell counted finished, failed) | "had one sent request stop at 8,192 output tokens (recorded as `response.tool_input`, checkpoint :96)". Truncation count for P42@6 becomes 1 (truncation.md §2), not 0 |
| B8 | research-review-audit/lanes/closeout-nonwriter-check.md:103 | "P010#2 response.tool_input (sent)" | 1 | 1 truncation (same request as B7) | Yes | "P010#2 truncated at 8,192 (recorded as response.tool_input; sent)" |
| B9 | research-review-audit/agents-1210b/b83-t6-ready-drafts.md:310-311 (same rule: b95/o-plan.md:83, b95/rr-plan.md:79) | "entries ending in `: response.truncated` or `: tool.truncated`" | L counts only those labels: 167 role runs in the joined aisong cells | Adding `: response.tool_input`: 1,291 role runs with a truncation failure entry (1,126 + 167 − 2 with both). No L value had been computed in a committed file | L stays a lower bound but misses 87% of truncated roles | "L = entries ending `: response.truncated`, `: tool.truncated` or `: response.tool_input` (the last is a tool call cut at `max_tokens`; 1,126 / 1,126 checked)" |

## C. Role-success claims

| # | Claim (file:line) | Quote (≤15 words) | Count under the original label | Reclassified | Conclusion survives? | Revised wording |
|---|---|---|---|---|---|---|
| C1 | research-review-audit/midi-tooluse-traces.md:282 (also midi-tooluse-synthesis.md:26-28; steer12-6-research-input.md:83) | "Role tool loops fail most of the time (105 of 135)" | 105 failed (70 tool_input) | 73 truncation + 32 loop limit | Yes | unchanged; the synthesis's "failed for a mechanical reason" is right: 70% of failures were truncation |
| C2 | research-review-audit/midi-tooluse-traces.md:287 | "No role loop produced a tool proposal (0 in 132 lines)" | 0 proposals | Join: 0 tool proposals in all 1,126 tool_input runs; 71 of 3,516 role-loop lines in the joined aisong cells have any | Yes | unchanged |
| C3 | research-review-audit/tool-use-pilot-feasibility.md:22-24 | "It does not show that aisong's role tool loops fail." | not counted there; M3 records: 129 of 174 role runs tool_input | M3: 150 of 174 role runs had a truncated call and a truncation failure; 21 more failed only on the loop limit; 171 of 174 recorded a failure | **Partly.** The narrow point holds (RC1 arm B's loop limit was the bench route). The implied "aisong role loops work in M3" does not: M3's songs committed while most role loops failed on truncation | "It does not show that aisong's role loops hit the loop limit. In M3 aisong committed 29/40 songs, but 150 of 174 role loops were cut at the 400-token role cap (recorded as `response.tool_input`) and their contributions fell back to Offline (item 56)." |

## D. Records that carry the label (not claims; no change needed, read as truncation)

- claude-code-arm/paired/offline-extract.tsv: 29 rows name "first role tool-loop failure <role>: response.tool_input"
  in `other_first_event`; read as "first role truncation".
- claude-code-arm/paired/sample-80-failure-v1.tsv:73 and cell-inventory.tsv (3 bench rows): error
  `response.tool_input`; each is a truncated 8,192-token answer. The inventory's `max_tokens` column misses these 3
  (truncation.md §2).
- Outcome tables that list `response.tool_input` beside `response.truncated` as "not accepted" or "failed loop"
  (b4-analysis-prep:57, :196, :288; b95/t1b-plan.md:115; t1-t2-analysis-plan.md:85): both are outcomes there, so the
  merge changes no classification.

## Which claims change

- **Wording only, counts kept:** B6 (T1 report), B7 and B8 (P42@6 closeout and check), A1 ("tool protocol" means the
  loop limit), B3 and B5 (two causes, not three).
- **Interpretation sharpened:** B4 (T2: the 400 vs 1,500 effect is truncation; at 1,500 the loop limit is what keeps f
  above 0.30).
- **Definition changes the number:** B9 (lower bound L: 167 -> 1,291 role runs once `response.tool_input` is included).
- **Conclusion narrowed:** C3 (M3 role loops did fail, mostly on truncation, though the songs committed).
- **Unchanged:** A2, A3, B1, B2, C1, C2.
