# Data model: TENSION and CADENCE realisation (MG-673)

- **FormCue** (engine input): sectionIndex (int, -1 when unknown), sectionCount (int >= 0), tension (optional double
  in [0, 1]), cadences (list of CadenceCue). Default: empty cue; engines treat it as absent.
- **CadenceCue**: start, end (ticks, start < end), type (authentic | half | plagal | deceptive), root (pc 0..11),
  targets (pcs, non-empty).
- **Cadence point** (existing `CadencePoint`, MG-637): type, harmony, start, end, prevStart, root, prevRoot, chord pcs.
- **Cadence check result**: met | not_met | no_note, per (cadence point, pitched ENGINE cell).
- **Declared-not-realised warning**: Diagnostic {code `mgl.compile.no_effect`, severity warning, path
  `/sections/<i>/tension` or `/harmonies/<h>/cadences`, message naming field, location and reason, hint}.
- **Realised section tension index** (test-side descriptor): per section D, R, V and the mean of their ranks.
