# AI songwriting research agenda (research lead, 2026-12-02)

Goal: enable and teach an AI (Claude in-app, Claude Code over MCP/CLI, local Qwen) to use MidiGenesis to write
strong songs as MIDI. This is a working agenda, not a ledger feature; items that become work get MG ids through the
normal Spec Kit flow.

## 1. What I verified today (Release build, main at 3eb22738)

| # | Probe | Result |
|---|-------|--------|
| F1 | `generate --prompt` with "lofi hip hop", "boom bap beat", "upbeat pop song with a catchy chorus" (seed 1) | All three gave the same output: 7 tracks, 6986 notes, 160 bars, 300 s. Only "jazz waltz" changed it (32 bars). Unmatched prompts fall back to a default without saying so. "boom bap" does not match the existing `boom_bap` preset. |
| F2 | `analyze` without `--weights` | Scores every piece with the `progressive_trance` profile, even a lofi piece. `--weights downtempo` prints no composite. |
| F3 | `mgl compile` on `tests/fixtures/mgl/corpus/songs/lofi_rain_study.mgl` | A 20-line MGL plan compiled to a 105-bar, 4-track MIDI file. **MGL is the best surface for an AI to author a song**: short, readable, deterministic, and it separates form, harmony, themes and engines. |
| F4 | MCP server (`midigenesis_mcp`) | About 60 typed tools: generation, harmony, melody, rhythm, arrangement, metrics, evolve, candidates. It works by design without writing anything: no tool creates a project from MGL text and no tool writes a .mid. An agent over MCP alone cannot finish a song; it needs the CLI too. |
| F5 | Preset catalogue (52) | No lofi/hip-hop (other than boom_bap), pop, rock, R&B, reggaeton or trap presets. These are the genres people ask for most. |
| F6 | `arrangement.section_contrast` on the probe | Confidence 0 (unknown) on a 160-bar piece. Song-level form metrics are weakest where songs need them most. |

## 2. Next steps: get results with what exists (no new code)

**E1. Brief → MGL → compile → analyze → revise loop (the core experiment).**
For 10 fixed briefs across genres, the AI writes an MGL plan, runs `mgl compile`, `analyze --weights <genre>`
and the MCP `evaluate_diagnose`/`evaluate_gate`, then revises at most 3 times. Record: gate pass, metric deltas
per iteration, iterations used, tokens/cost, and the final .mid + .mgl. Owner listens and rates (owner only; no
fabricated listening, no participant study).

**E2. Engine cookbook.** For each role × genre, sweep engines (`strategies --role`, `generator_*` tools) at 3 seeds
and rank with `evolve_rank` on genre objectives. Output: a table of 2-3 recommended engines per role per genre that
the AI reads before writing a plan.

**E3. Plan-only vs tool-use** with real Claude and Qwen runs inside the $10 cap (extends MG-375 with song-level
outcomes).

**E4. Section polish with `evolve_search`/`evolve_refine`** on the weakest section `evaluate_diagnose` finds.
Measure whether the targeted metric improves without lowering others.

**E5. A teachable "MidiGenesis songwriter" skill / system prompt**: MGL cheat sheet, the E2 cookbook, the E1 loop,
known pitfalls (register collisions ~27% in the probe; keep the lead out of the keys' register), and 5 worked
examples drawn from `tests/fixtures/mgl/corpus/songs`. Use the same text for in-app role prompts (MG-611) and for
Claude Code.

## 3. Upgrade candidates (ranked by value for AI songwriting)

1. **Prompt understanding (F1):** an alias/synonym table to presets (e.g. "boom bap" → `boom_bap`), a
   `--explain` output that shows the mapping, and an *announced* fallback when nothing matches.
2. **Analysis profile (F2):** pick the profile from the project/preset by default; `--weights` works for every preset.
3. **Genre coverage (F5):** presets and calibrated metric bands for lofi/hip-hop, pop, rock, R&B and trap, with
   cited sources (no copied songs, no artist imitation).
4. **MCP song authoring (F4):** `mgl.compile` from MGL text into a candidate, and `candidate.export` writing a .mid
   to an outbox root only after the user approves. This keeps the propose-only safety model.
5. **Song-level metrics (F6):** chorus/hook recurrence, motif reuse across sections, melody–harmony fit per beat,
   section contrast with real confidence, and an energy-curve match against the plan's ENERGY values.
6. **Owner listening loop:** render (FluidSynth, approved) A/B pairs, capture the owner's ratings, and use them only
   to tune `evolve_rank` weights.
7. **Later:** syllable/prosody-aware melody for lyric briefs; groove templates per genre; MIDI 2.0 / per-note expression.

## 4. Coordination with the Round 4 lead (2026-12-02)

- E1 builds on MG-607's `aisong` command (tests/tools/real_validation.cpp) after it merges; no edits there meanwhile.
- The songwriter skill/prompt (E5) goes to the lead as an MG proposal; no edits to MG-611 role-tool files.
- No Claude requests without a new owner-approved cap (shared limit tracked in
  .autonomy/evidence/real-runs-20261201/spend.jsonl). No Qwen runs while MG-607 uses LM Studio.
- Upgrades 1-4 are sent to the lead as Round 5 MG proposals, not implemented here, to keep the ledger serialized.
- Offline work that needs no provider and touches no in-flight files can proceed now: E2 (engine cookbook) and
  offline MGL authoring trials compiled with the CLI.

## 5. Constraints kept

Offline default and consent rules; no neural music models or training; no copied music or artist imitation; no
fabricated listening; core stays Qt/network-free; release stays on hold.
