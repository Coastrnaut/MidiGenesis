# Contract: `density_level`

- Catalogue: `param=density_level min=-1 max=1 default=-1` with description "density as a level from 0 to 1: 1 + 3 x
  level notes per beat on average, fractions spread evenly over the beats (0 = one note per beat; below 0 = off,
  density decides)".
- CLI: `midigenesis preview <contour strategy> --param density_level=L --seed S --bars B` (range refusal as every
  parameter). MGL: `PARAM density_level = L` (mgl.sem.param_range outside -1..1; no truncation warning).
- Test `cli.density_level_direction` prints `density_level_direction: OK 6 strategies` when, for each strategy, the note
  counts at 0.2 <= 0.4 < 0.6 <= 0.8 (seed 1, 8 bars) and the MGL plan at 0.6 has more lead notes than at 0.4.
