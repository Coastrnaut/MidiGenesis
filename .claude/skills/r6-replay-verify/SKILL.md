---
name: "r6-replay-verify"
description: "Verify the hash chain of a recorded operator session and replay it agent-free, with no further action. Argument: the session name."
---

# Verify and replay a recorded session (MG-810)

Use this from the Claude desktop app (Code tab) or a terminal `claude` session on the research worktree:
`/r6-replay-verify <session>`. Offline, 0 USD; no flag, hook or settings change is needed. Replace `<evidence>` with
the folder of the built `mg_evidence` (for example `build/windows-msvc/Release`).

```sh
<evidence>/mg_evidence op verify --session <session> --chain --schema
<evidence>/mg_evidence op replay --session <session>
```

Report exactly what the operator printed: the `op verify` outcome (`verified`, `chain_broken` or `schema_invalid`) with
its record and reason, and the `op replay` outcome (`replayed` or `replay_mismatch`), `first_mismatch` and the path of
replay-report.json. Stop after reporting: never edit the transcript, rerun steps, retry, resend or switch providers. A
refusal (`op.replay.unverified`, `op.replay.build_mismatch`, exit 7) is reported as it is; replay with `--cross-build`
only when the person asks for it.
