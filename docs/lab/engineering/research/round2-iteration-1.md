# Round-2 research iteration 1 (MG-290)

> **Scope and honesty statement.** Tuning set only (30 original prompts P001..P030 x seeds 2026, 7, 99). The sealed
> holdout was not read and no human data exists or was used. Every number below is a registered conformance metric
> on generated pieces; none is a measure of musical quality or of what listeners hear. Results are exploratory.

Backlog and measurements: [round2-backlog.json](../../../../tools/repo_check/data/research/round2-backlog.json), checked by `python -I
scripts/research_backlog.py check` (CTest `governance.research_backlog`; negative cases
`governance.research_backlog_negative`). The checker recomputes every "after" number below from the committed
reports and every "before" number from the same reports at revision `db37450` (the pre-fix state recorded by MG-286
and MG-287).

## 1. Source review

The register entries the MG-286/MG-287 findings rely on were re-read: S033 and S063 (what evaluation should
target), S041 and S042 (metrics and model scores are not listener quality), S087 (tuning results stay exploratory),
S119 (known-groups reasoning), S004 and S005 (implication-realization: reversal after large intervals, the basis of
gap fill and leap recovery). One source was added after verifying its Crossref record:

- **S120** von Hippel and Huron (2000), *Why Do Skips Precede Reversals? The Effect of Tessitura on Melodic
  Structure*, Music Perception 18(1):59-85. Bibliographic record only. It is used as a **competing explanation**
  for the MG-287 result that seeded pitch shuffles raise gap fill and leap recovery: inside a fixed register, any
  pitch order tends to move back after a large leap, so a high rate need not indicate melodic shaping.

## 2. Change made (in scope)

**RB-001, inline form strings.** `gen::formTemplate` now resolves an inline `label:bars,...` list through
`gen::parseForm`; template names never contain `:` (checked over the catalogue), so named templates resolve exactly
as before. The round-1 planner, which calls `formTemplate(preset.form)`, now plans every catalogue preset. Test:
`core.planner_inline_forms` (Qt-free), red before the fix (44 failures:
`.autonomy/evidence/MG-290/red-phase-build.log`), green after. Historical fixtures unchanged: regression library,
round-1 baseline, metric baseline, and the arrangement/song/genre-profile unit tests all pass without re-pinning.

## 3. Before and after (tuning set, same configuration: budget 24, 10 000 bootstrap resamples)

Cells: 360 before and after. Failed cells: before A0 12, A1 12, A2 12, A3 0 (36 form-lookup failures); after A0 0,
A1 3, A2 3, A3 0 (0 form-lookup failures; the 6 remaining failures are a different defect, RB-013).

| Comparison | Outcome | Pairs before -> after | Mean diff before -> after | r before -> after | p before -> after | Holm |
|---|---|---|---|---|---|---|
| A1 vs A0 | O3 (primary) | 78 -> 87 | -0.146 -> -0.152 | -0.999 -> -0.920 | 1.3e-23 -> 4.3e-18 | rejected -> rejected |
| A1 vs A0 | O4 | 78 -> 87 | +0.238 -> +0.205 | +0.875 -> +0.758 | 4.4e-14 -> 4.0e-11 | exploratory |
| A1 vs A0 | O5 | 78 -> 84 | +0.034 -> +0.030 | +0.747 -> +0.677 | 6.5e-10 -> 1.2e-8 | exploratory |
| A2 vs A1 | O3 (primary) | 78 -> 87 | +0.016 -> +0.014 | +0.020 -> -0.088 | 0.91 -> 0.57 | not rejected -> not rejected |
| A2 vs A1 | O4 | 78 -> 87 | +0.023 -> +0.019 | +0.607 -> +0.453 | 4.4e-4 -> 6.0e-3 | exploratory |
| A2 vs A1 | O5 | 78 -> 84 | -0.021 -> -0.020 | -0.946 -> -0.950 | 1.9e-11 -> 4.6e-12 | exploratory |
| A3 vs A1 | O3 (primary) | 78 -> 87 | +0.138 -> +0.152 | +0.958 -> +0.930 | 1.0e-18 -> 1.1e-18 | rejected -> rejected |
| A3 vs A1 | O4 | 78 -> 87 | -0.238 -> -0.222 | -0.873 -> -0.854 | 5.3e-14 -> 1.3e-14 | exploratory |
| A3 vs A1 | O5 | 78 -> 84 | -0.031 -> -0.033 | -0.673 -> -0.676 | 4.9e-8 -> 1.2e-8 | exploratory |

O1 and O2 remain unknown for every A1/A2 piece (90 pairs excluded; O1 Holm cells not run) because the chord-map
defect (RB-002) is untouched.

Validity study (re-run; only the rank-stability section reads the benchmark): invariance, known-groups and gaming
results are unchanged (same 36 reference pieces). Failure count stays 11, but **which** rankings are unstable
changed:

| Outcome | Cases | Bootstrap agreement before -> after | Seed agreement before -> after |
|---|---|---|---|
| O1 | 78 -> 90 | 0.51 -> 0.55 | -0.33 -> -0.33 |
| O2 | 78 -> 90 | 1.00 -> 1.00 | 0.00 -> 0.00 |
| O3 | 78 -> 87 | 0.93 -> **0.51** | 1.00 -> 0.56 |
| O4 | 78 -> 87 | 0.55 -> **0.81** | 0.78 -> 1.00 |
| O5 | 78 -> 84 | 0.78 -> 0.49 | -0.11 -> -0.11 |

## 4. Claims and counterevidence

1. **Claim:** the inline-form failure was a resolver defect, and fixing it changes no historical output.
   *Evidence:* red/green test; unchanged regression, baseline and unit fixtures; 0 form-lookup failures.
   *Counterevidence/limits:* the fix widens a public resolver; a caller that relied on inline strings failing now
   gets a plan.
2. **Claim:** the A1-below-A0 direction on O3 (opposite to H2) is not an artefact of the missing prompts.
   *Evidence:* with 9 more pairs the mean difference is essentially unchanged (-0.146 -> -0.152) and Holm still
   rejects. *Counterevidence:* tuning data are exploratory (S087); O3 is unknown on all reference pieces, so its
   validity is not established (RB-004); A0 is the engine O3 was partly designed around.
3. **Claim:** MG-287's statement "only the O3 ranking is stable" does not survive the added prompts.
   *Evidence:* O3 bootstrap agreement 0.93 -> 0.51 and O4 0.55 -> 0.81. *Counterevidence:* the change may reflect
   the particular added presets rather than near-ties; both versions are exploratory. Reading: full four-arm
   orderings are fragile whenever two arms are near-tied (A1/A2 on O3, p = 0.57); RB-010 proposes pairwise stability.
4. **Claim:** gap fill and leap recovery should not be read as melodic shaping until corrected for register.
   *Evidence:* MG-287 known-groups failures (shuffles score higher). *Counterevidence:* the reference melodies may
   have few leaps; the implication-realization literature (S004, S005) supports reversal as a listener expectation,
   so the principle may hold while this operationalisation does not. S120 gives the register (regression)
   explanation; it is bibliographic only.

## 5. New findings exposed by the fix

- **P010 (RB-013, reported):** the chorale preset now plans, but the MGL compiler refuses its `choir` program on a
  chords track ("instrument 'choir' is a other instrument but the track role is chords") for A1/A2 on all seeds;
  A0 and A3 accept it. Needs `src/mgl` (instrument check or legacy migration); off limits here.
- **P005 (RB-014, open):** A1/A2 pieces have gap fill unknown and phrase development 0; A0 values are known. The
  same absence of melodic content is excluded on O5 but counted as 0 on O4.

## 6. Reported, not fixed

- **RB-002 chord map on the MGL path.** `ai::planFromConstraints` never fills `PlanSection::harmony`, and the legacy
  migration (`src/mgl/format.cpp`) only converts harmony strings that exist. A fix needs the planner (`src/ai`) to
  emit preset progressions or the migration/compiler (`src/mgl`) to synthesise a harmony block. A benchmark-side
  injection was rejected because it would change what A1/A2 measure.
- **RB-013** as above.

## 7. Next experiments (from the backlog, in priority order)

P1: chord map (RB-002) then O1 on the tuning set; MGL instrument check (RB-013); per-section planned-versus-realised
energy for A0/A2 (RB-003); an O3 known-groups test with annotated reference pieces and section permutation (RB-004).
P2: register-matched null for gap fill and leap recovery (RB-005, RB-006); a fitness without gap fill and a gaming
probe of the full fitness (RB-007, RB-009); a phrase minimum for phrase development fixed before the run (RB-008).
P3: pairwise rank stability (RB-010); P005 melody inspection (RB-014). Owner-blocked: human study (RB-011),
real-model arms and A4 (RB-012).

## 8. Reproduce

```powershell
cmake --build --preset windows-msvc-release -j 16
build\windows-msvc\Release\mg_core_tests.exe compare_tool run --repo . --out docs\lab\engineering\benchmarks\round2-comparative-tuning.json
build\windows-msvc\Release\mg_core_tests.exe validity_tool run . --out docs\lab\engineering\metrics-studies\validity-study.json
python -I scripts/research_backlog.py extract --before db37450
python -I scripts/research_backlog.py check
ctest --preset windows-msvc-release -R "core.planner_inline_forms|benchmark.comparative_report|metrics.validity_report|governance.research"
```

Wall-time figures of the re-run are not recorded as results (single machine, not deterministic).
