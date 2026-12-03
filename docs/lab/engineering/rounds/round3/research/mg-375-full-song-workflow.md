# MG-375 Full song workflow: research notes

Round 3 research note. New source S745 (read live on 2026-12-01, read-only page fetch); reused S580 (tool-use pricing),
S743 (single writer), S744 (event sourcing) and the MG-060 five-minute reference specification.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S745 | Writing effective tools for agents | Running an evaluation; Choosing the right tools; Token efficiency | Evaluate tools on realistic multi-step tasks with verifiable outcomes; track accuracy, tool calls, tokens, errors; fewer tools are better. | Run the same study as plan-only and curated tool-use and compare metrics, repair turns, calls, tool calls, tokens and cost before claiming a benefit. | Tools on by default; the full registry. | `full_song_check` checkMockVariants. |
| S580 | Tool use with Claude | Pricing | Tool definitions and each tool round trip are billed input tokens. | Count every tool turn as a call in the shared budget and in the report. | Count one call per task. | `full_song_check` (tool-use calls = 2 x plan-only calls). |

Result of the mock comparison (scripted mocks, not models; evidence `.autonomy/evidence/MG-375/`): with identical
scripts both variants produce the same final draft (equal content hash; every metric delta 0), the same 28 repair
turns (the scripted error schedule), 168 versus 336 calls and 252 000 versus 504 000 tokens (illustrative cost
estimate). This validates the harness and shows the token cost of one extra tool turn per request; it says nothing
about whether tools help a real model. The real Claude/Qwen comparison is **pending owner approval (MG-375 real
gate)**: it needs an approved budget and was not run.

Design notes: tasks are one track in an 8-bar window inside one section (140 tasks); stages run even then odd windows
as MG-373 batches over the previous merged draft; sustains crossing a section end are clipped (47 in the reference)
so section boundaries hold; windows without notes are reported as analysis outcomes (no change). Main changes only by
the person's approval of the final draft; an approval prepared before a manual edit is refused as stale.

Limitations: symbolic measurements only; no listening, human or real-model evaluation.
