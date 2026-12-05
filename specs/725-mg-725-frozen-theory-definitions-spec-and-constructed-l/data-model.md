# Data model: MG-725

Full field lists: `docs/lab/engineering/rounds/round6/contracts/theory-fixtures.md` (schemas) and
`docs/lab/engineering/rounds/round6/contracts/theory-definitions.md` section "Located-finding JSON" (finding schema).

| Entity | Key fields | Rules |
|---|---|---|
| Finding (`mg.theory.finding/1`) | rule_id, subtype, tracks, voices, bar, beat, tick, severity, evidence, label_source | rule_id one of the 9 rule ids or `key.estimate`; tick = (bar-1)*1920 + (beat-1)*480 |
| Note list (`mg.theory.notes/1`) | passage_id, ppq, meter, bars, voices[name, rank, profile, notes[tick, dur, pitch]], chords[tick, dur, symbol, roman, root_pc, pcs, bass_pc, seventh_pc], phrase_ends, key | voices in role order; notes monophonic and sorted; key null for key and contradiction passages |
| Label (`mg.theory.fixture_label/1`) | passage_id, split, seed, kind (rule, key, contradiction, worked_example), texture, construction_key, length_bars, construction, expected, expected_absent, rules_not_applicable, hard_negative, reading_dependent, rejected_draws, search_restarts, files, mgl_reason, definitions_sha256, derived_from_existing_piece=false | expected findings carry `label_source: construction`; rule positives have exactly one expected finding; `cad.type` hard negatives one `none` finding; key results scored against `acceptable` |
| Manifest (`mg.theory.fixture_manifest/1`) | definitions{path, sha256}, generator{path, sha256 informational}, seeds, counts, dev{files{path: sha256}, set_sha256}, test{groups{id: {passages, sha256}}, set_sha256} | set hash = sha256 of sorted lines `path sha256` |

State: the definitions spec is frozen (hash recorded) before generation; fixtures are regenerated, never edited.
