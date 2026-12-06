# Contract: voice-leading checker API (MG-742)

Header `include/midigenesis/theory/checkers.h`, namespace `mg::theory`. Qt-free, no I/O, deterministic. Consumers:
MG-745 (semantic merge check), the theory CLI feature, E51 (MG-808).

## Functions

```cpp
Result<VoicedPassage> voicedPassageFromNotes(const Json& notesList, std::string texture = {});   // mg.theory.notes/1
Result<VoicedPassage> voicedPassageFromComposition(const Composition& c, std::vector<int> trackOrder = {});
Result<VoiceCheckReport> checkVoiceLeading(const VoicedPassage& p, const VoiceCheckOptions& o = {}); // definitions
MetricReport checkVoiceLeadingMetric(const Composition& c);                       // metric.voice/1
Json findingToJson(const Finding& f);
Json metricFindingToJson(const MetricFinding& f);
Json reportToJson(const VoiceCheckReport& r);                                     // sorted keys
Json reportToJson(const MetricReport& r);
```

`VoiceCheckOptions`: `rules` (subset of the eight rule ids; default all).

## Rule ids

Definitions reading: `vl.parallel_fifths`, `vl.parallel_octaves_unisons`, `vl.hidden_outer`, `vl.voice_crossing`,
`vl.spacing_upper`, `vl.range`, `vl.unresolved_leading_tone`, `vl.unresolved_seventh`.

Metric reading (never `vl.*`): `metric.voice.parallel_fifths`, `metric.voice.parallel_octaves_unisons`,
`metric.voice.crossing`, `metric.voice.spacing_wide`, `metric.voice.unresolved_leading_tone`,
`metric.voice.unresolved_seventh`.

## Finding JSON

Definitions: exactly the definitions section 15 object; `definitions_sha256` =
`c89e75d8ad9bfc4b3fac3832c6d2a9055f0bce514c21495b20d8357051a6a9a8`; `label_source` = `checker`; evidence: the MG-728
contract's "Evidence per rule" fields plus `reading` = `definitions`, `preprocess` = `none`, `scope` = `sourced` |
`convention`, `kind` = `verdict` | `observation` (in a `pop` passage every spacing, crossing and leading-tone finding is
`convention`/`observation`), `reading_d1` = `onset_count` (crossing), `possible_appoggiatura` (leading tone, seventh).

Metric: `{"schema": "mg.theory.metric_finding/1", "rule_id": "metric.voice.crossing", "metric": "voice.crossing_rate",
"tracks": [..], "voices": [..], "bar": 1, "beat": 1.0, "tick": 0, "evidence": {"reading": "metric.voice/1", "scope":
"metric", "kind": "observation", "witness": {...}}, "label_source": "checker"}`.

**Consumer rule (spec C2)**: `scope` `convention` and `metric` findings are observations; consumers drop or segregate
them and never present them as verdicts.

## Report JSON

```json
{"schema": "mg.theory.voice_report/1", "reading": "definitions", "passage_id": "...",
 "definitions_sha256": "c89e75d8...", "findings": [ ... ],
 "not_applicable": [{"rule_id": "vl.spacing_upper", "tick": null, "reason": "no_upper_pair"},
                    {"rule_id": "vl.parallel_fifths", "tick": null, "reason": "input_out_of_scope", "cause": "short_gap"}]}
```

Metric reading: `{"schema": "mg.theory.metric_report/1", "reading": "metric.voice/1", "findings": [...],
"observations": {"voice.parallel_perfect_rate": n, "voice.crossing_rate": n, "voice.spacing_wide_rate": n,
"voice.unresolved_tendency": n}}`.

## Refusals

`theory.voice_not_monophonic` (voice named), `theory.notes_invalid` (field named). No exit codes: this is a library
API; a later CLI maps refusals to the R6-061 validation exit 5.

## Scoring (tests)

The shared exact-multiset scoring rule of MG-728 `contracts/reference-cli.md`, section "Shared exact-multiset scoring
rule" (commit `481d4333`).
