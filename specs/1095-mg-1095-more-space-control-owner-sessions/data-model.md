# Data Model: MG-1095

## Approval record (`approvals/more-space.json`)
`control` ("more-space"), `label` (string, shown in the UI), `mapping` ("density-budget x0.75 min 1"), `approver`,
`date` (YYYY-MM-DD). All required.

## More-space proposal
`base_revision`, `bars` (first, last), `lanes` (role, old budget, new budget), `removed` (per track: bar, beat, pitch
name, length), `counts` (per track: before, after). Empty `removed` means "nothing to thin"; no proposal is staged.

## Task session (`sessions/<yyyymmdd>-<task>.md`)
Front block: `date`, `person` (owner or volunteer label), `recorded_by` (must be `person`), `task` (`first-task` |
`develop-idea`), `time_minutes`, `completed` (yes/no), `help_needed`, `files_kept`, `friction`, `next_improvement`.
