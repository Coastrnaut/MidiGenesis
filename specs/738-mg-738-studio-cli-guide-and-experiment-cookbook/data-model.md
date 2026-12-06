# Data model: MG-738

- **Guide index row**: command (`studio <words>`), purpose (one line), catalog link. Unique per command.
- **Error-code row**: code (exact or `prefix.*`), exit (0-10). Equal set to `studioErrorCodes()`.
- **Recipe**: family (one of ablation, calibration, persistence, edit-contracts, provider-fault-grid, album), files
  (name, content), lines (args, expected exit, value checks `path=value`).
- **Transcript line**: recipe, line number, exit, error code, checks result.
