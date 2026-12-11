# Data model: Stakeholder needs

## Need (record, type `need`, level `stakeholder`)
- `id` (`NEED-` four digits), `title`, `statement` (plain words), `source` (starts with `owner:`, `claude-md:`,
  `constitution:`, `research:` or `decision:`), `owner` (`owner`, `lead`, `research`), `coverage` (absent or
  `none yet`), `aliases` (optional).
- Rules: `need-source`; `need-uncovered` (no `req` with `derives_from` to it and no `coverage`); `need-coverage-stale`
  (`coverage` set and a deriving `req` exists).

## Workflow step (row of `manual/requirements/workflows.tsv`)
- `workflow`, `step` (whole number, 1 upward without gaps per workflow), `text`, `needs` (comma-separated need ids).
- Rule `workflow-step`: empty `needs`, an unknown need id, or a gap in step numbers.

## Inventory row (row of `manual/requirements/recovery-inventory.tsv`)
- `subsystem`, `location` (file and line, or CLI/MCP name, or test name), `behaviour`, `class` (`observed`, `inferred`,
  `proposed`), `need` (need id or `no need`), `reason` (required when `no need`).
- Rule `inventory-row`: missing location, unknown class, unknown need id, `no need` without reason, or zero rows for the
  pilot subsystem.

## Count report
- needs, linked needs, "none yet" needs, workflows, workflow steps, inventory rows per class.
