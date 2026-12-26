# C2: CLI run-to-run spread (descriptive)

Run 2026-12-11, about 18:15-18:30 EST.
- Setup is the same as C1: the lead's 69bdf1c16 copy, Claude Code 2.1.332, claude-opus-5-5 on subscription auth, and amendment v3 isolation (clean init on every cell).
- Weekly use was 15% at the start.

| Prompt | Repeat | Outcome | Turns | Time (s) | Estimate (USD) | MIDI bytes |
|---|---|---|---|---|---|---|
| B01 | 1 / 2 / 3 | finished x3 | 7 / 11 / 9 | 61 / 100 / 52 | 0.32 / 0.53 / 0.30 | 37,457 / 36,623 / 26,706 |
| P001 | 1 / 2 / 3 | finished x3 | 8 / 9 / 10 | 58 / 55 / 64 | 0.34 / 0.31 / 0.37 | 4,684 / 7,117 / 5,866 |
| P003 | 1 / 2 / 3 | finished x3 | 10 / 7 / 10 | 56 / 42 / 61 | 0.34 / 0.24 / 0.38 | 10,621 / 14,142 / 8,111 |

**Findings:**
- Completion: 9 of 9 finished. With C1, that makes 6 of 6 again on B01, P001 and P003 (C1 cells 1, 4 and 6).
- No two takes are identical. All 9 MIDI hashes differ from each other and from C1's, so the CLI produces a new song on each run.
- Spread within one prompt:
  - turns 7-11;
  - time 42-100 s;
  - estimate 0.24-0.53 USD;
  - MIDI size varies by up to 1.5x (B01 and P003).
- Against C1 for the same prompts: C1's B01 estimate of 0.94 sits outside C2's B01 range (0.30-0.53). Run-to-run spread in the estimate is therefore large, and a single CLI cell's cost should not be read as typical.

**Use for the paired study:** a backend difference counts as larger than noise only if it is outside these within-prompt ranges. Completion shows no spread here, since every cell finished. Song content differs on every run, so the paired comparison must use metric distributions, not hash identity.

**Limit (added 2026-12-25):** no system text of ours was passed, so every cell ran with Claude Code's own standard prompt of version 2.1.332. The spread holds for this setting only, not for the factory songs, which were given our own system text.

Hashes are in c2-index.csv. Transcripts stay in out/claude-code-arm/c2. No quality judgement is made.
