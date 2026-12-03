# Research notes: MG-406 Shell integration

Sources: S768, S769 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S768 Qt 6 QSettings (storage, key syntax, fallbacks) | One per-user store per application; slash-separated keys grouped by prefix; a missing key returns the caller's default; writes go to the user's application location | Both shells reading the same keys cannot drift, and keys from older builds never break startup | Copying classic settings into a Studio 2.0 group at first start | `core.shell_integration` (preference table), `test_shell_parity` (carry-over both ways) |
| S769 Qt 6 QMainWindow (saveState, restoreState) | A saved window state names docks and tool bars by object name and carries a version; a version mismatch leaves the window unchanged | Separate arrangement keys per panel set make switching shells harmless in both directions | One shared key | `test_shell_parity` (arrangement per shell) |

Design notes (project decisions):

- The gate compares the two live windows (menu-bar walk, key sequences, docks) rather than a hand-kept list, and the
  recorded default (`kStudio2IsDefault`) must agree with it.
- The default changes only at application startup; windows built in code stay classic (autocreator.md section 7:
  the classic studio stays available behind the flag).

## Limits

- Automated reachability only; no usability claim. Real provider and monitor runs are owner-pending elsewhere.
