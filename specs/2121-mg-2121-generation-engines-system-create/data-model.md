# Data model: MG-2121

- **Route**: one pitch per search cell; cost = sum of |interval| (+ per-cell noise in [0, noise) when noise > 0).
- **Tie-break rule**: among routes of exactly equal cost, the lowest route compared cell by cell.
- **Anchor** (unchanged, MG-1537): start, duration > 0, pitch in register, velocity 1..127.
- **Noise** (new argument of the anchored melody): 0..4 after clamping; default 0.5; 0 = exact route.
