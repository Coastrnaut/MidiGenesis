# Contract: MIDI loopback check report (MG-2554, ledger "midi-check-report")

Text (one line each):

```
MIDI loopback check: output "<output>" -> input "<input>"
sent <N>, received <R>, lost <L>, reordered <O>, late (over 20 ms) <T>, 95th-percentile delay <P> ms|none
[duplicates <D>]                       (only when D > 0)
[other messages <M> (not test notes)]  (only when M > 0)
[input "<input>" received none of the test notes]   (only when R == 0)
[stopped: <reason>]                    (only when stopped by device loss)
loopback OK | loopback SLOW | loopback FAILED
```

Refusals (Status error codes, nothing sent): `midi.no_output` ("no MIDI output is connected"), `midi.no_input`
("no MIDI input is connected"), `midi.output_busy` ("the output is playing; stop it first"), `midi.recording` ("a recording is running; stop it
first"), `midi.check_running`,
`midi.bad_count` ("1..256 test notes").
