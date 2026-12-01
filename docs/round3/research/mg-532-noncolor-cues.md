# MG-532 Noncolor cues: research notes

Two registered sources inform MG-532 (S391, S427); no new source was needed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S391 | Machado, Oliveira, Fernandes (2009), A Physiologically-based Model for Simulation of Color Vision Deficiency, IEEE TVCG 15(6), DOI 10.1109/TVCG.2009.113 | Model and precomputed matrices (severity 0.0..1.0) | Colour-vision deficiency is simulated by one matrix per type and severity applied to the colour; severity 1.0 is dichromacy. | If every pair of states still differs after protan, deutan and tritan simulation at severity 1.0 and in greyscale, colour is not the only cue. | A different simulation model (rejected: the product already uses this one for the palette). | `test_noncolor_cues` |
| S427 | W3C WAI, Understanding SC 1.4.1 Use of Color (WCAG 2.2) | Intent | Colour must not be the only visual means of conveying information or distinguishing an element. | Each lock, proposal and layer state carries an outline, pattern or text cue of its own. | Colour-only states with a legend (rejected). | `core.noncolor_cues`, `test_noncolor_cues` |

Decisions without an external source:

- All tiles of a surface share one track colour on the cue board, so only noncolour cues can separate states.
- Locked clips on the arrangement timeline get a dashed outline (the gap the audit found).
- Threshold: at least 0.5% of a tile's pixels differ by ΔE (or ΔL*) of 10 or more; a design choice, printed with the measured minima.

Limitations:

- Simulation, not observation of people with colour-vision deficiencies; a review by such a person is owner-pending.
- The piano-roll note cues are audited but not changed here (concurrent MG-530 work).
