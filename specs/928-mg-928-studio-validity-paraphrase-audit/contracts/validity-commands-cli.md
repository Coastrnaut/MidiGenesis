# Contract: MG-928 commands (mg.studio.cli/1 envelope, `result` below)

## studio validity paraphrase-audit --briefs DIR --sidecars DIR --paraphrases DIR [--json]
result: {schema "mg.studio.paraphrase_audit/1", outcome clean|problems, paraphrases int, rows [AuditRow],
briefs [BriefProblems], set SetBlock, problem_count int}
exits: 0 ran (verdict in outcome); 2 usage (studio.usage.params / studio.usage.paraphrase_audit); 3
studio.io.paraphrase_audit; 4 studio.parse.paraphrase_audit.

## studio validity plan-fields --a FILE --b FILE [--genre-a G] [--genre-b G] [--targets FILE --text FILE]
## [--probe FILE] [--genre-probe G] [--announced f1,f2] [--json]
result: {schema "mg.studio.plan_fields/1", outcome agree|differ, a PlanFields, b PlanFields, fields {name: FieldBlock},
defaults PlanFields|null, flips int}
exits: 0; 2 usage (targets without text, unknown announced field); 3 studio.io.plan_fields; 4 parse (targets not JSON).

## studio theory key --batch --inputs FILE --estimator kk|temperley [--mode shipped|notes_only] [--bass-weight W] [--json]
result: {schema "mg.studio.theory_key_batch/1", estimator, options {mode, profile, bass_weight?}, rows [BatchRow],
counts {inputs, defined, undefined, error, hits, misses}, outcome scored}
exits: 0; 2 key.unknown_option (estimator as or unknown), studio.usage.key_batch (empty/oversized list, --batch with
--input/--project, missing --inputs/--estimator); 3 studio.io.key_batch (list unreadable); 4 studio.parse.key_batch.
Without --batch `theory key` is unchanged (no song: studio.usage.song, 2).
