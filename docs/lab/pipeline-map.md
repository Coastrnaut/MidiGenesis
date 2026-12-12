# What exists for AI song and album production (map, main at a52136ad)

**Historical.** Research map (2026-12-02), compiled by reading the source at a52136ad, not by running it; paths for
engineering to verify. It was an input to the [production strategy](production-strategy.md) and the
[engineering plan](engineering-plan.md). It does not describe the current product.

## Main findings at a52136ad
- 20 role profiles existed, but the coordinator's runnable list (`src/orchestration/coordinator.cpp:29-36`) held 9 roles.
  The melody, bass, rhythm, percussion, orchestrator, counterpoint, expression, form and genre specialists never ran in
  the AI song flow. Per-track role generation existed only in the MG-375 `full_song_workflow.h`, in 8-bar windows.
- The CLI never contacted a model.
- `batch` and `campaign` ran offline only, with no LLM. No album, setlist or collection concept existed.
- Blind A/B packages (MG-284) existed, but no study had been run.
- Real runs (evidence in `.autonomy/evidence/`):

  | Run | Requests and tool use | Result | Cost |
  |---|---|---|---|
  | MG-607 Claude Opus 5.5 | 23 requests, 6 roles, about 34 tool calls | 1 proposal applied, **20 bars** | 0.53 USD |
  | MG-607 Qwen 3.8-27b | 10 requests, 0 tool calls | 30 bars | free |
  | MG-375 tool-use variant | 455 requests | full song | 21.72 USD |

  Cumulative Claude spend was then about 62.24 of the 71.71 USD cap.

## Gaps that matter for strong songs
1. Generation specialists are not run in the main flow, so AI songs come out at 20-30 bars.
2. No album layer.
3. Some plan constructs are not generated: ENERGY TO, VARIATION, DEVELOPMENT, VOICING, CADENCE.
4. THEMEs loop blindly against the harmony.
5. Metrics are gameable, and `theme_recurrence` reads 0 for MGL songs.
6. The benefit of tool use for song quality is unmeasured.
7. No path saves a .mid from MCP.
8. Listening is owner-only, and preferences are not yet fed back into ranking.

Full text (roles, song flow, providers and budget, evaluation): this path on branch `research/paper` at 85a6ad01b.
Line numbers cited elsewhere (for example `:75`, gap 4) refer to that path on main at db4cb7b6b.
