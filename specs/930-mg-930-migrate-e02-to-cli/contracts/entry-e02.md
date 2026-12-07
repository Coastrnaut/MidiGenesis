# Contract: `mg_evidence entry` for E02 (MG-930; shared command shape for MG-930..934)

MG-906 envelope (`--json`, schema `mg.evidence.cli/1`) and exit table: 0 done, 2 usage, 3 io, 5 validation,
7 refused.

| command | arguments | result schema | exits |
|---|---|---|---|
| `entry describe` | `--entry E02` | mg.entry.describe/1 | 0, 2 (unknown entry) |
| `entry analyze` | `--entry E02 --run DIR [--test-overrides FILE]` | the entry's result object (as result.json) | 0 (result written, any outcome), 2, 3 (run folder missing), 5 (steps.json malformed, unknown override name), 7 (recorded-input refusal, overrides in registered mode) |

Refusal codes (exit 7; the analysis also appends the MG-909 technical-failure attempt line through the run's attempts
log and writes no result.json):

- `recorded.no_manifest`, `recorded.unlisted`, `recorded.other_run`, `recorded.missing`, `recorded.hash_mismatch`
  (checked in that order, MG-909 FR-010)
- `entry.refused.overrides_registered`

## Keys read from studio output (condition 9 list for E02)

| step | keys |
|---|---|
| cards (`metrics card --all`) | `cards[].id`, `cards[].family`, `cards[].definition.units` |
| compile (`reproduce`) | envelope `ok`, exit code |
| snapshot | exit code (file written) |
| form (`analyze form-score`) | `boundaries`, `labels`, `count_ok`, `order_ok`, `score` |
| adherence | `realised_key.key`, `score_vs_plan.tempo.pass`, `score_vs_plan.metre.pass`, `score_vs_plan.sections.pass` |
| metrics | `values.*` (numeric only) |
| swap (`lab perturb --kind swap`) | `status`, `out`, `sha256` |
| ablate (`mgl ablate`, recorded before realisation) | `status`, `kind`, `sections_before`, `sections_after`, `out`, `sha256` |

## Describe output (E02)

`constants`: N_SEEDS 5, ABLATIONS [flat, theme, register], MARGIN 0.05, CONTROLS, REPETITION, CHECKS,
HALF_KERNEL 2, THRESHOLD_SD 0.0, MIN_BARS 2, SAME_LABEL 0.95, STRATA, MDE_BOUND 5.0, RT_C15_1_THRESHOLD 0.6,
RT_C17_1_THRESHOLD 0.1, MDE_PREREGISTERED {family 0.55, round 0.83}, MAX_UNITS null (overridable);
`methods`: wilcoxon_signed_rank_exact, sign_test, hodges_lehmann, percentile_bootstrap, tost_paired,
auc_mann_whitney, holm; `deviations`: the three method notes, verbatim.
