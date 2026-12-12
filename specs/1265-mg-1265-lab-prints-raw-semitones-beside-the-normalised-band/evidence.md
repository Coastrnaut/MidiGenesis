# Evidence: MG-1265 (slot-1 Release build, 2026-12-12)

- `catalog.lab_raw_semitones` passed: c04 band `0.2000 .. 0.6000 (12 .. 36 semitones)`; -002 is collatz_melody at
  normalised 0.3 with raw 18 (JSON `values`/`raw`); Markdown cells carry raw semitones (e.g. `0.4333 (26 semitones)`
  for the first shortlisted candidate; -002 is not in the Markdown tables, so its pairing is checked in the report data);
  raw and normalised agree as min(1, raw / N) for every valid candidate; the planted raw-free copy is refused; raw units
  appear exactly on the semitone targets of the eight committed reports.
- AC "0.375" corrected to the registry pairing 0.3000 = 18/60 (reversible agent decision, spec Assumptions).

- Converge (2026-12-12): converged; every FR/SC and contract line traced to code and a passing test; tasks.md unchanged.
