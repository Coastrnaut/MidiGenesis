# Research: Intended seams, a transitions switch and a user order profile

## R1. Where the switch acts

- Decision: one flag on the song-from-source request that skips the transitions step and makes the diagnosis treat no
  join as a window.
- Rationale: the transitions step is the only place transition material is made, and each transition draws from its
  own named random substream (`transition#i`), so skipping it cannot move any other note (the MG-1066 transitions case
  already shows the on/off-by-plan songs differ only inside the windows).
- Alternatives: rewrite the plan's joins to "none" before building (loses the plan the musician wrote, and the report
  could not say what was left out); remove transition notes after building (cannot restore the Drums notes a fill
  replaced).

## R2. Shape of the intended mark

- Decision: optional boolean `intended` per pair, written only when true.
- Rationale: one meaning (AC-1), and plans without it keep their bytes.
- Alternatives: a label string (reads as a verdict); a separate list of intended pairs (a second place to keep in step
  with the pair list).

## R3. What this lane cannot do

- Decision: the relations report label and the user order profile are requests.
- Rationale: they live in src/analysis and src/cli, outside this lane (lead 15:15 EST).
