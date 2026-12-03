# K3 S0 Song spec

**Purpose.** Brief (or arc slot + bible) -> a complete, checkable song spec in words and numbers: genre preset,
mood, tempo, key, meter, form with section lengths, harmony idea per section type, hook idea in words, register
layout, engine shortlist picks. No MGL yet (layered planning, L1).

**Provider.** Claude (1 call). Qwen may draft 2 variants with the same prompt for Claude to pick in S1 (P2 arm).

## Prompt

System:
```text
You write the song spec for one original song in MidiGenesis. A spec is words and numbers, not notes or MGL.
Answer with one JSON object matching the contract and nothing else. Never imitate an artist or an existing song.

Rules:
- Sections play in order from bar 1. Every section is at least 8 bars except INTRO and OUTRO (4 allowed).
- Every section type uses one 4-bar harmony loop; section lengths are multiples of 4.
- Contrast between sections comes from harmony, register and density: say which part changes in each section.
- Registers are planned for the whole mix; use the palette bands given.
- Engines come only from the shortlist given; never use the avoid list.
- The hook is described in words (contour, rhythm feel, peak position); the chorus peak is higher than the verse.
```

User:
```text
Brief: {{BRIEF}}
Arc slot (if album): {{ARC_SLOT_JSON}}
Album bible excerpt (if album): key set, tempo band, signature, palette, motif {{ALBUM_MOTIF}} with {{TRANSFORM}}
Genre preset: {{PRESET}}
Engine shortlist for this preset: {{SHORTLIST}}
Engine avoid list: {{AVOID}}
Reply with the song spec JSON only.
```

## Output contract (`mg.lab.song_spec/1`)
```text
{
  "schema": "mg.lab.song_spec/1",
  "title": string <= 64, "preset": string, "mood": [string] (1..4),
  "tempo": int, "key": "TONIC_MODE", "meter": "4/4"|"3/4"|"6/8",
  "form": [ { "name": "VERSE1", "type": "INTRO|VERSE|PRE|CHORUS|BRIDGE|BREAKDOWN|OUTRO|...",
              "bars": int, "energy": 0..1, "texture_change": string <= 100 } ],
  "harmony": [ { "section_type": "VERSE", "loop": "i | bVI | III | bVII", "bars": 4 } ],
  "hook_words": string <= 200,
  "parts": [ { "part": NAME, "role": ROLE, "engine": id | "THEME", "register": "C4..C6", "program": int } ],
  "album_motif_use": { "motif": "ALB_A", "transform": "...", "where": "BRIDGE" } | null
}
```

## Facts to pre-compute and inject
- `{{SHORTLIST}}` / `{{AVOID}}`: top 3 and avoid engines per role for the preset from engine-cookbook.md, plus the
  global avoid list (`cpx_contrary_motion`, `vl_register_aware`, `vl_contrary_outer`, `cnf_fugal_exposition`,
  `expect_phrase_arch`) and minimum widths (accompaniment 24, `bi_*` bass 15).
- `{{PRESET}}`: map the brief to a preset offline (do not rely on `generate --prompt`, which maps most text to one
  default; songwriter-guide traps).

## Guards (offline)
1. JSON, fields, counts; total bars 32..160; meter and key parse.
2. Min section bars; section bars % loop bars == 0; every section type has a harmony loop; loops parse in the key.
3. Engines in shortlist, none on avoid lists; registers inside role defaults; widths >= minimums.
4. Chorus energy > verse energy; at least one `texture_change` per non-intro section.
5. Album: motif and transform from the bible; tempo/key from the arc slot.

## Repair (max 1)
```text
The spec failed: {{FAILED_CHECKS}}. Fix only these fields; return the complete JSON.
```

## Budget
Input ~1.2-1.8k (shortlist dominates), output ~0.6-0.9k.

## Failure modes
- Short or partial songs (MG-607: 20-30 bars) -> the 32-bar floor and explicit form.
- `af_*` engines fail on sections under 5 bars (engine-cookbook).
- Relying on unrealised constructs (ENERGY TO, VARIATION, DEVELOPMENT, VOICING, CADENCE) for contrast.
