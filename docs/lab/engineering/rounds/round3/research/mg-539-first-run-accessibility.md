# MG-539 First-run accessibility: research notes

Three new sources (S780, S781, S782) and two registered sources (S410 WCAG 2.2, S690 SC 2.1.1 Keyboard) inform MG-539.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S780 | Microsoft Learn, Keyboard accessibility - Windows apps | Keyboard navigation among UI elements; Keyboard alternatives to pointer actions; Keyboard shortcuts | Everything a pointer can activate must be reachable by Tab and invokable with Space/Enter; tab order follows reading order; shortcuts must be discoverable in visible UI, not only in help. | Every first-song step is a Tab-reachable button or a key combination printed on the page from the live key map. | Keys listed only in the F1 reference; a modal wizard. | `core.shell_first_run`, `test_first_run_accessibility` |
| S781 | W3C, Understanding SC 2.1.2 No Keyboard Trap | Intent | Focus that enters a component must be able to leave it with the keyboard. | Tab leaves the multi-line description; Ctrl+Enter submits; Enter keeps typing line breaks. | Enter submits with Shift+Enter for a line break. | `test_first_run_accessibility` (refusalsKeepFocus) |
| S782 | W3C, Understanding SC 1.3.3 Sensory Characteristics | Intent | Instructions must not depend on sound alone; a sound cue needs a text equivalent. | Every journey result is stated in text and Listen is one option among Open in Edit and Save song. | Listen as the only next action. | `core.shell_first_run`, `test_first_run_accessibility` (listeningIsOptional) |
| S690 | W3C, Understanding SC 2.1.1 Keyboard | Intent | All functionality operable through a keyboard interface. | The journey's automated proof sends key events only and counts pointer events (0). | Pointer-assisted test steps. | `test_first_run_accessibility` |

Limitations:

- WCAG criteria are web content criteria used as desktop design targets, not a conformance claim.
- The automated journey runs on the offscreen platform with key events; it is not an owner keyboard-only or Narrator
  pass (MG-315 W7, MG-540), which stays pending.
- First run is inferred from the absence of a stored workspace choice; a person who reset nothing but cleared the
  setting sees the first-run focus again (harmless).
