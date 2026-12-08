# Contract: `mg_evidence entry` for E51, E48 and E49 (MG-940)

Command shape, envelope and exits as the shared M1 contract (specs/930-mg-930-migrate-e02-to-cli/contracts/entry-e02.md):
MG-906 envelope (`--json`, schema `mg.evidence.cli/1`); exits 0 done, 2 usage, 3 io, 5 validation, 7 refused.

| command | arguments | result | exits |
|---|---|---|---|
| `entry describe` | `--entry E51\|E48\|E49` | mg.entry.describe/1 | 0, 2 |
| `entry analyze` | `--entry Exx --run DIR [--test-overrides FILE]` | the entry's result object (as result.json) plus its run files | 0 (any outcome), 2, 3, 5 (malformed steps.json, unknown override, missing required key), 7 (recorded-input refusal, overrides in registered mode) |
| `entry step` | `--entry E48 --step stage1 --run DIR` | `<run>/stage1.json` {passes, recall, false_flag, not_checkable, verdicts} | as analyze |

Refusal codes: `recorded.no_manifest`, `recorded.unlisted`, `recorded.other_run`, `recorded.missing`,
`recorded.hash_mismatch` (in that order), `entry.refused.overrides_registered`. A missing required key gives exit 5
with `entry.validation.missing_key` naming the key and the recorded file.

## Run files written (byte-identical to the old scripts)

| entry | files |
|---|---|
| E51 | result.json, per-rule.json (NaN as null), disagreements.json |
| E48 | result.json, statement-verdicts.json |
| E49 | result.json, calls.json, counterexamples.json |

## steps.json additions (schema mg.entry.steps/1)

- E51: `root`, `help_call`, `generate_call` (call number, test split only; the dev split is read from the repository),
  `passages` [{passage_id, voice_call, cad_call, reference {path, sha256}}], `songs` [{unit, export_call, check_call,
  reference, notes}]. Step `passages` answers {bad_groups, source, passages [{passage_id, notes, mgl, voice, cad}]}.
- E48: `root`, `help_call`, `statements` [{id, call}], `stored` {items, reason, calls [{item, call}]} or null when stage
  2 is not described, `mock` [{arm, song, call}], `critic` [{song, run_call, check_call}], `consistency` [{song,
  call}]. Steps `set`, `stage1`, `texts` and `critic` answer the step list's call-plan questions.
- E49: `no_binaries`, `help_call`, `seed_documents` (short paths), `sequence` [{kind: fuzz {call, arm, mode, seed,
  document} | short {arm, total, calls} | roundtrip {call, document, short}}] in call order.

(Wording note, MG-940 implement: the shapes above are the implemented ones; no FR or SC id changed.)

## Keys read from studio output (condition 9 list; condition 10 class from the emitter)

The implementing agent confirms each src file:line at the merge-base and fills the census in the report. R = required
(exit 5 when missing), O = optional (old default kept).

| entry | call | keys | class |
|---|---|---|---|
| all | `--help` | `result.commands[].id` | R (src/cli/studio_core.cpp catalog writer) |
| E51 | `theory fixtures generate` | `result.groups.<g>.sha256`, `result.files` | R (src/cli/studio_theory_fixtures.cpp output schema lines 213-218) |
| E51 | `theory check` | `result.families.voice.findings`, `.error`; `result.families.cadence.chord_map.findings`, `.not_applicable[].tick`, `.error`; finding `rule_id`, `subtype`, `voices`, `tick`, `evidence.iac_reason`, `evidence.none_reason` | families present per requested rule: O by rule set (old default: family refused); `evidence.iac_reason`/`none_reason` O (cad.type only; old defaults `[]`/None) — lines to cite in src/cli/studio_theory.cpp |
| E51 | `theory export-notes` | exit code, output file | R |
| E48 | `critique check` | `ok`, `error.code`, `result.matches[].label`, `.fact_id` | `matches`, `label` R on success; `fact_id` R (always written, null for a not-checkable part: src/orchestration/critique_check_match.cpp:117; confirmed at implement) |
| E48 | `critique run` | `result.report.findings[].value`, `.metric`, `.bar`, `.bars` | R (every finding writes id, metric, bar, bars, value: src/orchestration/agent_findings.cpp:86-92; confirmed at implement); a null or zero bar keeps the old `or 1` |
| E48 | `critique consistency` | `result.totals.unchanged`, `.flips`, `result.repeat_identity.identical`, `result.pairs` | R (src/cli/studio_critique_consistency.cpp:91-97) |
| E49 | `mgl fuzz` | `result.cases`, `result.finding_list[].index`, `.stage`, `.kind` | R (src/cli/studio_mgl.cpp:380-382 schema) |
| E49 | `mgl fuzz` | `valid`, `invalid`, `production_coverage`, `alternative_coverage` | O: grammar/uniform branch only (src/cli/studio_mgl.cpp:201-206); default: absent from summary |
| E49 | `mgl fuzz` | `parsed`, `compiled`, `refused` | O: bytes branch only (src/cli/studio_mgl.cpp:178-180); default: absent from summary |
| E49 | `mgl roundtrip` | `result.properties[].id`, `.outcome`, `.reason` | R (src/cli/studio_mgl.cpp:392-393 schema) |

## Describe output

- E51 `constants`: RULES (9), VOICE_RULES (8), SPLIT "test" (overridable), PASS 0.90 (overridable), SONGS main-01..24
  (overridable), SONG_DIR, SONG_SEEDS [20261203, 20261204, 20261205] (overridable), RESAMPLES 10000 (overridable),
  BOOT_SEED 20261203, LIMIT null (overridable); `methods`: wilson, cluster_bootstrap_ci (cohen_kappa, local formula).
- E48 `constants`: SET_DIR, STORED_DIR, FACT_MAP, SONG_DIR, SONGS (not overridable: a set LIMIT selects SONGS[:2], as the old script), SEEDS (5), RECALL_BAR 0.9,
  FALSE_FLAG_BAR 0.02, MOCK_FACTS 5, MOCK_SHIFT 0.25, LIMIT null (overridable), FLAGGED; `methods`: none (proportions).
- E49 `constants`: TARGET 20000 (overridable), SEED0 20261203, MAX_CASES_PER_CALL 5000 (overridable), MAX_CALLS 2000,
  TIMEOUT 3600, SONGS, ROUND5, CLASS, FAILING, PREDICATE, UNMEASURED; `methods`: rule_of_three; `deviations`: the four
  method notes, verbatim.
