# MG-1134 record fields

`aisong-fields.json` lists field names with their JSON types. `fullsong.fsc_result_fields` reads it.

| block | what it lists |
|---|---|
| `generation`, `generation_usage`, `final` | fields the `aisong` command already writes; `fullsong` writes the same names and types |
| `fullsong_generation`, `fullsong_usage` | the extra fields of MG-1134 FR-004 |
| `fullsong_before` | the top-level fields a `fullsong` record had before MG-1134; none may disappear or change type |

Source: the two result writers in `tests/tools/real_validation.cpp`. When a writer gains a field, add it here by hand.
