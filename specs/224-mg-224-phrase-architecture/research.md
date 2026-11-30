# Research: MG-224 Phrase architecture

Concepts only; no code or melodies consulted or copied.

| Structure | Decision | Source concept |
|---|---|---|
| Sentence | presentation (basic idea + exact repetition), continuation (fragmentation), cadential, PAC | Schoenberg 1967; Caplin 1998 ch. 3 |
| Contrasting period | antecedent BI + CI ending HC; consequent begins with new material, ends PAC | Caplin 1998 ch. 4 (period with contrasting consequent; in Caplin's terms a "contrasting period"-style deviation) |
| Compound period | 8u: antecedent sentence (HC) + consequent sentence (PAC) restarting with the basic idea | Caplin 1998 ch. 5 |
| Rounded phrase | a, b (HC), a' (PAC): return of the opening closes the phrase | small ternary rounding principle (Caplin 1998 ch. 6) at phrase scale |
| Sequence to cadence | model + two descending step sequences + cadential | sequential continuation (Caplin) |
| Antecedent expansion | antecedent lengthened by an extension unit (CI one step lower) before its HC | Rothstein 1989, phrase expansion |
| Elision | the PAC bar of phrase 1 is bar 1 of phrase 2; the cadence note lasts one beat | Rothstein 1989, phrase overlap/elision |
| Truncation | consequent one bar shorter than its antecedent; PAC arrives early | Rothstein 1989 |

Decisions:
- Cadences are melodic goals (tonic / dominant degree on the cadence bar downbeat). Alternatives: generating cadence chords (rejected: harmony engine scope, MG-226+).
- Materials per plan instance: basic idea (stepwise-leaning walk, mixed values), contrasting idea (longer values, opposite direction), a third idea for contrasting consequents; all from the seeded stream.
- Continuation reuses MG-223 `fragment` (first half) stated twice, second one step lower.
