# Research: Exact section repeat share metric

- **Decision**: compare each section with the one directly before it. **Rationale**: the study reports the share of sections
  that repeat the previous section exactly (about 20% in its corpora). **Alternative**: any earlier section, rejected by
  AC-2 and already covered by `form.repeated_block_coverage`.
- **Decision**: use the declared sections of the song. **Rationale**: the registry has no section detector and other form
  metrics read the same sections. **Limit**: the study finds its sections from the melody, so its number is a reference
  and not a calibrated band; the registry source says so.
- **Decision**: all pitched tracks must match. **Rationale**: "exactly repeating" of a whole arrangement; a melody-only
  match is the study's reading and would hide a new accompaniment. Reversible: the rule sits in one function.
- **Decision**: relation row `relpitch, tick, bar, t_secnote, ord, chan, resp, x_seqsec, vel0`. **Rationale**: transposing
  every note by the same amount, scaling ticks, reordering tracks and changing loudness keep equality of sections.
- **Source**: Dai, Zhang and Dannenberg 2020, arXiv:2010.07518, Sec 4.1-4.2, already registered as C15-R3 in
  `docs/lab/engineering/rounds/round6/style-bands-sources.json`. Re-implemented from the description; no code or music
  copied.
