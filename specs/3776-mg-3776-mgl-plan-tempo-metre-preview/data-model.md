# Data model: MG-3776

- PlanCardTempoChange: bar (int, 1-based), bpm (double), kind (`reset` | `override` | `unchanged`). One per tempo
  point after the first, in bar order.
- PlanCardMetreConflict: section (name), startBar, bars, track (name), theme (name), themeMeter (numerator,
  denominator), sectionMeter (the meter in force at the section's first bar whose length differs from the theme's
  written bar). Track order, then section order.
Both are computed from the plan document; nothing is stored.
