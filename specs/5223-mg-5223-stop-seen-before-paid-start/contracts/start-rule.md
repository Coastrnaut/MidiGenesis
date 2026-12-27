# Contract: when a paid song may start (MG-5223)

For `midigenesis_ws factory run`, the factory page of the studio and every other caller of the runner.

1. A song starts only if, right before it is booked, none of the stops in the spec's table "Stops" is there and no song is being closed.
2. The look comes after the usage reading. A look before the reading is made too, so that no reading is made for nothing.
3. A song whose program has started ends and is stored, whatever stop comes later. A song that is booked while its program is still being checked is refused with
   `factory.run_stopping` when a stop comes (MG-4562 FR-009): nothing is sent for it.
4. A song that is kept back has no attempt folder and no start line. The next run can send it.
5. After 60 s of waiting the command prints once: `cell N: the reply has come; the next song waits until the usage after it has been read.` On a route
   that reads no usage: `cell N: the reply has come; the next song waits until its record is finished.` N is the lowest number of the
   songs being closed. Other codes, texts, exit codes, event kinds and the rank of the stops are those of today.
6. A usage hold or figures found before a wait are forgotten; the reading after the wait decides.
7. Order in `events.log` with several jobs: after the `end` line of a song that stops the run there is no `start` line.

`RunOptions::onStep` is for tests only: `("reply", cell)` right after a send returned, `("waits", 0)` when a job begins to wait. The product leaves it empty. `RunOptions::closingLineMs` is 60000; only a test
sets another value.
