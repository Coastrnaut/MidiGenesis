# Data model: MG-577

## Guide sections (in order)

`## Layers`, `## The one authority: the workspace service`, `## Command bus`, `## State graphs`, `## Render backends`,
`## Extension contracts`, `## Dependency rules`, `## ADR index`, `## Limitations`, `## Related documents`,
`## Source facts`. Minimum 30 facts. Required codes: `ws.service.stale`, `ws.queue.full`, `ws.command.unknown`,
`factory.consent_missing`, `jobs.queue.full`. Required names in the text: `workspace-writes-service-only`,
`workspace-open-hosts-only`, `governance.architecture`, `governance.edit_paths`.

## Dependency rule row

| Field | Rule |
|---|---|
| Rule | backticked id from dependency-rules.json; set of rows equals the file's rule ids |
| Kind | `include`, `link` or `construct` matching the list the rule is in |
| ADR | `ADR 000N` equal to the number of the rule's `adr` stem |
| What it forbids | free text |

## ADR index row

| Field | Rule |
|---|---|
| ADR | label (e.g. `ADR 0001`, `ADR R3-0001`) |
| Decision | Markdown link to the ADR file; every ADR file is linked once |
