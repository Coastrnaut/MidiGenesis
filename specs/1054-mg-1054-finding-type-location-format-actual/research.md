# Research: MG-1054 finding type and actual-event checks

## R1 Key estimate source
- **Decision**: `estimateKeyWith(c, {KeyMode::NotesOnly})` (MG-736 module); read `defined`, `reason`, `tied`,
  `tiedKeys`, `key`, `score`, `runnerUp`, `margin`. Never the legacy key.
- **Rationale**: it already implements P06 D7 (ties within 1e-9, null on empty/flat); D5/D6 are verdict bugs, not
  estimate bugs.
- **Alternatives**: `analysis::estimateKey` (returns the legacy key: the bug source, rejected).

## R2 Third-degree share (FB-029)
- **Decision**: share = (h[tonic+3] + h[tonic+4]) / sum(h) over the notes-only weighted histogram (same weights as the
  estimate: duration, Bass x2); below 0.05 gives `ambiguous`, mode `undecided`, tonic kept.
- **Rationale**: FB-029's D/A drone with 2% F must be undecided; a defined third (any MG-736 fixture) is far above 5%.
- **Alternatives**: margin threshold (would flag K1-like clear cases with small margins; rejected per clarification).

## R3 Modal tonic (REV-12 item 1)
- **Decision**: non-major/minor targets need equal tonic AND equal scale pitch-class set.
- **Rationale**: R12 §3.1 failure mode 2; P06 verdict rule keeps pc-set equality, REV-12 adds the tonic. K2 vs D dorian
  becomes violated; K2 vs C ionian met (ionian is in the major family).

## R4 Tie rule (P06 D6)
- **Decision**: tied estimate → `ambiguous`, tied keys listed, `target_in_tie` true/false. Never pass or fail on the
  legacy argmax.
- **Rationale**: the tie does not decide between readings; the fold says ambiguous unless decided.

## R5 Location format
- **Decision**: reuse MG-513 `formatPosition(positionAt(tick))` ("bar.beat.tick", 1-based bar and beat); text
  `T<track>:<pos> [<start>,<end>)` or `song:<pos> [...]`.
- **Rationale**: one position format across studio, CLI and MCP.

## R6 Default registers
- **Decision**: `arrange::roleWindow(role)` for advisory register checks; `arrange::isPitchedTrack` plus channel 9 for
  pitched tracks.
- **Rationale**: existing mg_core data, no new table.

## R7 Tempo/metre realised map
- **Decision**: iterate `timeMap.tempos()` and `timeMap.meters()`; the brief tempo matches within 0.5 BPM (MG-084
  rule); `tempoDeclared == false` labels evidence `default`.
- **Rationale**: AC02 needs every deviating event located, not only tick 0.

## R8 Form extent
- **Decision**: requested bars = sum of section bars, else length bars from `duration_seconds` is not used (only
  bars); actual extent = max note end converted to bars (ceil); truncated when actual < requested - 1; extra when any
  note starts at or after the requested end tick.
- **Rationale**: the one-bar tolerance matches MG-678's length rule.

## R9 Chromatic passing notes
- **Decision**: per pitched track, notes sorted by start; an out-of-key note is passing when the previous and next
  notes exist, both are in key, |interval| <= 2 on both sides, and its duration <= one beat at its bar.
- **Rationale**: the textbook passing/neighbour definition restricted to short notes; style-conditioned by the brief's
  `chromaticism` field (AC06).

## R10 FR-006 scope
- **Decision**: change only the instrument's `score_vs_plan.key` via the shared verdict; add `status`, `reason`,
  `tied_keys` fields; `pass` false unless `met`. `labAttributeVerdicts` unchanged (it reads realised key text).
- **Rationale**: clarification Q2; registered lab ports stay byte-identical.
