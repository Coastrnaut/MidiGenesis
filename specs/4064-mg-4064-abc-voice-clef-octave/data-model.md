# Data model: MG-4064

| Item | Field | Rule |
|---|---|---|
| Octave word | a word of a `V:` line after the voice id | ends in `+8` or `-8` (with or without `clef=`): refused at the `V:` line |
| NoteTable | meterPlace, tempoPlace, keyPlace, ppqPlace (SourcePlace) | ABC: the place of the `M:`, `Q:`, `K:` field in the header (ppqPlace empty, the ppq is fixed); note list: labels "/meter", "/tempo", "/key", "/ppq"; empty when the field is absent |
| Header refusal | a plan diagnostic whose path starts "/meters", "/tempos", "/key" or "/ppq" | gets the matching place in front of its message |
| Input size | file size in bytes | above 1048576: refused before the read |
