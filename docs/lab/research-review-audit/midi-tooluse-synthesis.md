# Tool use for MIDI songs: synthesis, study design and ranking (2026-12-10, about 00:15 EST)

Owner, verbatim via the PM session (about 23:05 EST 2026-12-09): "look into these further, they seem promising,,
espeically the tool use, it could be worth studying the evidence". MIDI lane, not evidence. Doc-only review, no spend.

Sources: midi-tooluse-evidence.md (MG-375, RP-031 arm B, code at 3190b5597), midi-tooluse-traces.md (process fields
of R-1 and stage-2 aisong; no MGL, song or metric values read), midi-tooluse-literature.md (12 papers, ids verified),
and the lead's code reading relayed by the PM.

## 1. What the evidence says

1. **MG-375 is an underpowered null, not a negative result.** One run per variant on one reference song; the only
   pass/fail outcome (windows merged) was 140/140 in both arms; 101 metrics with no registered direction. The robust
   fact is cost: 2.3x with tools (9.46 vs 21.72 USD). It ran `fullsong` (per-window note writing, tool limit fixed at 8)
   and its tool arm made 520 tool calls, so the aisong 400-token role cap does not explain it. The code comment
   role_tools.cpp:3-4 ("measured a benefit") overstates it.
2. **RC1 arm B (bench, `--tool-iterations 2`) never got a check result back.** In 83 of 89 cells call 1 was an engine
   lookup; in 69 call 2 sent a draft to `mgl_check`; the limit then ended the cell before the checker's answer was
   used (no final call at the limit, toolloop.cpp:190). The sequence was orderly, not wandering. Each cell needed at
   least 3-4 calls. The bench default is 6 (real_validation.cpp:2262); MG-286's "Claude + 2 MGL tools" had 55 accepted
   and 0 failed (setting unrecorded). So RC1's 0/89 measures the limit, not tool use. The "tools arm was cheaper"
   reading (OPP-16) is an artifact of cells that stopped with no answer.
3. **Inside aisong, the role tool loops are crippled by a 400-token answer cap.** Every role answer is capped at 400
   output tokens in mg_core (specialist_util.cpp:144, theorist.cpp:443), whatever `--max-tokens` says. In stage 2,
   73 of 491 role requests ended on max_tokens; 70 were tool calls cut mid-write (response.tool_input). The 4-turn
   role limit (role_tool_session.h:29) was hit 32 times. 105 of 135 role loops recorded a failure. Songs still
   completed (22/24; the 2 failures were plan refusals), because a failed role falls back offline. So tool use inside
   songs has barely been tested: most role loops failed for a mechanical reason.
4. **Literature.** Tool loops help when the tool returns new, specific, reliable feedback (a validator's errors, tests);
   self-critique without new signal does not help. Most of the gain comes in the first 1-3 feedback rounds. Compare
   arms at equal spend. Prediction for MGL: `mgl_check` in the loop should raise plan validity with a budget of about
   3-6 calls; the search tool (options, not errors) should not. None of this evidence measures musical quality.

Answer to the PM's question: the 400-token truncation does not explain MG-375 (different command, tools worked), but
it does mean aisong's role tool use was never given a fair test, and RC1's arm B was cut off by its limit. "Tools
don't help" is not established anywhere in the record; neither is "tools help".

## 2. Two exploratory studies (MIDI lane, not evidence)

Both are labelled "MIDI lane exploratory, not evidence", are never pooled with RC1, use the wrapper and the per-song
credit gate, and report n, cost and every failure. No listening claim; offline metrics are guards, not quality.

### T1. Bench tool budget on the frozen binary (no code; about 30-40 USD)

- **Question.** With the limit no longer cutting the loop, does the validator loop raise plan acceptance per USD?
- **Arms.** `bench --arms claude-tools --tool-iterations 6` (the bench default) vs `--arms claude-direct-mgl`, both
  `--repairs 1 --a4 no --effort medium`, prompts P001-P030 (tuning set only, never holdout), seeds 2 and 3, paired by
  prompt x seed: 120 cells. Compiled MIDI is kept and recompiled offline at 0 USD (plan-only songs).
- **Outcomes.** Primary: accepted cells (the bench's own acceptance) per arm, paired. Secondary: loop_limit count,
  calls and repair turns per cell, USD per accepted cell, offline diagnostics as guards.
- **Positive result.** claude-tools at 6 has at most 3 of 60 loop_limit cells, and its acceptance is at least
  claude-direct-mgl's (paired difference >= 0 with the 90% interval above -10 points), at no more than 2x the USD per
  accepted cell. Tool use "pays" only if acceptance per USD is at least equal.
- **Needs.** A wrapper v5 with a strict `bench` allowlist (`--arms` exactly claude-tools or claude-direct-mgl,
  `--prompts` 1..30, `--seeds` list, `--repairs` 0..4, `--tool-iterations` 1..32, `--a4 no`, `--effort`, strict
  `--dry-run`), the bound S + the line's dry-run worst case, research GO.

### T2. Role answer length and turns on the reserve build (about 4-6 h engineering; reserve 100)

- **Question.** Does removing the 400-token role cap (and, separately, more turns) turn failed role loops into working
  ones, and does that change the songs?
- **Build.** Reserve-only flags `--role-max-tokens` (default 400, byte-identical) and `--role-tool-turns` (default 4,
  range 2..8), new reserve binary and sha256, its own tests, wrapper update, research GO. Unfrozen, not evidence.
- **Design.** 2 x 2: role tokens {400, 1500} x turns {4, 8}; 12 MIDI-lane briefs (the five genre fixtures, never the
  tuning or holdout sets) x 2 seeds = 96 songs at 180 s, effort high. Order: brief-major, the 4 cells of each brief and
  seed consecutive in a pre-logged random order, so any stop (reserve cap, keys, time) leaves balanced blocks.
- **Outcomes.** Primary: role-loop failure rate per song (tool_input + truncated + loop_limit over role loops), paired.
  Secondary: approved proposals per song, song completion, plan validity, offline diagnostics (guards), USD and wall
  time per song.
- **Positive result.** At 1500 tokens the role-loop failure rate falls from the stage-2 level (about 78%) to 30% or
  less, with completion not worse and USD per song at most 2x. Turns 8 vs 4 counts only if loop_limit hits fall and
  approved proposals rise. A musical benefit needs the owner's own blind A/B (randomised pairs, key kept outside the
  listening folder); research makes no listening claim.
- **Cost.** About 0.6-1.5 USD per song: 60-100 USD, bounded by the reserve share cap of 100.

## 3. Ranked recommendation for the remaining spend

1. **Longer songs and three seeds per brief** (180 s, seeds 1-3, effort high): already agreed; direct usable value.
2. **T1** (frozen, about 35 USD): the cheapest clean answer to "is tool use worth it", and it yields MIDI.
3. **T2** (reserve 100, if engineering can build and test it by Thursday): tests the real defect in song-level tool
   use; if positive it is the strongest Round 8 case for raising the role cap.
4. **Effort xhigh**: spend without evidence; only in M5 after one test song.
5. **Larger `--max-tokens`**: no plan call hit 8192 in stage 2; it does not reach role calls. Not useful now.

Not recommended: `production` (loose `--dry-run`), `--effort max`, any lock change.

## 4. Findings for engineering (Round 8)

- The 400-token role answer cap (specialist_util.cpp:144, theorist.cpp:443) cuts 70 of 491 role tool calls mid-write.
  Proposed: a budget-derived role answer limit with a test that a full tool call fits.
- role_tools.cpp:3-4 says MG-375 "measured a benefit"; the records say no quality claim. Fix the comment.
- The dry-run worst case for aisong prices 32 role calls at `--max-tokens` (8192), but role calls are capped at 400,
  so the 46.70 USD worst case overstates the real bound about 20-fold for role calls.
