# Prompt kit for pilots P1/P2 (lab draft, 2026-12-02)

Research draft for the stages in [production-strategy.md](../production-strategy.md). Nothing here is wired into
the product and nothing was sent to a provider; token figures are estimates from prompt sizes and MG-607 averages.
Rules come from [songwriter-guide.md](../songwriter-guide.md), the song trials ([songs/TRIAL.md](../songs/TRIAL.md),
[songs2/NOTES.md](../songs2/NOTES.md)), [mcp-trial.md](../mcp-trial.md) and the literature implications L1-L15
([literature-llm-composition.md](../literature-llm-composition.md)).

| file | stage | provider | output |
|---|---|---|---|
| [01-album-bible.md](01-album-bible.md) | album bible | Claude (Qwen 2nd opinion) | JSON `mg.lab.album_bible/1` |
| [02-tracklist-arc.md](02-tracklist-arc.md) | track list and arc | Claude + offline re-order | JSON `mg.lab.track_list/1` |
| [03-s0-song-spec.md](03-s0-song-spec.md) | S0 song spec | Claude (Qwen variants) | JSON `mg.lab.song_spec/1` |
| [04-s1-mgl-plan.md](04-s1-mgl-plan.md) | S1 MGL plan | Claude (Qwen variants) | MGL 1 text |
| [05-s2-hook-themes.md](05-s2-hook-themes.md) | S2 hook and themes | Claude 2 + Qwen 2 | JSON `mg.lab.themes/1` -> THEME lines |
| [06-s5-critique-diff.md](06-s5-critique-diff.md) | S5 critique | Qwen first, Claude final (tools) | JSON `mg.lab.mgl_diff/1` |
| [07-pairwise-judge.md](07-pairwise-judge.md) | S7 judge | Qwen both orders, Claude tie-break | JSON `mg.lab.judge/1` |
| [test-protocol.md](test-protocol.md) | P1/P2 protocol | | |

## Conventions used in every file
- Placeholders are `{{NAME}}`. Every prompt forbids artist imitation and copied music.
- Qwen gets **facts in the prompt** (it made 0 tool calls in MG-607) and must fit its 8,192-token context.
  Claude may use the role's curated tools ([role-toolsets.md](../../round4/role-toolsets.md)) but also gets the
  facts, so tools confirm rather than discover.
- Output is JSON or MGL only; the harness turns JSON into MGL. Every stage has offline guards, then at most 1
  repair turn (2 per theme in S2) whose message names the check, the location, the measured value and the
  required value.
- Metrics are alarms with bands, never targets. Nothing in the kit claims musical quality; only owner listening does.

## Compared with the current product prompts

| product prompt (source) | what it does | gap against the kit | what would change |
|---|---|---|---|
| MGL plan, MG-593 (`src/orchestration/llm_song_plan.cpp`, `systemPrompt`) | asks for COMPOSITION, KEY, TEMPO, METER, 1-64 SECTIONs; HARMONY and TRACK optional; appends `mgl::modelReference()`; max 4096 output tokens | no spec layer before MGL (L1); no section floor, loop rule, register layout, avoid list or engine limits; harmony/tracks optional; the draft keeps title, key, tempo, meter and sections | split into K3 spec + K4 plan; add the 7 plan rules and engine limits; require HARMONY and TRACK with REGISTER |
| MGL plan repair (`llmPlanRequest`) | lists rejected `code at where` | the message text and required value are dropped, so the model guesses the fix | K4 repair wording: check, where, found, required |
| Lead composer form (`lead_composer.cpp`) | JSON form types with relative weights and energy shape | weights, not bar counts; no loop or section-length rules | K3 `form` with bars, loop-divisible lengths |
| Melody specialist (`melody_specialist.cpp`) | 1-4 hooks as scale degrees and rhythm filling given bars; 600 output tokens | no chords given, so no strong-beat chord-tone rule; no stepwise band, loop-length, contour or chorus-peak rules | K5: chord-per-beat slots injected, 7 checked rules, per-theme repair |
| Critic and analysts (`specialist_util.cpp` `providerCommentary`, `independent_critic.cpp`) | <= 600-char commentary on findings JSON | prose, not executable (L4); no citation of facts; critic tool set cannot propose or validate MGL | K6: MGL statement diff citing fact ids; add `mgl_validate` to the critic set or route the diff to a planning role |
| Role tool guidance (`role_tool_session.cpp`) | inspect, measure, check draft, propose, answer | good for Claude; Qwen skips tools entirely | K6 facts block for both; Claude keeps the tool order |
| Context payload roles (`src/gui/ai_connection.cpp`) | one `mg.role.result` per region | no stage guards beyond schema | stage guards from K4-K6 before staging |
| Benchmark real arm (`comparative_benchmark.cpp`) | one-shot full MGL piece, 32-128 bars | this is the P2 one-shot baseline | keep as the control arm |
| (none) | no album bible, track list, arc or pairwise judge prompts | missing (EP-8, EP-10) | K1, K2, K7 |

Engineering items this kit depends on or motivates: EP-2 (theme length warning), EP-4 (fit metric), EP-5 (anti-
gaming guards), EP-7 (MGL to candidate), EP-9 (cross-track motifs), EP-10 (judge), EP-18 (songwriter guide as role
prompt text), EP-20 (melody metrics over all melody tracks), EP-21 (gate reasons). Until those land, the lab
helpers (`songs/fit.py`, `songs2/melody.py`, `songs2/collide.py`, the `build.py` theme checker) compute the facts.
