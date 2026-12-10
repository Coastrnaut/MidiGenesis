# Contract: findings (MG-1054)

## Library (include/midigenesis/analysis/findings.h, namespace mg::analysis)

- `inline constexpr const char* kFindingsSchema = "midigenesis.findings/1";`
- `enum class FindingSeverity { Hard, Advisory };` names `hard`, `advisory`.
- `enum class FindingStatus { Met, Violated, Ambiguous, NotEstimable, NotStated };` names `met`, `violated`,
  `ambiguous`, `not_estimable`, `not_stated`.
- `struct FindingLocation`, `struct Finding` (data-model.md); `std::string locationText(const FindingLocation&)`.
- `FindingLocation locateNotes(const Composition&, int track, std::vector<StableId>, Tick start, Tick end)`.
- `struct FindingRequest`; `FindingRequest findingRequestFromBrief(const AdherenceBrief&)`.
- `std::vector<Finding> actualEventFindings(const FindingRequest&, const Composition&)` - fixed check order key,
  tempo, metre, register/role, form, pitch; inside a check: track, start tick, note id; cap 100 per code then
  `findings.truncated`.
- `Json findingsJson(const std::vector<Finding>&)` - `{schema, counts{hard, advisory, met, violated, ambiguous,
  not_estimable, not_stated}, findings[...]}`; each finding `{code, severity, status, requested, actual, evidence,
  confidence?, location{track, track_name, role, position, start_tick, end_tick, section, note_ids, text}, message,
  ...extra}`; keys sorted (Json object order).

## brief_adherence.h additions

- `struct RoleRange { TrackRole role; int low; int high; };`
- `AdherenceBrief` + `std::vector<RoleRange> roleRanges; std::string chromaticism = "none";`
- `SectionRequest` + `bool silent = false;` (brief section field `silent`).
- `struct KeyVerdict {...}; KeyVerdict keyVerdictNotesOnly(const KeySignature& target, const Composition& c);`

## Brief JSON (midigenesis.brief/1, additive)

| Field | Type | Errors |
|---|---|---|
| `role_ranges` | array of `{role, low, high}` | type: not array/object/int; value: unknown role, outside 0..127, low > high, unknown key in an entry |
| `chromaticism` | `none` / `passing` / `free` | type: not string; value: other text |
| `sections[].silent` | boolean | type |

## Instrument key field (FR-006)

`score_vs_plan.key` gains `status` (met, violated, ambiguous, not_estimable), `reason` (empty, empty, flat_distribution,
tie, third_poor) and `tied_keys` (array, empty unless tied); `pass` is true only for `met`; `rule` becomes
`tonic_and_mode` (major/minor family) or `tonic_and_pitch_class_set` (other modes). Other fields unchanged.

## Finding codes

key.mismatch, tempo.mismatch, metre.mismatch, register.out_of_range, register.outside_default, role.channel,
role.missing, form.truncated, form.extra_bars, form.required_role_missing, pitch.out_of_key, pitch.chromatic_passing,
pitch.excluded_class, findings.truncated.
