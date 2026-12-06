# Data model: MG-709

- **Registry** `midigenesis.r6.multiplicity_registry.v1`: `families` {`Cxx-Rn`: {kind "confirmatory", correction
  "holm", alpha 0.05, members [`Exx.primary`, ...] sorted}; `Exx:exploratory`: {kind "exploratory", correction "bh",
  q 0.05, member_prefix "Exx.secondary."}}; `entries` {Exx: {weight, family|null, moves, methods, fallback,
  support_rule, keys [primary key] or []}}.
- **Freeze record** frozen.json `multiplicity_registry`: {path, sha256, deviations [{date, reason, old, new}]}.
  Valid when sha256 of the regenerated file == sha256 (no deviations) or == last deviation's new.
- **Raw p table** (R6-090 input): {key: p or None}.
- **Adjusted table** (stats.adjust_families output): {family: {kind, correction, rows [{id, p, run, adjusted_p,
  rejected}]}} (Holm rows from stats.holm; BH rows from stats.bh).
