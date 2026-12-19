# Contract: phase step length (MG-1498)

## Strategy parameter
`mp_phase_shift` declares `step_bars` (integer, min 1, max 16, default 2, description "bars per phase step of the
upper voice"). Other `mp_*` strategies declare no parameter (unchanged).

## Behaviour
- Run bar b uses offset `phaseOffset(b, N, step_bars)` = floor(b / step_bars) mod N.
- Bar b is a drift bar (upper voice plays N + 1 evenly spaced notes) when b mod step_bars == step_bars - 1, else locked.
- `phaseCycleBars(N, step_bars)` = step_bars x N. Default arguments keep the old helpers' values.

## Song text
`TRACK X { ENGINE mp_phase_shift; ...; PARAM step_bars = 3 }` and `IN <section> { PARAM step_bars = 3 }` are accepted;
the formatter writes the PARAM back unchanged. Values outside 1..16 or fractional are refused by the existing
parameter checks (`registry.param_range`, `registry.param_integer`) naming `step_bars`.

## Test
`backlog.cap_0162.ac04_phase_step_length_setting` (prints `phase_step_check: OK`).
