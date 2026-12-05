# Contract: reference theory checker (MG-728)

Frozen with the reference when MG-728 closes. Successors (MG-736, MG-742, MG-753, E51) call it; they never import its
internals.

## Commands

- `python -I tests/r6/theory/reference/theory_reference.py check NOTES.json [--profile kk|temperley|as]`
  writes one `mg.theory.reference_result/1` object (sorted keys, LF) to stdout. Exit codes from the R6-061 table: 0 ok; 2 usage; 3 io (unreadable
  file); 5 validation (note list not `mg.theory.notes/1` or a field missing; the field is named on stderr).
- `python -I tests/r6/theory/reference/test_theory_reference.py selftest` -> `theory reference selftest: OK`
- `python -I tests/r6/theory/reference/test_theory_reference.py dev` -> `theory reference: OK`
- `python -I tests/r6/theory/reference/test_theory_reference.py frozen` -> `theory reference frozen: OK`
  Any failure prints `FAIL ...` lines and exits 1.

## Result object

```json
{"schema": "mg.theory.reference_result/1", "passage_id": "we-3a", "definitions_sha256": "<frozen hash>",
 "profile": "kk",
 "findings": [{"schema": "mg.theory.finding/1", "rule_id": "vl.parallel_fifths", "subtype": null,
               "definitions_sha256": "<frozen hash>", "tracks": [0, 1], "voices": ["U", "L"], "bar": 1, "beat": 3.0,
               "tick": 960, "severity": "warning",
               "evidence": {"from": {"tick": 0, "pitches": [74, 67]}, "to": {"tick": 960, "pitches": [76, 69]},
                            "intervals_semitones": [7, 7], "motion": "parallel"},
               "label_source": "checker"}],
 "not_applicable": [{"rule_id": "cad.type", "tick": null, "reason": "no_chord_map"}]}
```

## Evidence per rule

| rule | evidence |
|---|---|
| vl.parallel_fifths, vl.parallel_octaves_unisons | from {tick, pitches [upper, lower]}, to {...}, intervals_semitones [abs h1, abs h2], motion `parallel` |
| vl.hidden_outer | from, to, intervals_semitones, motion `similar`, motions [d_u, d_l] |
| vl.voice_crossing, vl.spacing_upper | run [first tick, last tick], pitches_first, pitches_last |
| vl.range | pitch, low, high |
| vl.unresolved_leading_tone, vl.unresolved_seventh | key, pitch (the LT or seventh), resolution pitch or null, chords [ending roman, starting roman] |
| cad.type | key, penultimate, final, bass [pen, fin], top, iac_reason (sorted), none_reason |
| key.estimate | see data-model.md, Key evidence |

## Matching and scoring (dev mode, used by E51 as well)

Two findings match when rule_id, subtype, voices and tick are equal, and for `cad.type` also iac_reason and
none_reason. Rule passages: findings of each `expected` rule equal the expected list (as a multiset), no finding of any
`expected_absent` rule, and the rule-level not-applicable set equals `rules_not_applicable`. Worked examples: findings
of every rule except `key.estimate` equal `expected`. Key and contradiction passages: one `key.estimate` over all
voices; its correctness by definitions section 12 is counted per profile and reported (not a pass condition).

## Not applicable

Rule level (`tick: null`): `no_chord_map` (chords empty) and `no_key` (key null) for vl.unresolved_leading_tone,
vl.unresolved_seventh and cad.type; `no_phrase_end` for cad.type; `no_upper_pair` for
vl.spacing_upper with fewer than three voices. Location level (`tick` set): `unknown_chord` for a
boundary or phrase end that touches an unknown span.
