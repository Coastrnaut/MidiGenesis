# Data Model: MG-2384

- **Figure** (MG-223, unchanged): notes {degree, onset, duration, velocity, locked}, span.
- **Mask**: `std::vector<bool>`, size equal to the figure's note count; true keeps a note. Rules: wrong size ->
  `motif.bad_param`; no true -> `motif.invalid`; false on a locked note -> `motif.locked`.
- **Inversion axis**: int degree in -64..64, otherwise `motif.bad_param`.
- **BuilderAlias**: {alias (plain word), strategy (catalogue id), family: `contour` | `call_response` |
  `phrase_form`}. Rules: every strategy is in `GeneratorRegistry::builtin()`; no two entries share a normalised alias;
  each of the 17 builders has at least one entry.
- **ResolvedBuilder**: {strategy, family}; failure `motif.unknown_builder`.
