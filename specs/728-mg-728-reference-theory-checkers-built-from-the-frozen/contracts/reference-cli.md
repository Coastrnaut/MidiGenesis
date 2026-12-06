# Contract: reference theory checker (MG-728)

Frozen with the reference when MG-728 closes. Successors (MG-736, MG-742, MG-753, E51) call the `check` command only.
Independence rule (red-team B5): the product checker features and their agents never open
`scripts/experiments/theory_reference/**` (the reference's directory; tests/r6/theory/reference/** before the move of
protocol section 11) or the protocol's reading-decisions and adjudication sections, and record this in their
specs; the MG-728 author writes none of them. They read this contract and the frozen definitions only.

## Commands

- `python -I scripts/experiments/theory_reference/theory_reference.py check NOTES.json [--profile kk|temperley|as]`
  writes one `mg.theory.reference_result/1` object (sorted keys, LF) to stdout. Exit codes from the R6-061 table: 0 ok;
  1 internal error (a bug in the reference, never a verdict); 2 usage; 3 io (unreadable file); 5 validation (the field
  is named on stderr): not JSON; schema not `mg.theory.notes/1`; ppq not 480; meter not [4, 4]; no voice; a missing or
  mistyped field; tick < 0; dur <= 0; pitch outside 0..127; notes of a voice unsorted or overlapping; duplicate voice
  names; range low > high; chord spans unsorted or overlapping; a phrase end that is not a chord-span onset; key mode
  other than major or minor.
- `python -I scripts/experiments/theory_reference/test_theory_reference.py selftest` -> `theory reference selftest: OK`
- `python -I scripts/experiments/theory_reference/test_theory_reference.py dev` -> `theory reference: OK`
- `python -I scripts/experiments/theory_reference/test_theory_reference.py frozen` -> `theory reference frozen: OK`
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
| key.estimate | see data-model.md, Key evidence; `as` results carry `profile_status: unverified` and are never presented as published values; the chord map is never an input |

## Matching and scoring (dev mode, used by E51 as well)

Two findings match when rule_id, subtype, voices and tick are equal, and for `cad.type` also iac_reason and
none_reason. Rule passages: findings of each `expected` rule equal the expected list (as a multiset), no finding of any
`expected_absent` rule, and the rule-level not-applicable dict `{rule: reason}` equals `rules_not_applicable`. A rule
present in `expected` is scored by `expected` only; `expected_absent` applies to the rules not in `expected` (the 12
cadence hard negatives list cad.type in both). Pass = 0 mismatches outside the known-label-defects list (by passage id,
each with its deciding definitions sentence and an adjudication row in the protocol). Worked examples: findings
of every rule except `key.estimate` equal `expected`. Key and contradiction passages: one `key.estimate` over all
voices; its correctness by definitions section 12 is counted per profile and reported (not a pass condition).

## Reference maintenance rule (MG-742 red team M7 part b)

- The people who maintain the reference checkers do not edit the product checker sources: src/theory/checkers_voice.cpp
  and its cadence, harmony and key counterparts under src/theory/, or any other product checker. Product checker
  maintainers do not edit scripts/experiments/theory_reference/** (rule B5 above).
- Every reference fix is versioned. The frozen set at MG-728 close is reference version 1, identified by the set hash
  in theory-reference-protocol.md. A fix is a new MG id with a new protocol entry that bumps the version (v2, v3, ...),
  records the new set hash, and logs the change: the quoted definitions sentence, the rule, the files and the reason.
  Earlier versions stay recorded. E51 names the reference version it used, and the v1 agreement remains the
  pre-registered result (FR-011).

## Shared exact-multiset scoring rule (lead decision 2026-12-05, reversible)

The scoring rule MG-728 (red-team B4), MG-742 (B1) and MG-753 (M5) all use. Product checker features cite it from this
contract (B5) and do not read MG-728's spec:

1. Findings match on (rule_id, subtype, voices, tick), plus iac_reason and none_reason for `cad.type`.
2. For each rule a passage scores (the rules in `expected`, the rules in `expected_absent` and, for a worked example,
   every rule the checker family covers), the multiset of the checker's findings of that rule must equal the multiset of
   `expected` entries of that rule exactly: nothing missing, nothing extra, duplicates counted.
3. A worked example passes only when the findings multiset of the checker family equals `expected` exactly.
4. Every `expected_absent` rule that has no `expected` entry must have no finding. A rule listed in both (the 12
   hn.cadence_* labels) is scored by `expected` only.
5. `key.estimate` is scored by definitions section 12 instead, and on development key passages it is reported, not
   required.

Filling in `expected_absent` and the not-applicable entries on the MG-725 labels (for example, worked examples carry
neither today) is label content and is deferred to MG-874. Until then, rule 2 makes a worked example's empty
`expected_absent` harmless.

## Not applicable

Rule level (`tick: null`): `no_chord_map` (chords empty) and `no_key` (key null) for vl.unresolved_leading_tone,
vl.unresolved_seventh and cad.type; `no_phrase_end` for cad.type; `no_upper_pair` for
vl.spacing_upper with fewer than three voices (MG-725 fixture convention). Location level (`tick` set): `unknown_chord` for a
boundary or phrase end that touches an unknown span.
