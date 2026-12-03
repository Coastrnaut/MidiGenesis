# MG-441 Energy curve: research notes

This is a Round 3 research note. I added no new source. Two registered sources now also inform MG-441, and both are recorded in docs/lab/engineering/research/sources.json and in source-register.md:

- S310: Amershi et al. 2019, full text, verified for MG-304.
- S062: Braga et al. 2025, abstract only.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S062 | Braga, Bernardes, Dannenberg and Correia (IJCAI-25) | Abstract | Composition fits musical tension to a narrative arc. A target curve guides generation. | Showing the plan curve (section targets) next to the measured curve makes the gap between the plan and the result inspectable. | A single "follows the plan" score. Rejected: the measurement is relative, and the constitution (VI) forbids presenting it as quality. | `core.energy_curve` checkCurve |
| S310 | Amershi et al., Guidelines for Human-AI Interaction (CHI 2019) | Table 1 (guidelines for efficient invocation and correction, and for user control over system actions) | Users should be able to correct and invoke system behaviour efficiently and keep control over when the system acts. | A target edit is a cheap correction that never triggers generation. Generation happens only on an explicit request. | Regenerating automatically when a target changes. Rejected: it violates the acceptance gate and surprises the user. | `core.energy_curve` checkEdits, checkRequests; `test_energy_curve_panel` |

Two decisions need no external source:

- Measured energy reuses the MG-276 per-bar measurement, so the studio has one measurement. Bars without onsets show "no material" rather than a measured zero.
- Targets are the stored `Section::energy` plan values.

Limitations:

- The measurement is relative to the busiest bar and is an estimate.
- Generation is not performed by this feature.
- No listening or user evidence is claimed.
