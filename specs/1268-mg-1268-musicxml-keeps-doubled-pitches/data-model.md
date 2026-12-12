# Data Model: MusicXML keeps doubled pitches

Voice layer as in MG-1267, with one more rule: inside one length class, the n-th note of a pitch (in pitch, then track
order) belongs to the class's n-th layer. Layer order: length class (longer first), then repeat index. Report: no
`duplicate_pitch` item is produced.
