# Research

- **R1 Finding**: `bass_root_fifth` writes a root and a fifth per bar and never reads the random stream, so every seed gives the
  same two notes.
- **R2 Decision**: plant the finding by hand (metric, bars, note ids, deviation) instead of waiting for the critic to report one.
- **R3 Decision**: change the bass notes of one bar by hand, so that the first variant differs from the current notes and the next
  equals the first.
- **R4 Finding**: replacing notes is limited to the chosen bars in the transaction itself, so "notes outside the window changed"
  cannot happen through an engine.
- **R5 Finding**: for 9 shared events of 10 the code computes 1 - 0.9 = 0.09999999999999998, which is below 0.1.
