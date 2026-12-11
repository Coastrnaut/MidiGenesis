# dr-s31 missing and partly-done ideas

Slice: docs/lab/paper/evidence/literature/review-round17-rev02.json (direct read at f91f77541, lines 1-4376). The file is a literature-link audit; every idea below is a product inference from the narrowed literature, not an observed MidiGenesis result.

## Recovery
- R-IDEA-43105 (partly done): a retry_failed action and a fault locator exist, but a failed full-song run cannot be resumed from the located failing stage while reusing finished stages.

## Export
- R-IDEA-43107 (partly done): MusicXML export is schema-valid with key, metre and parts, but every note goes to voice 1 and no key-aware pitch spelling was found.
- R-IDEA-43108 (partly done): a note-level project diff exists; there is no encoding-independent diff of exported scores for round-trip checks.

## Run reports
- R-IDEA-43113 (partly done): the taxonomy has a process family and stored attempts count unreadable records, but no per-run report separates infrastructure failures and unreadable replies from musical faults.

## Copy screening
- R-IDEA-43117 (partly done): the originality screen and album guard catch exact and transposed copies; time-scaled copies and a corpus-relative baseline for the screen score are missing.
