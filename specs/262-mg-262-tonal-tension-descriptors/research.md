# Research: MG-262 Tonal tension descriptors

## Legal and provenance review (before implementation)

| Source | Status | Use here |
|---|---|---|
| Lerdahl 2001, *Tonal Pitch Space* (S008); Lerdahl & Krumhansl 2007 (S007) | copyrighted texts; ideas/mathematics not protected by copyright | concept only: tension grows with pitch-space distance from the tonic and with surface dissonance. No tables or rule sets reproduced |
| Herremans & Chew 2016, tension ribbons (S010); Chew 2014 spiral array (S012) | copyrighted paper/book; no code licence found | concept only: cloud diameter -> our dispersion, cloud momentum -> centroid motion, tensile strain -> distance to key. Re-derived on a circle of fifths, not the spiral array; no published parameters reused |
| Farbood 2012 (S009) | copyrighted | opposing evidence: tension also depends on dynamics, tempo, register; tonal proxy must never be presented as overall tension |
| IDyOM, jSymbolic (GPL) | not used | no code consulted or copied |

## Decisions

- **Geometry** — Decision: unit circle of fifths, angle(pc) = 2*pi*((7*pc) mod 12)/12, duration-weighted centroid per window. Rationale: deterministic, transposition invariant, no spelling inference, bounded (|c| <= 1). Alternatives: spiral array (needs pitch spelling and fitted weights), 6-D tonal centroid of Harte et al. (not in the verified register).
- **Dispersion** — 1 - |c|: 0 for one pitch class, 1 for perfectly balanced sets (C+F#, whole-tone, chromatic). Rejected: maximum pairwise distance (unstable with a single passing note).
- **Key reference** — centroid of the local tonic triad (equal weights). Rationale: tonic triad gives distance 0 for the tonic chord; the 7-note scale centroid points at the supertonic direction (D in C major), which would make D closer to the key than C.
- **Proxy** — (distance/2 + dispersion)/2. Known values in C major: I 0.178, IV = V = vi 0.261, V7 0.299, F# major 0.5, chromatic cluster C-C#-D-D# 0.558. Limitation documented: a bare fifth (0.147) scores below the full triad.
- **Windows** — bars of the meter map. Rationale: phrase-level musical unit, matches section boundaries in bars.
- **Resolution lag** — midpoint threshold between section peak and section minimum; censoring at section end. Rationale: robust to absolute scale of the proxy.
- **Correlation** — Pearson between planned section tension and mean measured proxy (>= 3 sections).
