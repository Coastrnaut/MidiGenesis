# MG-502 Compare metrics: research notes

Round 3 research note. One new source (S890) and one registered source (S310) inform MG-502; both are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S890 | JCGM 100:2008, Guide to the expression of uncertainty in measurement | 7.1.4 a-d; 7.2.1 | Report the estimate with its uncertainty and units, and describe methods and inputs so the result can be repeated. | Each cell carries raw value, units, normalized value, confidence and unknown reason; the comparison names its inputs and method with a fingerprint. | Composite score (rejected); normalized only (rejected). | `core.compare_metrics` (independent oracle, fingerprint) |
| S310 | Amershi et al., Guidelines for Human-AI Interaction | G2 make clear how well the system can do what it does | Communicate the system's reliability rather than overstate it. | The panel says the values are measurements, not quality, and shows how many are unknown. | Hide unknown rows (rejected). | `test_compare_metrics_panel` |

Decisions without an external source:

- The base version of the first candidate is the default reference column; differences are "column minus reference".
- Localized findings use the registry's existing localization (bar, track, phrase slices) for the three metrics that
  moved most, at most five slices each; they are advisory and change nothing.
- Comparisons are recomputed, never stored; agreement with the measures stored at candidate creation is reported.

Limitations:

- Registry confidences are heuristic rules per metric, not statistical standard uncertainties.
- Fixtures are scripted mock candidates; no provider result and no listening judgement is involved.
