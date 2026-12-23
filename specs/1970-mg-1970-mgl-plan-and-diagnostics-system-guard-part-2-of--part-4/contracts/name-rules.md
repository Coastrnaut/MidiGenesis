# Contract: MGL name rules (MG-1970)

Invisible code points: U+0000..U+0008, U+000B..U+001F, U+007F..U+009F, U+00AD, U+034F, U+061C, U+115F, U+1160, U+17B4,
U+17B5, U+180E, U+200B..U+200F, U+202A..U+202E, U+2060..U+2064, U+2066..U+206F, U+3164, U+FE00..U+FE0F, U+FEFF, U+FFA0,
U+E0000..U+E007F. (Tab U+0009 and line feed U+000A are not in the list.)

Reserved names: every MGL keyword exactly as written (upper case, `mgl::keywords()`), and any name starting with `id:`.

| Code | Name | Read (`mgl validate`, MCP `mgl.validate`, studio check) | Commit (`ws::compilePlan`) |
|---|---|---|---|
| mgl.name.invisible_code_point | invisible code point | warning, fix deletes the code points | refused `ws.plan.name` unless the parent title is identical |
| mgl.name.reserved | reserved name | warning, hint only | refused `ws.plan.name` unless the parent has that entry with that name |

Refusal message: "the plan was not stored: title has U+200B ZERO WIDTH SPACE at column 6" / "track name SECTION is a
reserved MGL word". A refused commit writes nothing. Parse and compile are unchanged; no grammar or schema revision.
Test: `mgl.name_validation`; migration proof: `core.r6_mgl_version_corpus`, `core.r6_mgl_migration_registry`.

Names of code points in messages: the Unicode character name for single code points in the list (e.g. "ZERO WIDTH
SPACE", "LEFT-TO-RIGHT MARK"); within ranges: "CONTROL", "VARIATION SELECTOR-n" (n = 1..16) and "TAG" followed by
the tagged ASCII character, from a fixed table in the code (no Unicode database).
