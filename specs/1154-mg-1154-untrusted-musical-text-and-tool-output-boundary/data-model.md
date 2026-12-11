# Data model: MG-1154

## FreeTextField (row of tests/ai/boundary/free-text-fields.tsv)

| Column | Rule |
|---|---|
| source | one of `model-reply`, `tool-result`, `mgl`, `midi`, `schema`, `project` |
| field | schema JSON pointer, MGL position name (`comment`, `string`, `lyric`, `marker`, `title`) or MIDI meta type (`0x01`..`0x07`) |
| kind | `data-only` or `excluded` |
| case | planted fixture file name (required for `data-only`), or `-` |
| reason | text; required for `excluded` |

Header line: `source\tfield\tkind\tcase\treason`. One row per field; duplicates refused.

## BoundaryRecord (one per planted case, printed by the test)

case, field, revision_before, revision_after, hash_before, hash_after, locks_equal (yes/no), tool_calls_extra (count),
settings_equal (yes/no), spy_sends, spy_chain_builds, writes, processes, typed_equal (yes/no).

Pass rule per case: revisions and hashes equal except for the typed content of the fixture, every count 0, every
`*_equal` yes.
