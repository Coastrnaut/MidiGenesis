# Before and after: P001 seed 2026, arms A1 and A2 (MG-1108 T001/T009)

## Before (round8/mg-1054-1058-findings at 264ae3a52, slot-3 Release build, offline)

| arm | F# share | F share | declared | stored | notes-only | SMF sha256 |
|---|---|---|---|---|---|---|
| A1 | 0.0793 | 0.0586 | D minor | D minor | D major | 6d9d2774b3e6d187 |
| A2 | 0.0792 | 0.0588 | D minor | D minor | D major | f425aa80fc842eb0 |
A1 per track:
  PAD {'C': 0.004, 'D': 0.411, 'E': 0.004, 'F': 0.001, 'F#': 0.164, 'G': 0.005, 'A': 0.407, 'A#': 0.003}
  PIANO {'D': 0.375, 'F': 0.375, 'A': 0.25}
  LEAD {'C': 0.13, 'D': 0.164, 'E': 0.121, 'F': 0.14, 'G': 0.166, 'A': 0.151, 'A#': 0.127}
  BASS {'D': 0.6, 'A': 0.4}
A2 per track:
  PAD {'C': 0.004, 'D': 0.411, 'E': 0.004, 'F': 0.001, 'F#': 0.164, 'G': 0.005, 'A': 0.407, 'A#': 0.003}
  PIANO {'D': 0.375, 'F': 0.375, 'A': 0.25}
  LEAD {'C': 0.129, 'D': 0.166, 'E': 0.124, 'F': 0.141, 'G': 0.163, 'A': 0.152, 'A#': 0.125}
  BASS {'D': 0.6, 'A': 0.4}
n## After (engine fix, same build otherwise, offline)

| arm | F# share | F share | declared | stored | notes-only | SMF sha256 |
|---|---|---|---|---|---|---|
| A1 | 0.0000 | 0.1379 | D minor | D minor | D minor | bca4e2f1940bf905 |
| A2 | 0.0000 | 0.1380 | D minor | D minor | D minor | b97c225d00cd9d36 |
A1 per track:
  PAD {'C': 0.004, 'D': 0.411, 'E': 0.004, 'F': 0.166, 'G': 0.005, 'A': 0.407, 'A#': 0.003}
  PIANO {'D': 0.375, 'F': 0.375, 'A': 0.25}
  LEAD {'C': 0.13, 'D': 0.164, 'E': 0.121, 'F': 0.14, 'G': 0.166, 'A': 0.151, 'A#': 0.127}
  BASS {'D': 0.6, 'A': 0.4}
A2 per track:
  PAD {'C': 0.004, 'D': 0.411, 'E': 0.004, 'F': 0.166, 'G': 0.005, 'A': 0.407, 'A#': 0.003}
  PIANO {'D': 0.375, 'F': 0.375, 'A': 0.25}
  LEAD {'C': 0.129, 'D': 0.166, 'E': 0.124, 'F': 0.141, 'G': 0.163, 'A': 0.152, 'A#': 0.125}
  BASS {'D': 0.6, 'A': 0.4}
