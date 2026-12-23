# Does the argument map say what the results and the papers say? (R92, 2026-12-23)

## Plan (written before any comparison)

Question: for the 20 claims (C01 to C20) and their 80 reasons, do the argument map and its sources agree with the two papers and with the records of the runs as they stand today?

- **Map side:** argument-map.md, the 20 files in argument-nodes/, claim-evidence-matrix.csv, evidence/literature/C01.json to C20.json (text fields), assertionoutline.md and the paper README.
- **Paper side:** manuscript.md and technical-report.md, with rulings 258, 259 and 260.
- **Record:** result.json of each entry in MidiGenesis-out rc1/offline. It decides when map and paper differ. E43 and E63 are left alone.
- **Rule for each row:** *map too strong* (the map claims more than the papers, or hides a limit that the papers state), *map behind* (the map leaves out a result or says "untested" where a run now exists), *paper wrong* (the record speaks against the paper), *the same*.
- A missing entry counts as "too strong" only if its result narrows the reason. Otherwise it counts as "behind".
- **Check of the method:** C04-R3 must come out as "map too strong". Two reasons called "the same" are taken again, with a search for the opposite.
- **Order:** by harm, map stronger than papers first.
- Hand-written files get pairs. For generated files only the source C##.json gets a pair, and the page says what the generated line becomes.
- Every finding says *ran*, *read* or *inferred*.
