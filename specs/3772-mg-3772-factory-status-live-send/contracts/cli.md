# Contract: factory status with a live runner (MG-3772)

Text line for a sending (live) cell:
`N sending (live) attempt K  TITLE  next: the live runner is sending this cell; wait for its outcome (do not rerun)`

JSON cell: `{"state":"sending","class":"live","code":"","next_action":"the live runner is sending this cell; ..."}`;
top level `runner_live` true|false.

`factory status --attention`: a sending (live) cell is not listed. `factory watch`: counts `sending N`; the stall alarm
counts it in flight.

`factory rerun --cell N` on a live run: exit 2 (refusal) with `factory.runner_busy`; nothing is sent.
