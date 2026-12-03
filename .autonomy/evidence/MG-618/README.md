# MG-618 Gate failure reasons: evidence

Branch `feat/mg-618-gate-reasons` (warm slot 4). Builds: Release (`windows-msvc-release`) and the Qt-free core release
(`windows-msvc-core-release`), both /W4 /WX clean. No Debug build (owner speed rules). No provider, network or LM Studio use.

| File | What it shows |
|---|---|
| red-phase.log | Before implementation: `gate_reasons_check` does not compile (API missing); `cli.mgl_gate_d1_compile` fails (no reasons printed); MCP test not runnable |
| ctest-release-targeted.log | After the final merge of main: 97/97 targeted Release tests pass (core.gate_reasons, core.mgl_lint, cli.mgl*, mcp.*, test_mcp_evaluation, regression library, export/analyze CLI) |
| ctest-core-release.log | 92/92 targeted Qt-free core release tests pass |
| ctest-release-regression.log | Broader post-merge sweep (333 tests) before the last main merge; the failing governance/research tests concern Round 5 research sources and ledger state from main, not files of this feature |
| ctest-governance-docs.log | governance/docs/research checks after the last merge |
| cli-demo.log | Real CLI output: `mgl compile` of the D1 bass prints `gate: fail (2 reasons)` naming `synth_bass range E1..G4 (28..67, from PROGRAM 38); REGISTER D1..D3`; `analyze` adds `hardGateReasons`; the E1 variant passes silently |

## Acceptance mapping

- Every failed gate prints all its reasons: core check (multi-reason, per-note listing, 32 cap + summary), CLI `analyze`
  and `mgl compile` tests, export quality report check.
- REGISTER inside the PROGRAM's range passes, outside fails naming the range: core check and `cli.mgl_gate_*` (D1 = 26
  below synth_bass 28; E1 passes); cello PROGRAM 42 honoured (36..76).
- MCP `evaluate.gate` lists all range errors with consistent ids: `test_mcp_evaluation::gateListsEveryRangeError` (two
  sections in one call; `track`/`track_index` equal the `score.summary` order).

## Fixture changes (versioned explicitly)

- `tests/fixtures/mcp/interop/legacy_2025-11-25.expected.jsonl` and `modern_2026-07-28.expected.jsonl`: only the
  `evaluate.gate` tool entry changed (description + output schema `track`, `track_index`). SHA-256 against main at the
  last merge: legacy fda9f304...09ec -> 011a2891889b6619199cfc14fcc5e87397e348b3cbbf170f36b8d630c9d62f11; modern
  f28f1591...efbf5 -> d7c1a4122e9401fc5994c59fec815c252c3ad71fd59a288021564138a086fe07.
- New: `tests/fixtures/mgl/gate/bass_d1.mgl`, `bass_e1.mgl`.
- `tests/core_standalone/mgl_lint_check.cpp` (MG-619): songs2 `cinematic_first_light_H.mgl` now reports exactly one
  `lint.range.role_gate` for HORNS: PROGRAM 60 is the french_horn (34..77) and the HERO theme peaks at A5 (81). Before
  MG-618 the gate used the brass role default (34..84) and missed it. The compiled song now fails the gate with 6 range
  reasons (behaviour change allowed by SC-005; the lab measured "pass" under the old rule).

## Limitations

- REGISTER is quoted only where the plan is known (`mgl compile`); `analyze`/export of a MIDI or project file cannot see it.
- Per-track listing is capped at 32 notes plus a summary; MCP keeps its 200-diagnostic cap with `truncated`.
- No studio view shows gate results today, so no GUI change was made.
