# MG-541 Accessibility gate: research notes

One new source (S785) and registered sources S781 (WCAG 2.1.2), S780 (Windows keyboard accessibility), S410 (WCAG 2.2)
and S690 (WCAG 2.1.1) inform MG-541.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S785 | Qt documentation, QEvent::ShortcutOverride | enum QEvent::Type | A receiver that accepts the shortcut override handles the key itself; otherwise the shortcut runs. | Accepting Space only for a focused, enabled button keeps Space as Play/Pause everywhere else. | Moving Play/Pause off Space. | `test_accessibility_gate` |
| S781 | W3C, Understanding SC 2.1.2 No Keyboard Trap | Intent | Focus that enters a component must be able to leave it by keyboard. | Every focusable control must lose focus on Tab and on Shift+Tab, in both shells. | Following the tab chain only. | `test_accessibility_gate` |
| S780 | Microsoft Learn, Keyboard accessibility | Keyboard alternatives to pointer actions | Space and Enter activate the focused control. | A window shortcut must not take Space from a focused button. | None. | `test_accessibility_gate` |

Limitations:

- The gate measures the software (focus movement, key routing, accessibility tree, token colours); it is not an
  observation of people or of Narrator speech, and WCAG criteria are design targets, not a conformance statement.
