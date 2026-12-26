# Contract: when a paid song may start (MG-5223)

For `midigenesis_ws factory run`, the factory page of the studio and every other caller of the runner.

1. A song starts only if, right before it is booked, none of the stops in the spec's table "Stops" is there and no song is being closed.
2. The look comes after the usage reading. A look before the reading is made too, so that no reading is made for nothing.
3. A song that is booked ends and is stored, whatever stop comes later.
4. A song that is kept back has no attempt folder and no start line. The next run can send it.
5. Codes, texts, exit codes, event kinds and the rank of the stops are those of today.
6. Order in `events.log` with several jobs: after the `end` line of a song that stops the run there is no `start` line.

`RunOptions::onStep` is for tests only: `("reply", cell)` right after a send returned, `("waits", 0)` when a job begins to wait. The product leaves it empty.
