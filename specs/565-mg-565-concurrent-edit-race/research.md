# Research: MG-565 Concurrent edit race

Sources: S922 (Musuvathi et al., OSDI 2008), S923 (Burckhardt et al., 2010). Notes in
docs/round3/research/mg-565-concurrent-edit-race.md.

## R1 Systematic interleavings first
- Decision: enumerate every ordering of the two actors' steps (21) on the writer queue, each on a fresh file.
- Rationale (S922): controlling the schedule and enumerating interleavings finds and reproduces ordering bugs that stress
  misses; with one writer, the commit order is exactly the job order, so enumeration is exhaustive for these steps.

## R2 Seeded random runs as a complement
- Decision: 40 runs with two real threads and seeded random delays; seeds printed.
- Rationale (S923): randomized scheduling finds shallow-depth ordering bugs with a quantifiable probability; seeds make
  failures reproducible. The bound does not transfer exactly (delays, not priorities); stated as a limit.

## R3 Oracle independent of the code under test
- Decision: walk the stored history with a fresh read-only connection; compare each version with its parent by note.
