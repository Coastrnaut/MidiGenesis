# b138: open items L5, L7, L8 from b133/b137 (2026-12-10)

Scope: `docs/lab/paper/manuscript.md` (ms, CRLF kept) and `docs/lab/paper/technical-report.md` (TR, LF kept) only.
Outcome-blind: no RC1 outputs, cells.jsonl, MidiGenesis-out or rulings-2026-12-10.md were read. No commit.

## L7: metric count

Source: `docs/metrics/metric-registry.json` (`count` field and `len(metrics)`), checked by revision:

| revision | date | count |
|---|---|---|
| f30c9b8d (paper pin) | - | 110 |
| 46b6b3b44 / 5b40e8e49 | 2026-12-03 | 110 / 118 |
| c68c9b4d | - | 118 |
| fc78084ba | 2026-12-06 | 124 (first commit with 124) |
| 3a90162ba (REV-12 audit) | - | 124 |
| origin/main 9838edc74, HEAD 4cd677201 | 2026-12-10 | 124 |

The 110 of the TR's first revision equals the registry at the pin (and the unpinned inventory).

- ms 1619: "all metrics in the current registry (124; 110 in the unpinned inventory)" ->
  "all metrics in the current registry (124 in `docs/metrics/metric-registry.json` on main, 2026-12-10, a count
  unchanged since fc78084ba of 2026-12-06; 110 at the pin f30c9b8d and in the unpinned inventory)".
- TR 1739 (9.4 item 3, first revision): "so all 110 metrics, including gap fill," -> "so all 110 metrics (the registry
  at the pin f30c9b8d, `docs/metrics/metric-registry.json`; 124 in the current registry on main, 2026-12-10, since
  fc78084ba of 2026-12-06; manuscript Section 10.2), including gap fill,".

## L8: code line ranges and the reasoning share

`git show f30c9b8d:src/orchestration/llm_song_plan.cpp`: 155 = `llmPlanRequest(...)` header; 159 = the 4,096 default
(`maxTokens > 0 ? maxTokens : kDefaultLlmPlanMaxTokens`); 161-165 = the repair block (adds only `code` and `where` of
each reason; no rejected plan); 166 = turn push; 167-168 = return and close; 170-184 = request digest. So TR `:159`,
`:161-165` and `:170-184` are right; ms `:155-166` stops mid-function and is not the repair content.

- ms 731: `src/orchestration/llm_song_plan.cpp:155-166` at f30c9b8d -> `src/orchestration/llm_song_plan.cpp:161-165`
  at f30c9b8d (now one range in both files, matching TR 339 and 1163).

Reasoning share: `docs/lab/p1/RESULTS.md:14-17` (Qwen P1 table, "output tokens (reasoning)") gives 33,109/35,221,
40,493/42,136, 56,566/59,920, 18,116/19,095: pooled 148,284 of 156,372 = 94.83% (per-run mean 94.84%). `:68` states
"94%" (truncated); the TR's 95% was the same measure rounded. TR now gives the counts and both source lines.

- TR 1396: "was 95% of output tokens in the P1a local arm" -> "was 148,284 of 156,372 output tokens (94.8%, pooled over
  the four runs; `docs/lab/p1/RESULTS.md:14-17`, stated as 94% at `:68`) in the P1a local arm" (now 2 lines, 1396-1397).
- TR 1419 (table T, P1a row): "reasoning 95% of output tokens" -> "reasoning 148,284 of 156,372 output tokens (94.8%;
  `docs/lab/p1/RESULTS.md:14-17`, 94% at `:68`)".

## L5: T1 in item 31

Definition, ms 1535-1537 (8.3 item 31): lines "designed or changed after earlier results were known".
T1's design: protocol `research-review-audit/midi-lane-studies-protocol.md` (frozen 0568fe356, 2026-12-09 23:11 EST),
line 13 gives its rationale as `midi-tooluse-synthesis.md` (0bbc15a6f) and related files; the synthesis (line 6)
draws on MG-375 and RP-031 arm B results, and T1's decision rule (a) ("limit no longer binding", tool iterations 6)
answers an earlier observed loop limit. ms 55 and 104 also list T1 among the later studies started after the freeze.
The protocol being frozen before T1's first send does not change this: the definition is about design timing relative
to earlier results, not T1's own. Clearly included, so added.

- ms 1535: "31. **Later lines are outcome-informed.** T1b, T2, RR, ..." -> "31. **Later lines are outcome-informed.**
  T1, T1b, T2, RR, ...".

## Status

L5, L7, L8 closed. Diff: ms 3 lines, TR 3 lines (+1 wrapped line). Line endings checked with `file` and a byte count
before and after (ms 1909/1909 CRLF; TR 0 CRLF of 2062 LF).
