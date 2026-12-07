# Data model (MG-918)

- **PlanSection**: name, type (TYPE or the name), bars (integer), start (0-based bar), energy (ENERGY or 0.5).
- **Ablation**: kind (full|flat|looped|no-theme|no-register), ablated (bool; full always true), sections_before,
  sections_after, text ("\n".join(statements) + "\n").
- **PlanEdit**: param (density|energy|tension|velocity|swing), value (0..1; velocity 0..2), energy (optional 0..1),
  section (optional name), probe (bool).
- **PlanSetResult**: text (LF lines, final LF), changed [{line (1-based), before, after}], probe_track
  (E03_SWING|E03_DRUMS|null).
