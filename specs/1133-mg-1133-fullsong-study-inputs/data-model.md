# Data model: MG-1133

## Study brief (file, `mg.fullsong.brief/1`)
| field | type | rule |
|---|---|---|
| schema | string | must be `mg.fullsong.brief/1` |
| prompt | string | required, 1..4000 bytes |
| genre | string | optional, genre profile id that is also a preset |
| tempo | number | optional, 40..200 |
| key | string | optional, `NOTE[:scale]` |
| form | string | optional, template id or `label:bars,...` |
| roles | array of string | optional, known role names, 1..16 |
| title | string | optional, 1..120 bytes |
| duration_seconds | number | optional, 2..1200, default 300 |
Any other key, wrong type or range: exit 4.

## result.json additions
- `brief` {id, sha256, brief_hash, path} (study mode), `seed` (study mode)
- `form` {tracks, bars, sections, windows} (always)
- `tool_turns` (tool_use runs), `final_turn_without_tools` false (always)
- `instruction_shared`, `instruction_tools_only` (study mode; empty strings with `--check-draft no`)

## Dry run additions
- `brief` block and `seed` (study mode); `iteration_bound` = `--tool-turns` on tool_use.
