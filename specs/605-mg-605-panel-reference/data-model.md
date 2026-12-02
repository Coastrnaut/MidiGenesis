# Data model: MG-605 Panel reference

## Catalogue item (input, owned by MG-584)

Fields used: `id`, `kind`, `name`, `purpose`, `users[]`, `frequency`, `task`, `primary`, `current`,
`home{type, target, reason?}`, `panels_group | null`, `keys`, `help`, `moved_by`.

Validation: text fields are non-empty strings; `kind` known; `frequency` in every_session | sometimes | rare;
`home.type` in studio | contextual | settings | panels | palette | retire; `panels_group` null or a listed group id; a
studio home target is a listed page id; a settings home target is a listed section id. Violations are `input` defects.

## Section (derived)

| Section | Items |
|---|---|
| Start | home contextual with target `start/...` |
| Create, Edit, Arrange, Review | home studio with that page, or contextual `<page>/...` |
| Header | contextual `header/...` |
| Panels tab only | home panels |
| Settings window | home settings |
| Command palette only | home palette |
| Retired | home retire |

## Reference entry (output)

Anchor (`ref-...`), heading `### <name>`, then the bullets: Id; What it does; When you need it; On the Studio tab; In
the Panels tab; Keys; Help line; Today; Moved by.

## Defect

`DEFECT <class> <subject>: <message>`; classes: undocumented, extra, duplicate_anchor, field, stale, input.
