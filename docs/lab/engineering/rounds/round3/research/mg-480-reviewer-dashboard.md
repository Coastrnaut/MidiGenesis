# MG-480 Reviewer dashboard: research notes

Round 3 research note. One new source (S866) and one registered source (S807) inform MG-480; both are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S866 | Fowler, TestCoverage (2012) | whole article | Coverage helps find what was not examined but is a poor numeric statement of how good something is; targets invite gaming. | Show which sections were reviewed at this version and the measured findings themselves, never a quality number. | A song health percentage (rejected: implies taste certainty). | `core.reviewer_dashboard` wording scan and counts |
| S807 | People + AI Guidebook, Explainability + Trust (reused) | Explain for understanding | Explain what the system measured and its limits in understandable terms. | The measurement basis is always shown and unmeasured metrics are listed apart. | Hiding unknown metrics (rejected). | `test_reviewer_dashboard_panel` |

Decisions without an external source:

- Every count is the size of a listed set of finding or task ids; unresolved findings are re-verified by measuring the
  version again (MG-374 citation check).
- Earlier kept critique rounds match current findings by metric, kind, track and first bar; unmatched citations are
  "no longer flagged at this version".

Limitations:

- Measurements are symbolic and offline; nothing is heard and no human review is implied.
- The panel is undocked; the MG-472 findings view (parallel agent) was not used.
