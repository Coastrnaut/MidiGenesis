# K2 Track list and arc

**Purpose.** Turn the approved bible into an ordered track list with one arc slot per track (energy, brightness,
tempo, key, form length, which album motif and transform it reuses). The arc template is explicit (L10); key flow
is a soft tie-break only (L11).

**Provider.** Claude drafts (1 call). Offline code checks the arc and, on failure, proposes a re-order before any
repair call. Qwen is not used: one call, and the arc must honour the whole bible at once.

## Prompt

System:
```text
You sequence an original album for MidiGenesis from its approved album bible. Answer with one JSON object that
matches the contract and nothing else. Do not name artists or existing songs.

Arc template (follow it):
- Track 1 has the highest energy and brightness of the first half.
- Energy alternates up and down between neighbouring tracks (no three rising or three falling in a row).
- Tempo peaks in the middle third of the album.
- The last track is calmer than the album mean but not the lowest energy of all.
- Neighbouring tracks never share all three of key, tempo (within 4 BPM) and form template.
- Key flow between neighbours is a tie-break only; do not order by similarity.
Every track reuses at least one album motif with one allowed transform.
```

User:
```text
Album bible (approved): {{BIBLE_JSON}}
Form templates you may use: {{FORM_TEMPLATES}}   // e.g. "pop_vcvcbc: I4 V8 P4 C8 V8 P4 C8 B8 C8 O4"
Reply with the track list JSON only.
```

## Output contract (`mg.lab.track_list/1`)
```text
{
  "schema": "mg.lab.track_list/1",
  "tracks": [ {
     "slot": 1..N, "working_title": string <= 48,
     "energy": 0..1, "brightness": 0..1, "tempo": int (inside tempo_band),
     "key": one of key_set, "meter": "4/4"|"3/4"|"6/8",
     "form_template": name, "length_bars": 32..160,
     "album_motif": "ALB_A", "transform": "TRANSPOSE 5" | "INVERT" | ...,
     "role_in_arc": string <= 120
  } ] (N)
}
```

## Facts to pre-compute and inject
- `{{FORM_TEMPLATES}}`: 4-6 templates with section lengths that are multiples of 4 and >= 8 bars except
  intro/outro (songwriter-guide). Derived offline from `arrangement_templates`; no tool loop.

## Guards (offline)
1. JSON and counts; tempo in band; key in key set; motif names exist.
2. Arc checks, computed from the declared numbers: alternation (no 3-run), tempo argmax in the middle third,
   opener energy >= 75th percentile of the first half, closer energy < mean and > min, neighbour triple rule.
3. Every bible motif used at least once across the album.
4. Later (after S3): the same arc checks recomputed from measured per-track density/tempo (EP-9); the declared
   arc is only a plan.

## Repair
First try an offline re-order that satisfies the arc (swap neighbours, keep content). Only if no order works:
```text
The track list breaks these arc rules: {{FAILED_ARC_RULES}} (values: {{ARC_TABLE}}).
Change energy, tempo or slot only for the tracks named. Return the complete JSON again.
```

## Budget
Input ~1.6k (bible + templates), output ~0.8-1.2k for 4-10 tracks.

## Failure modes
- LLMs tend to order by similarity or monotone build; the alternation rule targets that (L10, L11; no MidiGenesis
  evidence yet).
- Declared energy is not realised energy: ENERGY values reach only engines with an energy parameter, and
  `ENERGY a TO b` is not realised (songs/TRIAL.md finding 6). Recheck after compile.
