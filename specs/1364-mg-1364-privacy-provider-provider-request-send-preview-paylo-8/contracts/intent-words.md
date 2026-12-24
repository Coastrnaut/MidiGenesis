# Contract: tempo and mood words kept by brief redaction (MG-1364 FR-004, SC-003)

The code and the test read only this list. It is the brief reader's own lists, so redaction keeps exactly the words the
product already understands; it is not a metric and adds no registry row. Matching is whole-word and case-blind.

## Tempo words (the brief reader's tempo words)

laid-back, laid back, slowly, slow, largo, adagio, up-tempo, uptempo, upbeat, fast, quick, allegro, presto, mid-tempo,
midtempo, medium tempo, moderate, moderato, andante

## Tempo numbers

A number of 2 or 3 digits directly followed by `bpm` or ` bpm` (case-blind), for example `92bpm` or `120 BPM`.

## Mood words (the brief reader's mood words)

dark, bright, happy, sad, calm, energetic, melancholic, uplifting, tense, dreamy, nostalgic, epic

## Conflicts

A listed personal term that is also one of the words above is still removed (privacy wins), and each such case adds 1 to
the conflict count (`intentConflicts`), which is shown only to the request preview (G019).
