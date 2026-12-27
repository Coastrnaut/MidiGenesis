# Contract: how request words are read

## Matching (reading 2)

- Compared in lower case. A letter, a digit and every byte above 0x7F belong to a word; everything else ends it.
- Instrument words: piano, keys, strings, arpeggio, arp, bass, drum, percussion, pad, lead, guitar, brass, trumpet, horn, flute, woodwind,
  chords; each also with "s"; plus the joined forms of FR-002.
- Mood words, "experimental", "adventurous", "wild", "conservative", "traditional", "very complex", "complex", "simple": exact word.

## Brief file

`{"schema": "mg.composer.brief/1", "prompt": "jazz in C sharp minor", "instruments": [], "constraints": [], "reading": 2}`

`reading` must be a whole number this version knows: otherwise `composer.brief.reading`, nothing is made.

## compose --brief

- A typed text uses the newest reading.
- A file without `reading` whose readings differ prints one line and has the JSON field `reading_note`:

`note: this brief file has no "reading" field, so words inside other words count, as when it was stored: "arp" in "sharp"; add "reading": 2 to read whole words`
