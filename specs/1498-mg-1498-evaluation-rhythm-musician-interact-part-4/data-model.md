# Data model: MG-1498

## Parameter `step_bars` of `mp_phase_shift`
| Field | Value |
|-------|-------|
| name | `step_bars` |
| type | whole number |
| range | 1..16 |
| default | 2 (today's behaviour) |
| meaning | bars per offset step of the upper voice |

Derived per run bar b (0-based) with N slots per bar: offset = floor(b / step_bars) mod N; drift = (b mod step_bars ==
step_bars - 1); cycle length = step_bars x N bars.
