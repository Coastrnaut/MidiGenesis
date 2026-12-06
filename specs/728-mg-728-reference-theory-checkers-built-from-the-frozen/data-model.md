# Data model: MG-728

| entity | fields | rules |
|---|---|---|
| Note list `mg.theory.notes/1` (input, MG-725 contract section 3) | schema, passage_id, ppq 480, meter [4,4], bars, voices[{name, rank, profile, range [low, high], notes[{tick, dur, pitch}]}], chords[{tick, dur, roman, symbol, root_pc, pcs, bass_pc, seventh_pc}], phrase_ends[], key {tonic_pc, mode} or null | voices in role order; notes sorted, non-overlapping; schema checked, a missing field is a validation error |
| Finding `mg.theory.finding/1` (output, definitions section 15) | schema, rule_id, subtype, definitions_sha256, tracks, voices, bar, beat, tick, severity, evidence, label_source `checker` | bar = tick // 1920 + 1, beat = (tick % 1920) / 480 + 1 (float) |
| Not-applicable entry | rule_id, tick (int or null for rule level), reason (`no_chord_map`, `no_key`, `no_phrase_end`, `unknown_chord`, `no_upper_pair`) | never counted as a finding |
| Reference result `mg.theory.reference_result/1` | schema, passage_id, definitions_sha256, profile, findings (sorted by tick, rule_id, voices, subtype), not_applicable (sorted) | `key.estimate` is one finding at tick 0 over all voices |
| Key evidence | profile, match, input `duration`, key {tonic_pc, mode} or null, reason (null, `empty`, `flat_distribution`), score, runner_up {key, score}, margin, tied, tied_keys, bass_weight 1.0, final_root_boost null, profile_status (`agreed_implementations` or `unverified`) | ties within 1e-9 absolute |
| Frozen list (protocol) | lines `<sha256>  <relative path>`, line `set <sha256>` | set hash = sha256 of the sorted `<path> <sha256>\n` lines |
