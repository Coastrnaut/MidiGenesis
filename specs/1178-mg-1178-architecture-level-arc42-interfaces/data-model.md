# Data model: Architecture level

## Component (record `design`, level component/interface)
- `id` (`DES-` four digits), `title`, `responsibility`, `location` (repository path), `interfaces` (list of names from
  `interfaces.tsv`), `risk` (`low`, `medium`, `high`), `risk_reason`, links `satisfies` to `req`.
- `high` is required when the component handles credentials, consent, outbound connections, spend, file writes outside
  the project, or MIDI timing arithmetic.

## Detailed design (record `design`, level detailed-design or unit)
- Links `refines` to its component. Required (at least one) for each `high` component.

## Decision (record `decision`)
- `context`, `decision`, `consequences`, `status` (`proposed`, `accepted`, `superseded`); `supersedes` link to an older
  decision.

## Requirement gap (field on `req`)
- `component_gap`: plain-words reason; mutually exclusive with a `satisfies` link from any component.

## Interface row (`manual/architecture/interfaces.tsv`)
- First line `# built <commit>`; columns `name`, `kind` (`command`, `mcp-tool`, `library`, `file-format`, `check`), `tool`.

## Findings
- `req-unmapped`, `gap-stale`, `interface-unknown`, `risk-design`, `decision-fields`, `arc42-order`; notice
  `interfaces-stale`.
