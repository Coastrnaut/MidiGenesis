# Contract: studio harmony (midigenesis.harmony_report/1)

`studio harmony (--score FILE | --input FILE.mid | --project DIR) [--json]`; exit 0 ok, 2 usage, 3 I/O, 4 parse.
JSON: {"schema":"midigenesis.harmony_report/1","bars":[HarmonyReportBar],"declared_changes":[bar],"played_changes":[bar],
"transitions":[Transition],"agreement":Agreement | null,"note":"descriptive; triads read one per bar from the notes; not
a quality judgement"}. `agreement` is null with "no declared chords" when the song has no chord track.

# Contract: studio adherence chord_fit.groups (additive)
`"groups": {"melody": ChordFitGroup | null, "voicing": ChordFitGroup | null}` beside `tracks`; every other field unchanged.
