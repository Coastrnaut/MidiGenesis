# Brief-perturbation robustness on the plan path (MG-716, R6-142)

What this is: the brief-perturbation robustness test of the studio's plan step.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; it runs offline and spends
nothing.

Measures how the studio's plan step extracts the explicit targets of a brief when the brief is paraphrased without
changing its meaning. Inputs: the 24 frozen R6-004 briefs and their 240 paraphrases (`../briefs`, MG-713). Offline,
0 USD, zero outbound connections.

- **Path**: every text goes through `midigenesis_ws studio song create` as a prose-only brief
  (`mg.composer.brief/1` with only `prompt`). `--until plan` prints no field values, so the flow runs to its generation
  plan (`--plan-out`); for a prose-only brief review restores nothing (asserted). Fields: TEMPO, METER, KEY and SECTION
  lines of that plan; genre from `result.genre.used`.
- **Arms**: `offline` (the measured path, the built-in prose parser) and `mock` (`--provider mock:<script>` with an
  authored reply equal to the offline plan of the same text: a labelled pipeline check, never a model result). No
  replay arm (no stored plan responses exist for these briefs); a live model arm is an optional extension outside the
  pass and needs a new owner cap.
- **Comparison** per pair (original, paraphrase): exact for tempo, metre, section count and section names; key by
  tonic pitch class and mode; length within one bar; genre by catalog id. Verdict `same` or `flip`.
- **Target check** per field the brief states (`stated_in_text`; a genre hint counts as stated when its word is in the
  text): `match`, `silent_default` (the plan took the value a neutral probe text "A song." gets, and no announcement
  names the field) or `miss`.
- **Report** `mg.r6.brief_robustness/1`: arms, probe defaults, sha256 of the paraphrase set, totals per field and per
  template, one row per paraphrase and arm. Deterministic bytes.
- **Self-test** (`selftest.json`): template `syn_tempo_words` has its tempo form ignored (the tempo falls back to 120)
  in a perfect extraction built from the frozen targets; the comparison must report tempo flips on exactly the listed
  paraphrases, none in a control run, and the self-test must catch a comparator that ignores tempo and an unlabelled
  mock row.

```
python -I scripts/experiments/validity.py robustness run --ws <midigenesis_ws> --out <report.json> --work <dir> \
       [--briefs main-01,main-08] [--mock-briefs main-01]
python -I scripts/experiments/validity.py robustness check-report <report.json>
python -I scripts/experiments/validity.py robustness self-test
```

CTests: `governance.r6_brief_robustness_selftest`, `cli.r6_brief_robustness` (robustness_cli.cmake: main-01 and
main-08 offline, main-01 mock, run twice for byte identity, then the report check). The full 24 x 11 run is E42's
(MG-799) registered run on the evidence build.
