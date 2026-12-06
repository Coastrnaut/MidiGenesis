# Data model: MG-716

## Extraction (per text, per arm)

| field | type | source |
|---|---|---|
| tempo | int BPM | `TEMPO` line of the generation plan |
| metre | "n/d" | `METER` line |
| key | {pc 0..11, mode major/minor} | `KEY <TONIC>_<MODE>` line |
| sections | [{name, bars}] | `SECTION <NAME> <n> BARS` lines, in order |
| section_count | int | len(sections) |
| length_bars | int | sum of section bars |
| genre | catalog id | `result.genre.used` |
| plan_source | string | `result.plan.source` |
| exit_code, error_code | int, string | envelope; non-zero exit = parse failure |

## Pair record

`id` (paraphrase id), `brief_id`, `arm` (`offline` or `mock`), `label` (= arm), `is_model_result` (always false),
`templates` (ids), `fields`: per field `{original, paraphrase, target, stated, verdict: same|flip,
target_check: match|silent_default|miss|not_stated}`, `parse_failure` (null or error code).

Validation: `label` equals `arm`; `arm` in {offline, mock}; mock rows `is_model_result` false and provider `is_mock`
true; ids unique; rows sorted by id.

## Report `mg.r6.brief_robustness/1`

`schema`, `arms` {offline|mock: {label, is_model_result, texts, parse_failures, note}}, `defaults` {field: value},
`paraphrase_set` {dir, files_sha256}, `totals` {field: {flips, silent_defaults, misses}}, `templates` {id: {pairs,
flips}}, `pairs` [...]. Deterministic bytes.

## Self-test fixture `tests/r6/metamorphic/plan_path/selftest.json`

`schema` `mg.r6.brief_robustness.selftest/1`, `planted_template`, `planted_tempo`, `expected_tempo_flips` (sorted ids).
