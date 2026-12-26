# C1: CLI parity check report (descriptive only)

Run 2026-12-11, 17:20-17:45 EST.
- Binaries: the lead's copy of commit 69bdf1c16 (C:/GIT/MidiGenesis-tmp/c1-bin-69bdf1c16; SHA256SUMS sha256 c1055f2d…).
- CLI: Claude Code 2.1.332, model claude-opus-5-5 (served model claude-opus-5-5 per modelUsage on every cell), subscription auth (apiKeySource none).
- Script: run_cell.py, research/paper 0030b6af8.
- Weekly use: 15% at the start and 15% at the end.
- Under amendment v3, CLI cells are a separate arm, never pooled. This report only describes differences.

| Cell | Prompt | Outcome | Turns | Time (s) | Estimate (USD, not spend) | MIDI bytes | API record of the same prompt (R-1 B2-B4, claude-tools arm) |
|---|---|---|---|---|---|---|---|
| 1 | B01 | finished | 8 | 71 | 0.94 | 36,623 | no API record (frozen brief) |
| 2 | B02 | finished | 10 | 138 | 0.63 | 7,214 | no API record |
| 3 | B03 | finished | 8 | 45 | 0.29 | 8,290 | no API record |
| 4 | P001 | finished | 9 | 58 | 0.37 | 5,985 | seeds 2-4: all failed, tool.loop_limit after 2 requests, 0.09-0.12 USD |
| 5 | P002 | finished | 9 | 56 | 0.35 | 14,579 | seeds 2-4: all failed, tool.loop_limit, 0.05-0.09 USD |
| 6 | P003 | finished | 11 | 86 | 0.48 | 12,175 | seeds 2-4: all failed, tool.loop_limit, 0.07-0.11 USD |

Song hashes: c1-index.csv. Transcripts stay in out/claude-code-arm/c1 (not committed).

## What differs

- **Completion.** The CLI finished 6 of 6 cells. On P001-P003 the API arm failed 9 of 9 at its tool-loop limit.
  - The loop budget is a likely reason: the CLI had a 40-turn cap and used 8-11 turns, while the product's tools arm stopped after 2 requests. C1 cannot show that it is the main one, because the system prompt, the task text around the brief, the tools and the build differed as well (corrected 2026-12-25).
  - Claude Code also brings its own system prompt and its own reading of the MidiGenesis guide (guide_read), and each run took its own path through the tools.
- **Tool path.** Each CLI cell read the composer guide, validated MGL 2-4 times (fixing its own errors), linted, compiled one candidate and saved it to a draft branch through `--grant-propose`. Nothing was merged into main; approval stays with the person.
- **Cost.** The CLI estimates are 3-10 times the API arm's billed cost per cell, because it used more turns and read the guide. On the subscription these are notional figures that count against the weekly limit, not dollars.

## Limits

- 6 cells, one run each. There is no seed or temperature control on the CLI, so run-to-run spread is unknown; C2 measures it.
- "Finished" means a validated saved revision with non-empty MIDI. No musical quality judgement or metrics are made here.
- The API comparators are the R-1 records (seeds 2-4), not new API runs. The prompts match, but the system prompt, loop and caps differ. The frozen briefs B01-B03 have no API record in that format.

## Isolation and setup

- **Startup record:** init showed only the MidiGenesis tools, no plugins, skills or agents, apiKeySource none, and no hook events. This holds after turning off 4 builtin plugins with `enabledPlugins` and setting CLAUDE_AGENT_SDK_DISABLE_BUILTIN_AGENTS.
- **Dev tries:** 3 tries on a dev copy, kept in out/:
  - try 1 was void (plugins);
  - try 2 was wrongly recorded as finished: the server had no `--grant-propose`, so the save was refused. The script is now fixed;
  - try 3 finished.
