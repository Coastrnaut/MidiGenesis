# Strategy: a full song and an album with MidiGenesis, Claude and Qwen

Research lead, 2026-12-02. A strategy for the owner and engineering, not an implementation. Special terms are explained in the [list at the end](#short-forms-and-terms). It builds on:
- [pipeline-map.md](pipeline-map.md): what exists today.
- [literature-llm-composition.md](literature-llm-composition.md) (cited as L1..L15, its numbered implications).
- The lab trials: [engine-cookbook.md](engine-cookbook.md), [song trial 1](songwriter-guide.md#merged-from-docslabsongstrialmd-rp-223-wave-1-2026-12-10), songs2/, params/,
  mcp-trial.md.
- The owner's first blind ratings.

What engineering would need to build is in [engineering-plan.md](engineering-plan.md). Stage prompts, output
contracts and the P1/P2 test protocol are in [prompt-kit/](songwriter-guide.md#merged-from-docslabprompt-kitreadmemd-rp-223-wave-1-2026-12-10).

## 1. Principles

1. **LLMs (large language models) decide, engines and the compiler write notes, tools measure.** Engines are the program's note writers. The compiler turns a plan into notes.
   - The LLM plans in layers: form, then section attributes, then harmony, then hook (the catchy main phrase), then engine choices (L1).
   - Every critique quotes tool output: metrics, fit (melody notes against the chords), collisions (parts too close in pitch), and the diagnosis of parts of the song (L2).
   - Revision starts only after a failed check and is limited to 3 rounds (L3).
   - Critique is delivered as changes to the plan in MGL (the program's text language for songs), not prose (L4).
2. **The hook is written by the model, not left to an engine.**
   - The AI-written themes reached 0.99-1.00 strong-beat chord fit, against 0.44-0.77 for engine melodies.
   - The owner's preferred engine leads were the motif-rich ones (pairs 02, 03).
   - A hook must be as long as its harmony loop, repeat exactly in every chorus and be distinctive (L5, L6).
3. **Metrics are alarms, not goals.**
   - Use the hard gate (checks a song must pass), register collisions, melody-chord fit, and degeneracy bands, which catch dull melodies (stepwise 0.6-0.75,
     interval entropy at least 0.5).
   - Never optimize a single metric. The metrics agreed with the owner's ears in only 1 of 3 clear-cut pairs (L15).
4. **The owner is the only listener.** Use blind A/B pairs in balanced order, with the key kept apart. Count the choices with a Bradley-Terry
   tally (L14), a method that turns pair choices into a ranking. An LLM judge compares each pair in both orders, and disagreement counts as a tie (L13).
5. **No silent spending.**
   - Every Claude call goes through the existing steps for consent, budget reservation and pause.
   - Qwen does the high-volume work.
   - Nothing runs against a provider (a model service) until the owner sets a new cap (spending limit); the shared cap has about 9.5 USD left.

## 2. Who does what

| Work | Claude (Opus, API) | Qwen 27B (LM Studio, local) | Offline (engines, compiler, metrics) |
|---|---|---|---|
| Album concept and album bible | yes: one call that shapes much of the result | second opinion | |
| Song spec and MGL plan (form, harmony, registers, engines) | yes, with 1 repair turn | drafts variants for Claude to pick from | validate, `mgl inspect` |
| Hook and themes (MOTIF/RHYTHM) | yes: writes 2 hooks | proposes 2 more | fit check, length check |
| Accompaniment (bass, drums, keys, pads) | no | picks engines from the cookbook shortlist | engines generate |
| Variants and seeds | no | no | compile 3 seeds, `evolve_search` |
| First-pass critique | no | yes: tool-grounded | metrics, diagnose |
| Final critique and revision | yes: once per song, as an MGL diff | no | apply as a candidate, gate |
| A/B judging between top 2 | tie-break only | yes, both orders | |
| Listening | | | owner: blind A/B |

Why Qwen gets the volume:
- It is free and local.
- In MG-607 it made 0 tool calls, so it should get tool facts computed beforehand in the prompt rather than tool loops.

Why Claude gets the steps that shape most of the result: in MG-607 it used tools well (about 34 calls, 0.53 USD for 23 requests).

## 3. One full song (stages S0-S8)

| Stage | Who | Output | Guard to pass | Claude calls |
|---|---|---|---|---|
| S0 Brief → song spec | Claude | genre, mood, tempo band, key, form template, length, hook idea in words | spec complete | 1 |
| S1 Spec → MGL plan | Claude, plus Qwen variants | KEY, TEMPO, SECTIONs (each at least 8 bars except intro/outro), 4-bar harmony loops, whole-mix register layout, engines from the cookbook | `mgl validate`; no avoid-list engines; loop lengths divide section lengths | 1-2 |
| S2 Hook and themes | Claude writes 2, Qwen writes 2 | THEME per section type, as long as its loop | bars sum to the meter; strong-beat chord tones at least 0.9; stepwise 0.6-0.75; chorus peak above the verse | 1 |
| S3 Compile | offline | 3 seeds × hook options | gate pass; collisions at most 0.2 | 0 |
| S4 Measure | offline | metrics, fit, diagnose slices | degeneracy bands | 0 |
| S5 Critique | Qwen first, Claude final | MGL diff with reasons that quote tool facts | the diff validates and applies as a candidate | 1 |
| S6 Revise | loop S3-S5 | at most 3 rounds, keep the best | stop when no check improves | 0-2 |
| S7 Select | Qwen judge (both orders) → owner | top 2 rendered for blind A/B | owner picks | 0 |
| S8 Export | offline | .mid, .mgl, .mgproj, WAV, provenance | | 0 |

**Song budget (estimate):**
- Claude: 4-7 calls at about 0.02-0.03 USD each (MG-607 average) gives about **0.10-0.25 USD per song**.
- Qwen: 10-20 calls.
- Offline: about 20 compiles.
- These are estimates to confirm in a pilot (P1 below).

## 4. An album (8-12 tracks)

### 4.1 Album bible (Claude, 1 call; owner approves)
- Concept and title.
- A tempo band (for example 84-124, in beats per minute) and a key set of 3-5 related keys.
- A harmonic signature: a cadence or progression shape, for example bVI-bVII-I.
- An instrument palette (GM programs, the numbered sounds of the General MIDI standard) and register layout (which part plays how high).
- **2-3 album motifs** (short melody ideas), written as THEMEs. Each track reuses at least one of them, transformed (transposed,
  inverted, augmented, that is moved, turned upside down or stretched) (L12).
- No artist imitation and no copied songs.

### 4.2 Track list and arc (Claude drafts, offline checks)
Use an explicit arc template, a planned course of energy over the album (L10):
- The opener has the most energy and brightness.
- Energy alternates up and down between neighbouring tracks.
- Tempo peaks mid-album.
- The closer is near the album average in brightness and loudness, and calmer than the opener (a weak tendency, a
  default only).

Key flow (how the keys follow each other) is only a soft tie-break (L11). Each track gets a spec (S0) derived from the bible plus its place in the arc.

### 4.3 Per-track production
- Run S1-S8 for each track.
- Tracks run in parallel. Qwen work runs one job at a time on the single LM Studio instance; offline work runs 4 at a time.

### 4.4 Album checks
- The energy, tempo and density curve across tracks matches the arc template.
- Album motifs recur across tracks (this needs a cross-track motif metric: engineering item).
- No two neighbouring tracks share key and tempo and form.
- The owner judges the ordered against a shuffled sequence blind, and rates "same album or not" on blind pairs.

### 4.5 Album budget (estimate)
- About 10 × 0.25 USD for the tracks, plus about 0.5 USD for the album level: **about 3 USD for 10 tracks**.
- This needs a new owner cap.
- Run a 4-track EP first.

## 5. Pilots, in order (research, no product changes)

| Pilot | What | Needs |
|---|---|---|
| P0 (now) | Claude Code (this research session) runs S0-S8 by hand with the CLI for a 4-track EP from one album bible. This tests the method, the guards and the arc before any engineering. | nothing (offline CLI; Claude Code acts as the planner) |
| P1 | The same EP with in-app Claude for S0-S2 and S5, and Qwen for its stages, using the existing `aisong`/composer flow wherever it fits. Measures cost, failures and plan quality. | owner cap for Claude; LM Studio free of MG-607 |
| P2 | Plan-first against one-shot MGL, AI hook against engine hook, Claude against Qwen planning, on 6 fixed briefs (L1, L5, L13). | as P1 |
| P3 | A full 10-track album with the album checks and the owner's blind ordered-vs-shuffled test. | P0-P2 lessons; engineering items EP-1..EP-6 |

## 6. Risks and how the strategy handles them
- **Metric gaming** (a high score without a good song): use bands and alarms, never single objectives; the owner decides.
- **Short or partial songs** (MG-607 gave 20-30 bars): until EP-1 lands, the CLI/MGL path writes full-length plans
  directly.
- **LLM critique that never becomes notes:** only changes in MGL (diffs) are accepted.
- **Position bias** (a judge prefers the first or the second song because of its place): both-order judging; A/B order randomized.
- **Spend:** the budget is reserved before every call; Qwen does the volume; a pilot comes before the album.

## 7. Corrections from pilot P0 (applied 2026-12-02, see [ep-pilot/REPORT.md](ep-pilot/REPORT.md))

P0 produced the 4-track EP "Lantern Hours" offline. All guards and album checks pass after at most 3 revision
rounds; nobody has listened yet. It changes the method as follows.

1. **Stages:**
   - **S1 and S2 become one stage, "plan with hook".** The chords under the motifs fix the loops, so the harmony and
     the hook are written together. Qwen's alternative hooks come afterwards, against the fixed loop.
   - **New S1.5: an offline lint (a check of the plan text) before any compile.** It checks:
     - role gate ranges (the pitches each role may use): BASS from E1, ARPEGGIO up to C7, LEAD and PAD 36..96, set by role in that pilot. Since MG-618 the range comes from PROGRAM when it is a listed instrument of the role, else from the role;
     - engine register minimums: `gv_*` need 24 semitones, accompaniment engines more than an octave, `bi_*` 15;
     - one sustained harmony part per register band per section;
     - theme length equals the loop, bar sums, and no bar-line crossings;
     - THEME strong beats against the plan's chords.

     Half of P0's failures were of these kinds, which a fixed rule can find.
2. **Guards and variants:**
   - **Melody guards are measured over all lead tracks merged.** At the time of the pilot `analyze` read only the first LEAD track (EP-20); since MG-617 it merges them.
   - The stepwise ceiling of 0.75 is a soft alarm.
   - **S3 variants are spent on hook and engine options, not seeds.** Once hooks are written, the guards give the
     same values on every seed.
3. **Album bible additions:**
   - each motif's chords;
   - a table of allowed changes per key (TRANSPOSE amounts, in-key INVERT axes, new chords after AUGMENT);
   - one meter per album;
   - role ranges and engine minimums in the register layout.
4. **Energy and arc:**
   - **Energy is defined** as the plan's ENERGY weighted by bars, plus notes per second and mean velocity (loudness value), with a margin.
   - The tempo peak goes in slot 3 for 4 tracks and slots 4-7 for 10 tracks.
   - The opener states the album motifs untransformed.
5. **Cross-track motif metric:** the first version is P0's search for equal sequences of melody steps. It ignores
   transposition and rhythm. It is meant for EP-9.
6. **Budget update:**
   - About 1 LLM-driven revision round per track once the lint exists.
   - EP in P1: Claude 14-19 calls, about **0.5-1.0 USD**; Qwen 24-36 calls.
   - The prompt-kit test protocol proposes caps of 1.50 USD for P1 and 1.00 USD for P2. Both need the owner's
     approval.

## Short forms and terms

This list was added on 2026-12-22.

| Term | Meaning |
|---|---|
| L and a number | a numbered conclusion for our work in [literature-llm-composition.md](literature-llm-composition.md) |
| S and a number | a stage of making a song, listed in section 3 |
| P and a number | a pilot study, listed in section 5 |
| EP and a number | an engineering item proposed in [engineering-plan.md](engineering-plan.md); EP alone is a short album |
| MG and a number | an engineering feature of this project |
| album bible | the page that fixes the concept, keys, sounds and motifs of an album |
| diff | a list of changed lines, not the whole text again |
| pairs 02, 03 | numbered song pairs from the owner's first blind ratings |
| stepwise | the share of melody moves of one or two semitones |
| interval entropy | how varied the sizes of the melody moves are |
| seed | the start number for the random choices; the same plan and seed give the same notes |
| one-shot | the whole song asked for in one request, without a plan first |
| LM Studio | a program that runs a language model on the own computer |
