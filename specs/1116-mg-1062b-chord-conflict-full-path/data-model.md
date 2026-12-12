# Data Model: MG-1062b

## Test strategy `test_final_beat_64` (test program only)

| Field | Value |
|-------|-------|
| id | `test_final_beat_64` |
| roles | Lead |
| category | test |
| params | none |
| output | note 1: start = region start, duration 480, pitch 64, velocity 90; note 2: start = region end - 480, duration 480, pitch 64, velocity 90 |
| seed use | none (identical output for every seed) |

## Requests on the MG-1062 fixture (bars 2-3, ticks 1920-5760, lead track, context arm, motif off)

| Case | Register | Expected |
|------|----------|----------|
| conflict | [63,66] | `regen.context_conflict`, message contains `chord G` and `[63,66]`; event hash and project text unchanged |
| control | [60,67] | ok; note starting at 5280 has pitch 62 |
| unknown | [63,66], strategy `no_such_strategy` | `regen.unknown_strategy`; song unchanged |
