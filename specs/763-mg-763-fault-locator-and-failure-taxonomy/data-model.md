# Data model (MG-763)

- FailureCode: code (stable), family (music|album|process|unclassified), meaning, location kind, repair target.
- FaultLocation: kind (track_bars|section|song|album_track|album_seam|run), track, section, from/to bar (1-based), seam pair.
- TaxonomyFault: code, location, repair target, source (check id or step index), raw code (refusal or check id).
- Fault counts: per run, map code -> count; total = located faults + classified failure steps.
- Answer key (input, MG-681): song, class, track, bar, bar_last, section; refused pairs carry a `fault.no_*` code.
