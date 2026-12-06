# Data model: MG-888

Header record, `build.<program>` object (transcript schema `mg.r6.operator.transcript/1`):

| field | type | rule |
|---|---|---|
| source_commit | string or null | `^[0-9a-f]{7,64}(-dirty)?$`; null when the build reports `unknown` or nothing |
| source_dirty (new, optional) | boolean or null | true iff source_commit ends in `-dirty`; false for a plain id; null iff source_commit is null |
| version_sha256, build_type, compiler, preset, binary_sha256_info | unchanged | unchanged |

Consistency rule (checked by the new test, written by the wrapper): `source_dirty == source_commit.endswith("-dirty")`
when source_commit is a string.
