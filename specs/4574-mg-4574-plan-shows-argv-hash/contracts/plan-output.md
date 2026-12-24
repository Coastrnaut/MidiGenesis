# Contract: plan output and send check (MG-4574)

Plan output, per cell: `cell N request_sha256 <64 hex> argv_sha256 <64 hex>  <title>` (mock: `argv_sha256 -`). Then:
`cell 1 command line (arguments after the program, between the lines):` / `-----` / one argument per line / `-----`, before the existing outbound text.

Mismatch: exit 3; `cell N: the command line differs from the approved plan (planned <a>, now <b>); read the plan and approve it again with
\`factory consent --run DIR --plan-sha256 SHA\`; nothing was sent`.
Old plan: `factory.plan_without_argv`: `this run folder was planned before command lines were pinned; plan again in a new run folder; nothing was sent`.
