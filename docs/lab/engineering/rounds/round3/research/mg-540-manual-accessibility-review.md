# MG-540 Manual accessibility review: research notes

Two new sources (S783, S784) and registered sources S411 (Narrator guide) and S410 (WCAG 2.2) inform MG-540.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S783 | Microsoft Learn, Contrast themes - Windows apps | Contrast colors; Best practices; Hard-coded colors | Contrast themes use a small system palette; apps should use system colour pairs and be tried in all four built-in themes while running. | Trying each Windows contrast theme with the studio running reveals surfaces with fixed colours. | The studio's own High contrast theme only. | `governance.accessibility_review` (HC2) |
| S784 | Microsoft Support, Change color contrast in Windows | Turn contrast themes on or off | Settings > Accessibility > Contrast themes; left Alt + left Shift + Print Screen toggles the theme. | Exact steps make the owner check repeatable. | General help link only. | `governance.accessibility_review` |
| S411 | Microsoft Support, Narrator guide | Start or stop Narrator; scan mode | Ctrl + Windows logo key + Enter starts Narrator; Narrator key + Spacebar toggles scan mode. | Scripts name these keys so each step is keyboard-only. | None. | `governance.accessibility_review` (NR scripts) |

Limitations:

- No result is recorded here: the walkthrough is owner-only real validation and stays pending.
- `test_accessibility_review` checks the accessibility tree (role and name) that Narrator reads, not Narrator's speech.
