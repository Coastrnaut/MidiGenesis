# Contract: wizard dial sliders (UI)

- Object names: `wizardComplexity`, `wizardCreativity` (sliders), `wizardComplexityRange`, `wizardCreativityStop` (labels).
- Complexity label: "Changes the song from <low> to <high>"; when a value was moved inside: "... (moved to <v>)"; with no sections: "No sections to change".
- Creativity label: the stop name.
- Either label, after applyPrompt set a raw value off a stop: "set from the prompt: <raw>, nearest stop <stop>" (shown once, until the next change).
- Accessible description of each slider = its tooltip + " " + its label text.
- Keys: Left/Right/Up/Down one stop; Page Up/Down one stop; Home/End to the range ends.
- request(): applyWizardDials(requestBeforeDials(), complexity/100, creativity/100), unchanged rule.

Checker (`ai::checkWizardDialState(steps, complexityValue, creativityValue, shownLow, shownHigh)` returns a list of problems) rejects: a value off a stop, a shown range different from the computed one, a value outside the range.
