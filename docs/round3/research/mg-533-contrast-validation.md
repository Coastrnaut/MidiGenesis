# MG-533 Contrast validation: research notes

One new source (S692) and two registered sources (S389, S395) inform MG-533.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S692 | W3C WAI, Understanding SC 1.4.3 Contrast (Minimum) (WCAG 2.2) | Success Criterion; Intent; Inactive components | 4.5:1 for text (3:1 large); inactive components exempt; ratios are thresholds, not rounded. | Auditing the live palette catches roles the token checker cannot see. | Token check only (rejected). | `test_contrast_audit` |
| S389 | W3C WAI, Understanding SC 1.4.11 Non-text Contrast | Intent | Visual information needed to identify components and states needs 3:1 against adjacent colours. | Focus, selection and borders are audited at 3:1. | No nontext audit (rejected). | `test_contrast_audit` |
| S395 | Microsoft, Contrast themes (Windows apps) | Contrast themes | When a Windows contrast theme is active, system colours should be used. | Documented as an exception; the token mapping already provides it (MG-312). | Measuring every Windows contrast theme (owner-pending). | audit document |

Decisions without an external source:

- All three studio themes are built from the MG-312 tokens; the highlight role carries the focus token because the custom canvases draw their focus outline with it.
- The audit document is generated from the live audit and compared exactly; no conformance wording is allowed.

Limitations:

- Palette roles are audited, not every pixel the Fusion style draws; native dialogs are outside; no Accessibility Insights run (owner-pending).
