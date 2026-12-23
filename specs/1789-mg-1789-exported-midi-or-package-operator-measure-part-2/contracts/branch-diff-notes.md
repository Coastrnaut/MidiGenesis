# Contract: `studio branch diff --notes`

Input: `--from REF [--to REF] [--branch NAME] --notes [--json]`.
Output (result object): today's keys unchanged, plus with `--notes` only: `notes` (array, data-model.md), `bars` (array),
`f1_rule` ("notes match by track, onset tick and pitch"). Without `--notes`: byte-identical to today.
Errors: as today (`ws.diff.unknown` and the version content errors). Side effect: read.
