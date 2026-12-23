# Contract: range check version 2 (MG-4139)

## midigenesis analyze (JSON)
`"hardGateRangeCheck": {"tracks": [{"high": 67, "instrument": "electric_bass", "low": 28, "source": "program", "track": "bass"}, ...], "version": 2}`
- one entry per range-checked track (not drums or percussion, not in the gate's role exceptions), in track order.
- present on every run, pass or fail. `hardGatePassed` and `hardGateReasons` keep their form.

## Out-of-range reason (gate.range)
Today's text. The source part reads `from PROGRAM <n>` also when the program's instrument is catalogued for another role.

## mgl compile
`gate: fail (<n> reason[s], range check 2)` then the reasons as today.
