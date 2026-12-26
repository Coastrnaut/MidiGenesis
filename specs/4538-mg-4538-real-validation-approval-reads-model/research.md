# Research: MG-4538

Read at c4f3744e99; shown with stand-ins only. No real run was started.

- **Decision**: ask from what the command reads. **Rationale**: `production` reads `--claude-model` only; the check read `--provider`
  (default local) and `--model`. **Alternative**: only set provider claude for `production` and keep `--model`; refused, a record for A
  with `--model A --claude-model B` would pay B.
- **Decision**: refuse options that a command does not read. **Rationale**: `--dry-run yes` and `--variant offline` make the check skip the
  approval, but `resume` and `connect` have no dry run and only `fullsong` has an offline variant. **Alternative**: ignore them in the
  check only; refused, the person would still believe that the run was a dry one.
- **Decision**: giving up a held request goes before the preflight. **Rationale**: a used-up cap or a missing price must not block it.
- **Decision**: `--finish-offline yes` keeps needing the approval. **Rationale**: it opens both lanes and the key before its first stop.

## Other commands read for the same mix-up

- `connect`: the same fault (fixed here, FR-005).
- `resume`: no approval with `--dry-run yes`, `--variant offline` or `--mock yes`; it reads none of them and then sends (fixed here,
  FR-007).
- `bench`, `aisong`: no approval with `--variant offline`, which they ignore (fixed here, FR-007).
- `fullsong`, `bench`, `aisong`, `resume`: provider, model and default model of the check and of the run are the same expressions.
- A misspelled provider counted as local in the check; no paid request could follow, but the key was loaded (fixed here, FR-008).
- `resolve`: the check asks for an approval with `--retry yes`, but the command reads `--choice`. It sends nothing. Left as it is.
