# Data model

- **Part range** `[begin, end)` in ticks: the declared range of a proposal, or the start of the first changed note to the
  end of the last one. Absent when no note differs.
- **Harmony findings**: the MG-1238 findings of kind chords and key, limited to the bars of the range; bars are counted
  from 1, ascending, unique. A kind with no bar left is dropped.

States: refused without warning (no finding), refused with warning (one or two findings). Nothing is stored.
