# Research: MG-3728

## R1 Track-name match
- Decision: case-insensitive, trimmed; equal to the dialect track name, or equal to the lane code, or "NN Name" with
  NN = the lane's 1-based position and the first word of Name equal to the first word after the lane's number.
- Rationale: factory files carry "NN Name" track names from the dialect table; Music's brief abbreviates some
  ("08 Electric bass"), so the first-word rule keeps abbreviated names matching without loose fuzzy matching.
- Alternatives: substring match (rejected: "Lead" would match "Lead guitar" and "Mono synth lead"); number only
  (rejected: a renumbered table would silently mismatch).

## R2 GM program table (non-drum parts)
| Programs | funk | industrial |
|---|---|---|
| 0-3 | PIANO | PIANO |
| 4-5 | EP | PIANO |
| 6-7 | CLAV | PIANO |
| 8-15 | VIBES | PIANO |
| 16-23 | ORGAN | PAD |
| 24-26 | GTR | CLEAN |
| 27-28 | GTL | CLEAN |
| 29-31 | GTS | 29-30 GTL, 31 GTS |
| 32-37 | BASS | BASS |
| 38-39 | SYNB | SEQ |
| 40-51 | STRINGS | STRINGS |
| 52-54 | VOX | CHOIR |
| 55 | SYNPAD | STAB |
| 56, 59 | TPT | STAB |
| 57-58 | BONE | STAB |
| 60-63 | SYNPAD | STAB |
| 64-65, 67-71 | SAX | LEAD2 |
| 66 | SOLO | LEAD2 |
| 72-79 | LEAD | LEAD2 |
| 80-84, 86-87 | LEAD | LEAD |
| 85 | TALK | LEAD |
| 88-95 | SYNPAD | PAD |
| 96-103 | FX | DRONE |
| 104-111 | GTR | CLEAN |
| 112-119 | PERC | METAL |
| 120-127 | FX | RISE |
- Rationale: GM families (General MIDI Level 1 program list) mapped to the nearest dialect lane by instrument role.
- Alternatives: several candidate lanes per program (rejected for now: the order fallback with a warning is clearer).

## R3 Drum parts
- Decision: channel 10 parts without a name match take the dialect's drum lane for their most frequent pitch (ties:
  lowest pitch), through the dialect's existing drum map; a pitch with no drum lane falls to order.

## R4 Overlap lanes
- Decision: extra lanes for same-pitch overlaps are taken after every primary lane, from the pools (drum parts the
  drum pool first); they are listed in the part's `lanes`, not counted as order fallbacks.
