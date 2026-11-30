# MG-128 real local run after the engine-id fix: approvals, conditions, before/after

## Owner approvals (given in chat on 2026-11-30, relayed by the lead)

- "The owner chose to run MG-128 with their local model on 2026-11-30."
- Model `qwen/qwen3.8-27b`, loaded in LM Studio and served at `http://127.0.0.1:1234` (OpenAI-compatible).
- License: apache-2.0 on the official Hugging Face card `Qwen/Qwen3.8-27B`.
- Only loopback (127.0.0.1) calls; no remote host, no API keys, no Claude calls, no downloads.

## Conditions

- Same harness, briefs, seeds and settings as the "before" run
  (`../20261130T180734Z/`): max output tokens 4096, timeout 900 s, temperature 0.7, top_p 0.9,
  2 attempts (1 repair turn), structured output on (LM Studio `response_format` JSON schema).
- Source revision `a90a9d2ae9419514d54f9246ed51683eb8af1345`: the MG-173 amendment (engine catalogue) on
  top of the "before" revision. The plan prompt now lists at most 8 registry engine ids per track role (the
  requested genre's own strategy first), `tracks[].engine` is an enum of those ids in the output schema, and a
  repair turn names a rejected id with the valid ids for its role. Semantic validation and the offline
  fallback are unchanged.
- Release build, Windows 11 x64 reference host. Pre-check: `curl -s http://127.0.0.1:1234/v1/models` listed
  `qwen/qwen3.8-27b` and `text-embedding-nomic-embed-text-v1.5`; the harness listing (guarded transport,
  26 ms) returned the same ids.
- Reasoning text was never read or stored; only `reasoning_tokens` counts are recorded.

## Before / after per brief

| Brief | Before (18:07Z) | After (19:03Z) |
|---|---|---|
| calm-piano-d-major | fallback after 2 attempts (`catalog:gentle_piano`, then `piano` rejected) | accepted, 1 attempt, no repair |
| energetic-synthwave-128 | fallback after 2 attempts (`synthwave_pulse_kick`, then `drums` rejected) | accepted, 1 attempt, no repair |
| melancholic-ambient-a-minor | fallback after 2 attempts (`ambient_catalog_soft_pad_slow`, then `pad` rejected) | accepted, 1 attempt, no repair |

Timing and usage (all sends of the plan request; finish reason `stop` and response model `qwen/qwen3.8-27b`
on every send in both runs):

| Brief | Run | Sends | Request ms | Prompt tok | Completion tok | Reasoning tok | Payload bytes (first send) |
|---|---|---|---|---|---|---|---|
| calm-piano-d-major | before | 2 | 25567 | 915 | 1668 | 928 | 2266 |
| calm-piano-d-major | after | 1 | 13093 | 682 | 825 | 529 | 4855 |
| energetic-synthwave-128 | before | 2 | 38828 | 1081 | 2787 | 1727 | 2262 |
| energetic-synthwave-128 | after | 1 | 22840 | 694 | 1594 | 1028 | 4902 |
| melancholic-ambient-a-minor | before | 2 | 35065 | 1038 | 2465 | 1453 | 2264 |
| melancholic-ambient-a-minor | after | 1 | 18545 | 690 | 1300 | 814 | 4902 |

The first request is about 2.6 KB larger (catalogue in the prompt and the engine enum in the schema): prompt
tokens per first send went from about 245 to about 690.

Plan and MIDI SHA-256 (LLM arm; the baseline arm is unchanged from the "before" run):

| Brief | Before LLM arm (= baseline, fallback) plan / MIDI | After LLM arm plan / MIDI |
|---|---|---|
| calm-piano-d-major | `5113b54bec9e50ad` / `57eddb63d8993554` | `494e1ec789ff86bd` / `9adaa3d67cc8bed1` |
| energetic-synthwave-128 | `d743c8482a09e49b` / `76e9a1c564ed3c35` | `022962bdaec1db6a` / `116cd7fa86f2a85e` |
| melancholic-ambient-a-minor | `5274b0651a217aa9` / `bcc60afe8c368b7e` | `d9403d523d38ec72` / `98e755b3c18f952a` |

Full hashes are in each run's `evidence.json`.

Accepted plans (engines all from the listed catalogue):

- calm-piano-d-major: genre `piano_solo`, 80 BPM, D major, one track (piano `comp_broken`), 40 bars.
- energetic-synthwave-128: genre `synthwave`, 128 BPM, A minor, 7 tracks (drums `drums_rock`, bass
  `bass_octave`, lead `contour_wave`, pad `pad_voice_led`, arpeggio `arp_up`, guitar `additive_meter_riff`,
  chords `comp_comping`), 64 bars.
- melancholic-ambient-a-minor: genre `ambient`, 66 BPM, A minor, 7 tracks (pad `ambient_texture`, bass
  `drone_fifths`, piano `comp_broken`, lead `pink_noise_melody`, strings `pad_voice_led`, arpeggio
  `arp_updown`, chords `comp_comping`), 44 bars.

## Conformance vs the algorithmic baseline (no quality claim)

| Brief | Arm | Tempo | Key | Bars | Duration s | Tracks | Notes | Prompt adherence | Structure adherence |
|---|---|---|---|---|---|---|---|---|---|
| calm-piano-d-major | llm | 80 | D major | 40 | 120.0 | 1 | 266 | 1.00 | 0.81 |
| calm-piano-d-major | baseline | 128 | D major | 64 | 120.0 | 5 | 2070 | 1.00 | 1.00 |
| energetic-synthwave-128 | llm | 128 | A minor | 64 | 120.0 | 7 | 3773 | 1.00 | 0.95 |
| energetic-synthwave-128 | baseline | 128 | E minor | 104 | 195.0 | 6 | 5572 | 1.00 | 0.94 |
| melancholic-ambient-a-minor | llm | 66 | A minor | 44 | 160.0 | 7 | 1272 | 1.00 | 0.91 |
| melancholic-ambient-a-minor | baseline | 70 | A minor | 88 | 301.7 | 5 | 549 | 1.00 | 0.93 |

Both arms meet every constraint compiled from the briefs (prompt adherence 1.00). Structure adherence (each
arm against its own plan) is lower for the LLM arm on two briefs (0.81 and 0.91) and slightly higher on one
(0.95). These are conformance numbers only; nothing here is a judgement of musical quality.

## Observations

- The repair path was not exercised by the real model in this run (every first reply was accepted); the repair
  hint is covered by the 127.0.0.1 mock and scripted-provider tests only.
- The baseline for "calm piano piece in D major" uses the offline planner's default genre
  (`progressive_trance`, 128 BPM, drums and synth lead) because the brief names no genre keyword; the model
  chose `piano_solo`. This is existing offline-planner behaviour, unchanged here.
- One run per brief; sampling is nondeterministic (temperature 0.7), so another run can differ.
