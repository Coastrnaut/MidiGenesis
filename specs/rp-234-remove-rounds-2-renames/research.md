# Research: RP-234

## D1. Gated-spec readers block a move
- Decision: a path named by a gated MG spec, a registration path or a code reader that is not changed in the same gated
  change is `cannot-move`.
- Rationale: CLAUDE.md forbids editing a gated feature's specs/ folder after its gate; registration paths are never edited.
- Alternatives: leave a pointer file at the old path (rejected: the old name keeps the round word, so nothing is gained).

## D2. Generated-record tools stay with their outputs
- Decision: `round6/tools/` is retired by the C++ port, not renamed.
- Rationale: they generate `round6/prompts.md` (gated-spec) and are read by `experiments-r6.md` (registration).

## D3. Done-feature ledgers are history
- Decision: `round6/ledger.json` goes to RP-237.
- Rationale: only done-feature specs and dated records read it.

## D4. B26 scope
- Decision: report that B26's 62 readers concern paths that stay; recommend re-scoping B26 to RP-237.
