# Contract: A tempo stated in another beat unit

- Note value: `whole|semibreve`, `half|minim`, `quarter|crotchet`, `eighth|quaver`, `sixteenth|semiquaver`; before it `dotted`; after it `note` or `notes`; a hyphen or
  a space between the words. Or `♩`, `♪`, each with an optional dot.
- `VALUE = N` (2 or 3 digits, decimals allowed, or a range `N-M`), then optionally `bpm`, `beats per minute` or `beats a minute`.
- `VALUE at N bpm`: the unit is needed, the value must be dotted or end in `note`, and `notes` does not count.
- Not a tempo: the number runs into a letter, `/` or `%`, or is followed by bars, beats, measures, notes, steps, seconds or minutes.
- Tempo note: `prompt tempo: 90 BPM (stated "dotted quarter = 60", converted to quarter notes)`.
