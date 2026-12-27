# Research: MG-3930

- **Decision**: open `stream.jsonl` when the program has started and write each piece that arrives, without a buffer. At the end, when a
  write failed or the size differs, write the whole file once more.
  **Rationale**: the final bytes are the same as today; a crash leaves what came.
  **Alternatives**: one file for each line (many files); a second thread (the loop already looks every 50 ms).
- **Decision**: the factory reads turns and facts from the output in memory.
  **Rationale**: today they are read back from the file, so a missing file hides the other replies (audit finding 7).
- **Decision**: the lost text goes into `record.json`.
  **Rationale**: it is the next file that is written, and MG-3675 already handles its failure (uncertain attempt, run stops).
  **Alternatives**: another folder such as the user's temporary folder: a paid text would lie where nobody looks for it.
- **Decision**: the run stops through the runner's existing `halt`, so sends under way finish as they do for a usage limit.
- **Existing behaviour checked in the code (2026-12-22)**: `factory run` sends only cells without any attempt, so a held cell is never sent
  again; a failed write of `record.json` stops the run, and the attempt still says `sending`, which a later look reads as uncertain.
