# Contract: phrase-end report (MG-1966 AC-5)

`midigenesis mgl phrase-ends PLAN [--json]` — read-only; compiles the plan (seed 1) and reports. Exit 0 when the plan
compiles, otherwise the `mgl compile` exit code. Never a pass rule, a score or a metric.

Text: `<section> bar <b> beat <x> <track>: long_note yes|no (<reason>); arrival yes|no (<reason>)`.

JSON `mg.phrase_ends/1`:
`{"schema":"mg.phrase_ends/1","ends":[{"section","bar","beat","track","phrase","long_note":{"value","reason"},"arrival":{"value","reason"}}],"sources":[...]}`

Definitions:
- long_note: the last note on the track starting before the boundary lasts at least 1.25 beats and the next note (starting
  at or after the boundary) is shorter, or there is none.
- arrival: the chord sounding at the boundary has the key's tonic as root, or the chord before has the dominant root and
  the chord at the boundary the tonic root (V-I).

Sources (in `sources`): Lerdahl & Jackendoff 1983 GTTM GPR 2b, 3d; Caplin 1998 Classical Form (cadential arrival). The
1.25-beat threshold is the ledger's value; no corpus fit is claimed.
Test: `mgl.phrase_end_report`.
