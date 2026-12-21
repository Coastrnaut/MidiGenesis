# Data model: MG-2211

- **View place**: active track id (0 = none), zoom numerator and denominator, row height, first visible time, first
  visible pitch position. Two places are equal when all fields are equal.
- **View history**: places (at most 50), current position. Operations: `visit` (same as current: nothing; else drop
  later places, add, drop the oldest above 50), `back(shown)` (shown differs from current: current; else the previous),
  `forward`, `settle` (replace the current place by what the screen really shows), `clear`.
