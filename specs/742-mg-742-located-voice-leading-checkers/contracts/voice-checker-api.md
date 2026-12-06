# Contract: voice-leading checker API (MG-742)

Header `include/midigenesis/theory/checkers.h`, namespace `mg::theory`. Qt-free, no I/O, deterministic. Consumers:
MG-745 (semantic merge check), the theory CLI feature, E51.

## Functions

```cpp
Result<VoicedPassage> voicedPassageFromNotes(const Json& notesList);              // mg.theory.notes/1
Result<VoicedPassage> voicedPassageFromComposition(const Composition& c, std::vector<int> trackOrder = {});
Result<VoiceCheckReport> checkVoiceLeading(const VoicedPassage& p, const VoiceCheckOptions& o = {}); // definitions
VoiceCheckReport checkVoiceLeadingMetric(const Composition& c);                   // metric.voice/1
Json findingToJson(const Finding& f);
Json reportToJson(const VoiceCheckReport& r);                                     // sorted keys
```

`VoiceCheckOptions`: `rules` (subset of the eight rule ids; default all).

## Rule ids

`vl.parallel_fifths`, `vl.parallel_octaves_unisons`, `vl.hidden_outer`, `vl.voice_crossing`, `vl.spacing_upper`,
`vl.range`, `vl.unresolved_leading_tone`, `vl.unresolved_seventh`.

## Finding JSON

Exactly the definitions section 15 object; `definitions_sha256` = `c89e75d8ad9bfc4b3fac3832c6d2a9055f0bce514c21495b20d8357051a6a9a8`;
`label_source` = `checker`; `evidence.reading` = `definitions` or `metric.voice/1`; `evidence.preprocess` = `none`;
`evidence.scope` = `convention` | `sourced` for passages declared `pop` (the `convention` class is never a product
verdict, spec C2); `evidence.reading_d1` = `onset_count` for `vl.voice_crossing` (spec C3); other evidence fields as the
MG-728 contract's "Evidence per rule" table.

## Report JSON

```json
{"schema": "mg.theory.voice_report/1", "reading": "definitions", "passage_id": "...",
 "definitions_sha256": "c89e75d8...", "findings": [ ... ],
 "not_applicable": [{"rule_id": "vl.spacing_upper", "tick": null, "reason": "no_upper_pair"}],
 "observations": {}}
```

Metric reading: `"reading": "metric.voice/1"`, `observations` = `{"voice.parallel_perfect_rate": n, "voice.crossing_rate":
n, "voice.spacing_wide_rate": n, "voice.unresolved_tendency": n}`.

## Refusals

`theory.voice_not_monophonic` (voice named), `theory.notes_invalid` (field named). No exit codes: this is a library
API; a later CLI maps refusals to the R6-061 validation exit 5.
