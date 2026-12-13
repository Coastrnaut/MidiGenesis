# Research: Hear two versions at the same loudness

## R1 Gain computation

- Decision: gain of the louder side = quieter loudness - louder loudness, in dB; measure again; add the remaining difference; at
  most three rounds; stop when the difference is at most 0.05 LU; refuse above 0.5 LU.
- Rationale: a gain moves integrated loudness one to one except for the absolute gate at -70 LUFS and rounding to 16 bits. Both are
  small, so one pass is normally enough; the repeat covers quiet material.

## R2 Which samples are measured

- Decision: the 16-bit values that the writer produces, read as value / 32768, the rule the measurement defines for decoded files.
- Rationale: anyone who measures the files gets the shown values.

## R3 Command shape

- Decision: extend `render`: the positional file is side A, `--ab` names side B, `--out-b` its output, `--match-loudness` turns
  matching on.
- Alternatives: a new command. Rejected: the musician already uses `render`, and the second side needs the same inputs.
- `studio listen` is not extended: it packs blind listening sets and has its own rules.

## R4 A case that average level gets wrong

- Decision: side A holds a short loud passage and then long near-silence; side B holds steady sound. The gates of BS.1770-5 ignore
  the near-silence; an average over all samples does not. The two methods then differ by more than 2 dB.
