# K4 S1 MGL plan

**Purpose.** Spec -> one complete MGL 1 plan: KEY, TEMPO, METER, SECTIONs (TYPE, ENERGY), one HARMONY loop per
section type, TRACKs with ENGINE, ROLE, REGISTER, PROGRAM, SECTIONS and `IN <SECTION> {...}` overrides. Melody
tracks are left as placeholders (`THEME TBD_<type>`) for S2, or given a shortlist lead engine for the E arm.

**Provider.** Claude (1 call + max 1 repair). Qwen drafts 2 variants from the same spec for P2 (Claude vs Qwen
planning). Qwen note: its LM Studio context is 8,192 tokens (comparative_benchmark measured ~5.7k input with the
engine list), so Qwen gets the model reference without examples it does not need and never the full catalog.

## Prompt

System:
```text
You turn an approved song spec into one MGL 1 plan for MidiGenesis. Reply with the plan only, as plain text
starting with the line `MGL 1`, no prose, no code fences. Write original music; never imitate an artist or song.

Plan rules (all are checked):
1. Follow the spec exactly: same key, tempo, meter, section names, order, types and lengths.
2. One HARMONY per section type, 4 bars, used by its sections (SECTION X n BARS { TYPE ...; ENERGY e; HARMONY h }).
3. Every TRACK has ROLE and REGISTER. Use the spec's engines and registers; never an engine on the avoid list.
4. Melody tracks: one TRACK per section type, `THEME TBD_<TYPE>` and `SECTIONS` naming where it plays
   (a track cannot switch THEME per section).
5. Contrast: use `IN <SECTION> { ENGINE ...; DENSITY ...; MUTE }` as listed in the spec's texture changes.
   Mute drums in the intro.
6. Do not use FOLLOW, VARIATION, DEVELOPMENT, VOICING or ENERGY ... TO: they are recorded but not realised.
7. No URLs, paths, code or copied music.

{{MODEL_REFERENCE}}
```

User:
```text
Song spec (approved): {{SPEC_JSON}}
Engine limits: {{ENGINE_LIMITS}}
Reply with the MGL plan only.
```

## Output contract
MGL 1 text (`urn:midigenesis:mgl:1`), statement order per the model reference. Extracted by the product's
`extractMgl` rules (first fenced block starting `MGL`, else from the first `MGL ` line). Max 64 KiB.

## Facts to pre-compute and inject
- `{{MODEL_REFERENCE}}`: `mgl::modelReference()` (as the product does). For Qwen, drop the `exact_notes` and
  `meter_and_tempo` examples unless the spec needs them.
- `{{ENGINE_LIMITS}}`: for each engine in the spec: min register width, min section bars, energy parameter yes/no
  (from the cookbook and the songs2 compile errors).

## Guards (offline, in order)
1. `midigenesis mgl validate` (errors -> repair).
2. Spec conformance diff: key, tempo, meter, section list, types, lengths, engines, registers (exact match).
3. Loop rule: every HARMONY is 4 bars and divides the lengths of the sections using it.
4. Avoid list; unrealised constructs absent; every TRACK has ROLE + REGISTER.
5. Register floor/width: inside role default ranges (gate uses them whatever REGISTER says); width minimums.
6. Pairwise register overlap table (warn > 50% overlap between two accompaniment parts; lab `collide.py` logic).
7. After S3 compile: `analyze` hard gate pass on seeds 1-3, register collisions <= 0.2.

## Repair (max 1; product currently sends codes only)
```text
Your plan was rejected. Each line gives the check, where, what was found and what is required:
{{FAILED_CHECKS_WITH_MESSAGES}}      // e.g. "mgl.compile.engine_failed | TRACK KEYS, INTRO | register 19 semitones | >= 24"
Fix exactly these problems and change nothing else. Reply with the complete corrected MGL plan only.
```

## Budget
Claude: input ~3.0-3.8k (system ~2.6k incl. reference, spec ~0.7k), output ~1.2-2.2k (40-70 lines). Repair ~+5k in,
~2k out. Qwen: same input, must stay under ~6k input to leave 2k for the answer.

## Failure modes from our evidence
- 6 of 8 songs2 plans failed to compile at rev 0: accompaniment registers under 24 semitones.
- Silent gate failure: bass D1/Eb1 below the role's E1 floor (songs2 error 3).
- Lead engine without REGISTER sprawls MIDI 36-96 (songs/TRIAL.md).
- Two accompaniment parts sharing a band cause most collisions (pad vs stabs; 0.39 -> 0.03 when the pad moved above
  the lead).
- MG-607 plans were 20-30 bars; the spec now fixes length before planning.
