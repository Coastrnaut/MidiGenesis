# Research: RP-206

## D1. Candidate driver list

- Decision: paid drivers named in the CR-23 README (o-run, p1-run, t1bseg, rr, rr-after-t1b and their `.pause.sh`
  copies), the P5/P2 drivers and chain (p5-run, p2-run, p2-chain-wait, p5-then-p2), t1bext-seg, rp031-s2/s2b,
  chain/chain2/chain3, the offline drivers (offline-run, -2, -3) and helpers that may run in the window
  (lane-watchdog, out-autocommit, idle-watch). Marked "candidate, lead to confirm".
- Rationale: b148 A2-3 asked the lead for the list; until then research lists what exists.
- Alternatives: wait for the lead's list (rejected: the static check helps the lead build it).

## D2. Accepted pause wording

- Decision: one row per family: pause-lib `pause_gate` ("PAUSED before row N (marker) <path>"); waitfor in
  p1/p2/p5/chain2 ("paused: <text>"); rp031 `waitpause` ("PAUSE before <x> (quiet window)"). A line matching none does
  not count.

## D3. Marker set

- Decision: list every distinct marker path the drivers check: the global `C:/GIT/MidiGenesis-out/PAUSE`, the per-lane
  markers of the README, `O-ext/PAUSE`, `midi-production/P5/PAUSE`, `C:/GIT/MidiGenesis-tmp/rp031-pause` and
  `C:/GIT/MidiGenesis-tmp/chain-PAUSE`. The lead creates the set; research never creates or removes a marker.
