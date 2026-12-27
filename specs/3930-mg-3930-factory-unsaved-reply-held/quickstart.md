# Quickstart: MG-3930

Prerequisite: a Release build. Every check uses the mock route or the stand-in program; nothing is sent.

```powershell
ctest --preset agent-ninja-release -R "^(core\.factory_run|cli\.factory_cli_route)$" --output-on-failure
```

Expected: a planted folder in place of `reply.txt`, `joined.txt` or `stream.jsonl` gives a held cell, the text in `record.json` (see
[data-model.md](data-model.md)) and a stopped run (see [contracts/unsaved-reply.md](contracts/unsaved-reply.md)).

Watch a running song: read `cells/001/attempt-1/stream.jsonl` and `events.log` in the run folder while `factory run` works.
