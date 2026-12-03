# Pilot P1a: the current product's AI song flow on EP briefs (real Claude, then Qwen)

Owner approval 2026-12-03: "Approve $1.50". The Claude total cap is 63.741685 USD (62.241685 already counted by the harness, which charges a dispatch without a result at its worst case, + 1.50),
enforced by the existing harness's wire guard (`real_validation aisong --cap`): the worst case is computed before
each send, there is no resend, and the run stops at the cap. Research only: no product code, the key is passed as a
file path, and spend lines go to the shared `.autonomy/evidence/real-runs-20261201/spend.jsonl` under target
`RESEARCH-P1/...`.

## Why P1a first
The harness runs the product's current flow: MG-593 plan, then the coordinator with the MG-611 role tools. The lab
prompt kit is not wired in (EP-23), so P1a is the **baseline** that P1b (kit prompts, after engineering) will be
compared against. It measures what the product gives today on our briefs, against the same guards pilot P0 used.

## Runs
| run | provider | brief | duration |
|---|---|---|---|
| C1 | Claude Opus (effort medium) | Ignition (below) | 200 s |
| C2 | Claude Opus (effort medium) | First Light (below) | 170 s |
| Q1-Q4 | Qwen 3.8-27b (LM Studio, once free) | all four EP briefs | as P0 |

Expected Claude cost is about 0.53 USD per run (MG-607). If C1 costs more than 0.95 USD, C2 is skipped.

## Briefs (natural language, from docs/lab/ep-pilot/BIBLE.md S0)
- **Ignition:** "Driving, bright synth-pop instrumental in D major at 116 BPM, the energetic opener of an EP about a
  lighthouse night. Verses on I-V-vi-IV with a four-on-the-floor beat, choruses on I-V-bVI-bVII with a rock beat, a
  singable saw-lead hook that returns in every chorus, square arpeggio on top, warm pad and polysynth ostinato in
  the choruses, a bridge, about three minutes twenty."
- **First Light:** "Calm acoustic closing instrumental in G major at 84 BPM: piano verses on I-vi-IV-V with a flute
  melody, a broad anthem chorus with strings and a saw lead, brushed drums, ending on a bVI-bVII-I cadence, about two
  minutes fifty."

## Measured per run (same guards as P0)
- Length in bars and seconds, compared with the brief.
- Hard gate and register collisions.
- Lead strong-beat chord tones (fit.py), and stepwise ratio and interval entropy over all lead tracks.
- Chorus hook recurrence.
- Requests, tool calls, proposals applied, cost and wall time.

Results go in `RESULTS.md`. MIDI and renders go to `out/p1-2026-12-03/`.
