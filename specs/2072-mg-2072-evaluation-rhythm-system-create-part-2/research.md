# Research: MG-2072 AC-4

- **R1 What exists**: grooves (MG-264, `rhythm.groove`) move all notes of a line by one table per grid step. The rhythm guide
  (MG-635, MG-1063) sets swing and accents of patterns. MG-207 measures the timing. None of them tells the drums apart.
- **R2 Source of the values**: the Groove MIDI data set would give measured values, but using it needs a licence decision of the
  owner. So the table is set by hand and says so. No source is cited for the numbers, because there is none.
- **R3 Same shift in every bar, or a new one per hit?** New random numbers per hit sound like a careless player, and the program's
  own expression check reports such jitter. Decision: one offset per role and place, repeated in every bar.
- **R4 Why a draw by name?** One running sequence of random numbers would give every later drum another shift as soon as one hit is
  added. Drawing by name keeps them independent (US2.3).
- **R5 Why in the compile and not as an engine parameter?** There are many drum engines and authored drum patterns. One step after
  them covers all, and no engine's catalogue output changes.
