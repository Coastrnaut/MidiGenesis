# Research: MG-3549

- **R1, why the fourth lowest note?** Simplest rule that ignores strays and needs no settings. Percentages fail for a riff song with a long quiet part; "in two bars" fails for a fill that repeats.
- **R2, why programs and not names?** The range rule (MG-3538) knows role and program. Names give a program first (MG-3552), so one place recognises names.
- **R3, why B0 for the sub and not lower?** B0 is about 31 Hz; below it hardly any speaker plays. The owner's sub lane ends there. A wider range would let functions that search for the lowest
  possible note write inaudible ones.
- **R4, places left alone**: `midi::smfToComposition` itself, because comparisons and recorded measurements call it.
