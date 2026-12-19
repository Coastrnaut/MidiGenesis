# Data model: MG-1464

- `af::SonataSpan { std::string label; int bars; }`: the form's sections in order, starting at the input's start bar.
- Role (from the label): introduction, theme1, transition, theme2, closing, exposition_repeat, development,
  retransition, recap_theme1, recap_theme2, coda; any other label is development.
- Theme pair: theme 1 = `makeLine(N, b0, 4, 1, 3)`, theme 2 = `makeLine(N, b0, 4, 2, 4)` (same draws as the engine's
  first two lines); fragment = first half of theme 1 twice.
- Validation: same limits as the engine (bars >= 5, span >= 12, >= 8 scale pitches, <= 8192 half-beat steps); the
  section bars must sum to the input's bars (`form.infeasible` otherwise).
- Report notes: `<track>: af_sonata realises the sonata sections` or
  `<track>: sonata plan refused (<code>); per-section route`.
