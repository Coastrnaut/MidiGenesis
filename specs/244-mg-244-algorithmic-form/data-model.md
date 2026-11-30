# Data model: MG-244

- **Grid**: h = beat / 2; N per bar; K = bars >= 5; bars x N <= 8192; P ranks >= 8; b0 = max(0, (P - 8) / 2).
- **Event / Line**: {slot, len, rank}; a line covers slots 0..N-1 legato.
- **Seeded lines**: theme / episode lengths 1-3, secondary theme and grounds 2-4, never leaving a remainder below the minimum; ranks in a 4-rank band (theme b0.., contrast b0+4.., passacaglia ground 0..2); passacaglia upper ranks 4..P-1.
- **Transformations**: transpose(+k); invert(r -> 2 b0 + 3 - r); retrograde; ornament (len >= 2 -> (1, r+1), (len-1, r)); firstHalfTwice (cut at N/2, repeated at +N/2); divide(level) (min(len, level+1) parts, ranks r, r+1, ...).
- **Plans (K = 8)**: rondo ABACABAA; variation T123412T; arch ABCDDCBA; sonata PSDDDDPt; passacaglia abcdefga (upper-voice counts, last returns to a); ground bass 01233330 (division levels).
- **Velocities**: first note of a bar / others: rondo refrain 92/78, episodes 84/70; variation 90/76; arch 88/74; sonata P 92/78, S 86/74, development 80/70; passacaglia ground 80, upper 90; ground bass 90/72.
- **Errors**: `form.infeasible` (bars < 5, span < 12, P < 8), `form.budget` (> 8192 steps), `form.unknown_strategy`.
