# Data Model: MG-3111

- Steering.perBarLow, perBarHigh: whole numbers; 0..0 = no range; otherwise 1 ≤ low ≤ high ≤ 32.
- JSON `notes_per_bar`: {"low": int, "high": int}, present only with a range.
- SteeringResult.perBar (double, realised note starts per bar), rangeAsked (bool); densityReached = low ≤ perBar ≤ high when asked.
- Report line suffix: "; X.XX notes per bar (asked L-H): met" | "... : not met".
