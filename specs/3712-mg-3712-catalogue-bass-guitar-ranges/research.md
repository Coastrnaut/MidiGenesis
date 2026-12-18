# Research: MG-3712 ranges

All pitches are MIDI note numbers with middle C = C4 = 60. Program numbers are 0-based as in MGL `PROGRAM 0..127`
(existing catalogue: electric_bass = 33 = GM "Electric Bass (finger)", nylon_guitar = 24 = GM "Acoustic Guitar (nylon)").

## References

- R-GM: MIDI Manufacturers Association, *General MIDI System Level 1* (1991), program list: 25-32 Guitar family
  (nylon, steel, jazz, clean, muted, overdriven, distortion, harmonics), 33-40 Bass family (acoustic, finger, pick,
  fretless, slap 1, slap 2, synth 1, synth 2). Identity of each program only.
- R-TUNE: standard tunings: guitar E2 A2 D3 G3 B3 E4 (lowest string E2 = 40); 4-string bass E1 A1 D2 G2 (E1 = 28);
  5-string bass adds low B0 (23). (Standard orchestration and instrument references, for example S. Adler, *The Study of
  Orchestration*, 3rd ed., Norton 2002, guitar and bass entries.)
- R-FRET: the high end of a fretted string is the open top string plus the fret count: guitar top E4 (64) + 19 = B5
  (83), + 20 = C6 (84), + 22 = D6 (86), + 24 = E6 (88); bass top G2 (43) + 24 = G4 (67).
- R-DB: double bass (acoustic bass) E1 (28) up to about G4 in the playable solo register (Adler, double bass).

## Decisions

| Program (0-based) | GM name (R-GM) | Entry | Range | Basis |
|---|---|---|---|---|
| 25 | Acoustic Guitar (steel) | steel_guitar | 40..84 E2..C6 | R-TUNE, 20 frets (R-FRET) |
| 26 | Electric Guitar (jazz) | jazz_guitar | 40..86 E2..D6 | R-TUNE, 22 frets |
| 28 | Electric Guitar (muted) | muted_guitar | 40..88 E2..E6 | R-TUNE, 24 frets |
| 29 | Overdriven Guitar | overdriven_guitar | 40..88 E2..E6 | R-TUNE, 24 frets |
| 30 | Distortion Guitar | distortion_guitar | 40..88 E2..E6 | R-TUNE, 24 frets (owner brief) |
| 31 | Guitar harmonics | guitar_harmonics | 40..88 E2..E6 | R-TUNE, 24 frets (fretted pitches) |
| 32 | Acoustic Bass | acoustic_bass | 28..67 E1..G4 | R-DB |
| 34 | Electric Bass (pick) | picked_bass | 23..67 B0..G4 | 5-string R-TUNE, 24 frets (owner brief) |
| 35 | Fretless Bass | fretless_bass | 28..67 E1..G4 | 4-string R-TUNE, same fingerboard as electric_bass |
| 36 | Slap Bass 1 | slap_bass_1 | 28..67 E1..G4 | 4-string, as electric_bass |
| 37 | Slap Bass 2 | slap_bass_2 | 28..67 E1..G4 | 4-string, as electric_bass |
| 39 | Synth Bass 2 | synth_bass_2 | 28..67 E1..G4 | same as the catalogued synth_bass (38) |

- Decision: only PROGRAM 34 gets the 5-string low B0, as the brief names it; the others keep the 4-string range of the
  existing electric_bass so its entry and its siblings agree. Alternative (5-string everywhere) rejected: it would widen
  ranges without a stated reason.
- No value was looked up in, or tuned to, any song, Lakh file or funk title.

## Range-only list

- Decision: a separate list read by the program and name lookups only (spec FR-009). Rationale: `instruments()` feeds
  program-swap mutations (src/evolution), mutation catalogue, editor completion and arrangement names; adding entries
  there would change seeded generation. Alternative: add to `instruments()` (changes generation outputs; rejected).
