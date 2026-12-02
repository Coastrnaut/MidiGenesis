# Contract: panel reference format and checker

## Command

`python -I scripts/panel_reference.py [--root DIR] [--write]`

- Default: check `docs/round4/panel-reference.md` against a fresh render of `docs/round4/ux/ia-catalogue.json`.
- `--write`: write the render first (only when the catalogue has no input defect), then check.
- Output: one `DEFECT ...` line per problem, then `panel reference: N entries, G groups, D defects`; exit 0 iff D = 0.

## Document

1. `# Panel reference (MG-605)` and a generated-file note naming the command and `docs.panel_reference`.
2. `## Studio pages` table (page, key, purpose).
3. `## Panels tab` table (group, purpose, linked members).
4. One `## <section>` per section in fixed order; an empty section contains `None.`
5. Entry: `<a id="ref-..."></a>` line, `### <name>` line, then the bullets
   `- **Id:**`, `- **What it does:**`, `- **When you need it:**`, `- **On the Studio tab:**`, `- **In the Panels tab:**`,
   `- **Keys:**`, `- **Help line:**`, `- **Today:**`, `- **Moved by:**`.

## Checks

| Class | Rule |
|---|---|
| undocumented | documented-kind catalogue item with no anchor in the committed file |
| extra | anchor in the committed file not produced by any catalogue item |
| duplicate_anchor | two catalogue items render to the same anchor, or an anchor appears twice in the file |
| field | an entry in the committed file lacks one of the nine bullet labels |
| stale | committed bytes differ from the render (first differing line reported) |
| input | catalogue missing, unreadable, invalid JSON or an item with an invalid field |
