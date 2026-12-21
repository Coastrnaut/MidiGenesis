# Research: MG-3807

1. **Refuse or skip** - Decision: refuse the run (the rule of MG-669 stays). Rationale: a skipped reference would leave a
   "clear" that looks complete. Alternative: skip and list it; rejected.
2. **Version of a reference** - Decision: an optional stated `version`; otherwise `sha256:` of the pitches, starts and
   lengths of its screened lines. Rationale: always there, also for notes given inline, and it changes with the text.
   Alternative: require a version; rejected, it breaks every present list.
3. **Rates** - Decision: published counts per mode, checked by a new measurement in a test. Rationale: the counts belong to
   a detector version, and 260 screens would slow every run. Alternative: measure at run time; rejected.
4. **Two counts** - Decision: `false_hits {count, of}` and `misses {count, of}`; no sum and no percentage alone.
   Rationale: the share of copies in the planted set is arbitrary, so a joint rate would mean nothing.
5. **Kinds of pairs** - Decision: 8 kinds of copies and 5 kinds without, 20 of each, from a fixed whole-number sequence.
   Rationale: kinds that a mode cannot see (other rhythm, two tracks, added notes) must count as misses. Limit: these are
   made-up lines; real music shares far more common figures, so the counts say nothing about real songs.
