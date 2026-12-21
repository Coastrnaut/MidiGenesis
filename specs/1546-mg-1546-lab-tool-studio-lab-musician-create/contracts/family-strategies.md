# Contract: family strategies

Common: h = half a beat; version 1; category `technique`; no parameters; one role; notes of the key inside the span and
register. Chord tones are the scale notes of the register whose pitch class is in the chord sounding at that time, else in the
key's triad. Errors: `idiom.infeasible`, `idiom.budget`.

| Id | Rhythm | Pitch | Velocity |
|---|---|---|---|
| `ii_brass_chorale` | one block per bar and per chord change on a beat; the last block ends h before the bar line | three neighbouring chord tones; the top is one of the two nearest to the last top | top 84, others 76 |
| `ii_brass_section_hits` | two-bar cell; 1 to beats-1 attacks per bar, one always off the beat; each lasts 3/4 h | as the chorale | off the beat 108, on it 100 |
| `ii_strummed_guitar` | down stroke on every beat, up strokes on h by a two-bar cell with at least one per bar; strings 1/48 beat apart; a stroke rings until the next | down: whole shape, low to high; up: at most the three highest, high to low | down 92 on beat 1, 84 else; up 70 |
| `ii_picked_guitar` | one note every h, ringing one beat at most and never into another shape | on the beat the two lowest notes in turn; off it the others in a seeded order | 84 / 74 |
| `ii_wind_runs` | per bar: held note until 1.5 beats before the bar line, rest of h or more, up to four quarter-beat notes; the last bar holds until h before its end | held: chord tone within a fifth of the last one if there is one; run: neighbouring scale notes ending next to the next held note | 88 / 72 |
| `ii_wind_thirds` | one beat per note, some held longer; every second bar and the last end h early | upper starts each bar on the nearest chord tone and moves by one scale note; lower is the nearest scale note 3 to 9 semitones below | 82 / 76 |

`familyProfileGaps(profile, registry)` gives one text per fault: fewer than two strategies; not in the catalog; disabled; "serves
role X too" or "does not serve role X" (a generic strategy). Empty means the profile is in order.

`pickedOnlyByName(id)`: true for the six ids above. The form role's own choice of a contrast strategy and `--engine-family contrast` skip
them; naming them works everywhere.

`generate --strategy ROLE=own`: first strategy of the profile. Other roles: exit 5,
`role 'bass' has no strategies of its own family; 'own' works for brass, guitar and winds`.
