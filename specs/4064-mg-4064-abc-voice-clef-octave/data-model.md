# Data model: MG-4064

| Item | Field | Rule |
|---|---|---|
| Octave word | a word of a `V:` line after the voice id | ends in `+8` or `-8` (with or without `clef=`): refused at the `V:` line |
| NoteTable | meterPlace, tempoPlace, keyPlace (SourcePlace) | ABC: the place of the `M:`, `Q:`, `K:` field in the header; note list: labels "/meter", "/tempo", "/key"; empty when the field is absent |
| Header refusal | a plan diagnostic whose path starts "/meters", "/tempos" or "/key" | gets the matching place in front of its message |
| Input size | file size in bytes | above 1048576: refused before the read |
