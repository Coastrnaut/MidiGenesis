# Data model: MG-928

- **AuditRow** {id, brief_id, problems[string]} (problems in the Python wording of `audit_paraphrase` and
  `para_target_problems`).
- **BriefProblems** {brief_id, problems[string]} (count/distinct, original differs).
- **SetBlock** {files: {name: sha256}, set_sha256 (recomputed), manifest_set_sha256, set_matches, mismatched[name]}.
- **PlanFields** {tempo int|null, metre string|null, key [pc 0..11, mode]|null, length_bars int, section_count int,
  section_names [string], genre string|null}.
- **FieldBlock** (per field) {original, paraphrase, verdict same|flip} plus, with targets, {target, stated,
  target_check match|silent_default|miss|not_stated} (keys named as `validity.compare`: original = --a,
  paraphrase = --b).
- **BatchList** {"inputs": [{id string 1..128, file string (relative to the list), acceptable [{tonic_pc 0..11+, mode}]?}]}
  1..10,000 entries; ids unique.
- **BatchRow** {id, file (base name), exit int, outcome defined|undefined|error, key {tonic, mode}|null, tied bool,
  tied_keys [{tonic, mode}], acceptable_hit bool|null (null when the entry has no acceptable list), error {code,
  message}|null}.
