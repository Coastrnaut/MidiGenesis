# Data model: MG-1966

## SongFlag `song.silent_span` (existing struct `mgl::SongFlag`)
- code `song.silent_span`, countsApart false, message "bars A-B: no note starts on any track", bar A, section and track empty.
- At most 32 per song; when more, the last message adds "; N such places in all".

## BriefValues (new, include/midigenesis/mgl/semantic.h)
- genre: optional text (MG-1959), key: optional KeySpec, tempo: optional BPM, metre: optional numerator/denominator.
- Comparison: tempo within 0.5 BPM; metre exact on the first METER; key by tonic pitch class and mode family.

## PlanDivergence field `key` (existing struct, new value `kDivergenceKey = "key"`)
- brief: "D minor", plan: "C major". Adopted only by the person's choice; decision recorded like tempo and meter.

## PhraseEnd (new, include/midigenesis/mgl/phrase_ends.h)
- section, bar (from 1), beat (from 1, may be fractional as text), track, phrase (empty for a section end),
  longNote {value, reason}, arrival {value, reason}. Ordered by tick, then track.
