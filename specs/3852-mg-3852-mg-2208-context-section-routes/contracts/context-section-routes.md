# Contract: context section routes (MG-3852)

## CLI
`midigenesis_ws studio part alternatives --track ID --start-bar A --end-bar B [--context] [--context-section N] ...`
- `--context`: the context arm (MG-1061). `--context-section N`: whole number >= 1.
- Each version row gains, only with a section: `"context_section": N, "context_window": {"begin": T0, "end": T1}`.
- Refusals: `regen.context_required` (section without `--context`), `regen.context_section` (outside, zero bars, overlap);
  exit 5; nothing written. `--context-section` that is not a whole number: `studio.validation.part`, exit 5; 0 goes to the library (`regen.context_section`).

## MCP `generator.apply`
- Input: `context` (boolean), `context_section` (integer, minimum 0; 0 is refused by the library with `regen.context_section`). Absent or `context: false` without a section: the
  plan transaction as before (byte-identical result).
- With `context: true` or a section: `edit::regenerateRegion` with the context options; candidate stored; result as before
  plus `provenance.context` (true) and, with a section, `provenance.context_section` and `provenance.context_window`
  `{begin, end}`; `provenance.transaction` is `""` on this path.
- Errors: `regen.context_required`, `regen.context_section`, other `regen.*` with their code; no candidate stored.

## Studio: variant generation panel
- `variantContextArm` check box "Read context, one bar each side (Alt+X)", accessible name "Read context".
- `variantContextSection` spin box 0..999, 0 shown as "none", label "Context section (Alt+T):", accessible name "Context section".
- Both disabled for a provider engine, while busy or read-only. The engine line names the choice.
- A refused variant row: "failed: <message> (<code>)".
