# Data model: MG-1149 NE5' b

Field names here are the names NE5' reads and writes (contracts give file layouts). Rule references are q10-rule-v2.

## Song case (input)

One initiated song: `song_id`, `arm` (`GEN` or `P+`), the raw records below and the exported SMF. Missing export,
result file or required log → Q10 = 0, record failure (§3).

## Raw records (input, §4)

| Record | Fields | Validation |
|---|---|---|
| Accepted answer | `window`, `request_id`, `attempt`, `bytes` (base64 or file ref), `response_sha256`, `accepted` | one accepted answer per window; sha256 of bytes = `response_sha256`; no duplicate `window` |
| Tool-result receipt | `result_id`, `tool`, `args_sha256`, `handler_digest`, `result_sha256`, `delivered_before_answer` (bool), `song_id`, `arm`, `revision`, `draft_state` (`current`/`rejected`/`stale`), `notes` | used only when the accepted answer selects it; rejected when other song, other arm, stale, rejected or not delivered before the answer |
| Wire `result` | `request_id`, `success`, `response_sha256`, `stop_reason`, `usage` | one per request; parseable; not duplicated |
| Run record | `run_label` (`real`/`mock`), `binary_identity`, `answer_source` per window (`provider`/`mock`) | label and identity must equal the run's facts; a mock answer in a `real` run is a false label |
| Initial snapshot | declared notes present before window 1 (with origin) | read as given |
| Declared transforms | per answer: transform list (kind, parameters, parent) | kinds only from the whitelist |
| Export rules | tick rounding, end tick E, role → track and channel map | applied to the rebuild |
| Supersession records | `note_id`, `superseded_by` or `deleted` | a superseded note never exported is not a failure |
| Sidecar (MG-1134) | per note: `note_id`, `origin`, `cause_ref` (answer or result id), `transform_chain`, `parent_note_id`, `multiplicity_index`, `state` (`current`/`superseded`), `binary_identity`, `run_label` | checked against the rebuild, never used to assign an origin |

## Rebuilt note (derived)

`tuple` (role, channel, track, on tick, off tick, pitch, velocity), `origin` ∈ {`model_direct`,
`model_selected_tool`, `deterministic_expansion`, `native_autonomous`, `silent_fallback`} or status `unattributed`,
`reason` (for unattributed: `no_match`, `rejected_draft`, `superseded_draft`, `multiplicity_exhausted`,
`undeclared_transform`, `undeclared_construct`, `foreign_song`, `foreign_arm`, `stale_revision`, `future_result`,
`missing_record`), `cause_ref`, `transform_chain`, `multiplicity_index`. Qualifying origins: the first three;
`deterministic_expansion` only with a qualifying root. A P+ song can reach only `model_direct` and
`deterministic_expansion`.

## Failure (derived)

| Stage | Kind | Class (§6) | Typical flag |
|---|---|---|---|
| record | `missing_record`, `truncated_record`, `duplicate_record`, `unparseable_record`, `wire_mismatch`, `false_label`, `false_identity`, `missing_wire` | instrument if `missing_wire`, or wire proves an intact answer (success + sha256), or `false_label`/`false_identity`; else ambiguous | - |
| rebuild | `multiset_differs`, `non_qualifying_origin` (with the note's origin/reason) | model | `product_defect`, `product_defect_exporter`, `product_defect_silent_fallback`, `product_defect_partial_export`, `route_configuration_defect` or none |
| sidecar | `wrong_cause`, `wrong_chain`, `cycle`, `missing_parent`, `superseded_record`, `missing_sidecar_record`, `truncated_sidecar_record`, `wrong_identity`, `wrong_label`, `wrong_multiplicity` | instrument | - |

## Song verdict (output)

`song_id`, `arm`, `q10` (0/1), `cause` ∈ {`none`, `model`, `instrument`, `ambiguous`}, `flags` (sorted set),
`failures` (list), `unattributed_count`, `origin_counts`, `endpoint_hash`, `frozen_record_sha256`, input sha256 values.
Invariant: `q10 = 1` iff `cause = none` iff `failures` is empty.

**Classification**: cause = `model` if any rebuild failure; else `instrument` if any instrument record failure or any
sidecar failure; else `ambiguous` if any record failure; else `none`. Every failure not deciding the class becomes a
flag (`instrument_flag` for record/sidecar failures under a model class; `ambiguous_flag` for an ambiguous record
failure under an instrument class). The sidecar is checked only for notes of windows that passed the record check and
whose rebuild matched (research.md R6). Exported notes in the declared tick range of a window with a record failure
(every window for a false run label or binary identity) are set aside from the rebuild comparison and origin check.

**Flag vocabulary** (maps the case file's flag column 1:1): `product_defect` ("product defect"),
`product_defect_exporter` ("product defect (exporter)"), `product_defect_silent_fallback` ("product defect (silent
fallback)"), `product_defect_partial_export` ("product defect (partial export)"), `route_configuration_defect` ("route
configuration defect"), `instrument_flag` ("instrument flag (reported; no no-go)").

## Set and set report (output)

Set file: cells (`cell_id`, `arm`, `case`, `role` pilot/main, `other_failing_checks`). Set report: per arm
`initiated`, counts of `none`, `model`, `instrument`, `ambiguous`, each flag, `unattributed_notes`; `pilot_verdict`
(`no-go` iff any pilot cell is instrument; else `go`); per main cell `sensitivity` (`excluded` iff Q10 is the only
failing check and cause ∈ {instrument, ambiguous}; else `stays_failure`; `not_failed` when Q10 = 1).

## Frozen version record

`schema` (`ne5.frozen_version.v1`), `endpoint_hash` (MG-1148 identity hash), `rule_file` + `rule_sha256`,
`cases_file` + `cases_sha256`, `frozen_utc`, `record_name`. Created once; never overwritten; a new binary or input
file needs a new record name. State: absent → frozen (by `freeze` only).

## Expectation file

Header line pins `source_sha256` of q10-cases-v2.md; one row per song, set or sensitivity id with expected `q10`,
`cause`, `flags` (or `verdict` / `membership` for sets). The planted swap file differs from it only in the classes of
Q10-R7-6d and Q10-R7-3a.
