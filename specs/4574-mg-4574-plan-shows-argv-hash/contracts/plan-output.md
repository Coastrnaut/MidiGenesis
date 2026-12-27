# Contract: plan output and send check (MG-4574)

Plan output, per cell: `cell N request_sha256 <64 hex> argv_sha256 <64 hex>  <title>` (mock: `argv_sha256 -`). Then:
`cell 1 command line (arguments after the program, between the lines):` / `-----` / one argument per line / `-----`, before the existing outbound text.

Mismatch: exit 4 (a pause, as `consent.stale`, docs/cli/README.md:1018); `cell 1: the command line differs from the approved plan (planned <a>, now <b>); read the plan and approve it again with `factory consent --run DIR --plan-sha256 SHA`; nothing was sent` (the same line as the spec's user path).
Test seam: only with `--fake-claude`, a test-only change adds one argument to the command line after consent; the product route has no such change.
Old plan: `factory.plan_without_argv`, exit 4: `this run folder was planned before command lines were pinned; plan again in a new run folder; nothing was sent`.
