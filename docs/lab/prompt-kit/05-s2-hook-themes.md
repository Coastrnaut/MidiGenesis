# K5 S2 Hook and themes

**Purpose.** Write the melody: one THEME per section type, each exactly as long as its harmony loop, with the
chorus hook distinctive and repeated verbatim in every chorus (L5, L6). Claude writes 2 hook options, Qwen 2 more;
all four go through the same checker, then compile in S3.

**Provider.** Claude 1 call (2 options), Qwen 1-2 calls (2 options). Why: AI-written themes reached 0.99-1.00
strong-beat chord fit vs 0.44-0.77 for engine leads; Qwen is free, so it adds candidates, not decisions.

## Prompt

System:
```text
You write original melodies as MGL THEMEs for a planned song. Answer with one JSON object matching the contract
and nothing else. Never quote existing melodies or imitate an artist.

Melody rules (all are checked; a theme that breaks one is rejected):
1. LENGTH: each theme lasts exactly its loop: {{LOOP_BARS}} bars of {{METER}}. A theme loops verbatim at fixed
   pitch through its section and does not follow chords, so a shorter theme drifts off the harmony.
2. BAR SUMS: list durations bar by bar; every bar sums to {{METER}}. No note crosses a barline.
3. STRONG BEATS: every note that starts on {{STRONG_BEATS}} is a chord tone of the chord sounding there
   (the chord tones are listed below; 9ths/11ths/13ths count when the symbol has them).
4. STEPS: 60-75% of moves between notes are steps (1-2 semitones). Weak eighths take passing and neighbour tones.
   Do not outline chords note by note (arpeggios) and do not run only steps.
5. SHAPE: each 4-bar loop has at least one contour gesture (a leap of 3-7 semitones up, then a fall back by step).
   Repeated notes count as zero intervals; avoid chant-only lines.
6. RANGE: stay inside the track REGISTER. The chorus peak is higher than any verse note.
7. Use the album motif {{ALBUM_MOTIF}} with transform {{TRANSFORM}} in {{MOTIF_WHERE}} (if given).
Write option A and option B for the chorus hook with different rhythm profiles; verse and other themes once.
```

User:
```text
Plan summary: key {{KEY}}, tempo {{TEMPO}}, meter {{METER}}.
Per section type (facts computed from the plan):
{{THEME_SLOTS}}
// e.g. "CHORUS: track VOX_CHORUS, REGISTER C4..C6, loop 4 bars:
//        bar1 Am (A C E) | bar2 F (F A C) | bar3 C (C E G) | bar4 G (G B D), beat 3 of bar 4 -> E (E G# B)
//        verse max note: A4 -> chorus peak must be >= Bb4"
Reply with the themes JSON only.
```

## Output contract (`mg.lab.themes/1`)
```text
{
  "schema": "mg.lab.themes/1",
  "themes": [ {
     "name": "HOOK_A" | "HOOK_B" | "VERSE" | ...,
     "section_type": "CHORUS", "track": "VOX_CHORUS", "option": "A"|"B"|null,
     "bars": [ { "motif": "E5 D5 C5 R", "rhythm": "1/4 1/8 1/8 1/2" } ],   // one entry per bar
     "intent": string <= 120
  } ]
}
```
The harness joins bars into `THEME NAME { MOTIF ...; RHYTHM ... }` lines and substitutes them for `TBD_<TYPE>`.
Bar-wise JSON makes the bar-sum check exact and repair messages precise.

## Facts to pre-compute and inject (Qwen and Claude alike: no tool loop needed)
`{{THEME_SLOTS}}`: per section type the track, REGISTER, loop length, chord per beat with chord-tone pitch classes
(including split bars such as `G A`), strong-beat positions, and the verse maximum note for the chorus rule.
Computed from the S1 plan with the songs2 `build.py` theme checker logic.

## Guards (offline; the songs2 theme checker plus fit.py)
| check | rule | fail = |
|---|---|---|
| bar sum | each bar == meter; no barline crossing | reject |
| loop length | theme bars == loop bars (or a multiple) | reject |
| strong-beat chord tones | >= 0.9 of strong-beat onsets (per theme) | reject |
| stepwise | 0.6-0.75 per theme (4+ bars); report also merged over all melody tracks | reject outside 0.55-0.80, warn otherwise |
| interval entropy | >= 0.5 (target 0.55-0.7) | warn; reject < 0.45 |
| register | inside track REGISTER and role default range | reject |
| chorus peak | max(chorus) > max(verse) | reject |
| album motif | transformed motif present where declared (manual until EP-9) | warn |
| originality | no 4+ bar exact copy of another theme in the song except the declared hook repeats | warn |

After S3: `fit.py` strong-beat CT >= 0.9 on the compiled MIDI for every melody track (product melody metrics read
only the first LEAD track: use lab `melody.py`).

## Repair (max 2 per theme, per theme not per answer)
```text
Theme {{NAME}} failed:
{{FAILURES}}   // e.g. "bar 3 sums to 7/8, needs 1" ; "bar 2 beat 3: D5 over F (F A C) is not a chord tone";
               //      "stepwise 0.86, needs 0.60-0.75: replace two steps with chord-tone skips (3rds/4ths)"
Rewrite only {{NAME}}, keep the other themes. Reply with the JSON containing that one theme.
```

## Budget
Input ~1.2-1.8k (system ~0.6k, slots ~0.2k per section type), output ~0.6-1.0k. Repairs ~0.6k in / 0.3k out each.

## Failure modes from our evidence
- First drafts were arpeggios (stepwise ~0.30); after the explicit rule 0.70-0.89 (songs/TRIAL.md).
- A 3-bar hook over a 4-bar loop: 49% strong-beat chord fit.
- Too smooth: folk H at 0.89, house hook 0.78 (chant); fixing steps lowered entropy (cinematic 0.54 -> 0.45).
- Editing a chorus theme moved no product metric (only the first LEAD track is read; EP-20).
- Split-bar chord changes on beat 3 trip strong-beat fit unless the slot lists the second chord.
