# Data model: Test tiers (MG-1014)

## Tier entry (tests/tiers.cmake, `mg_tier_entry`)
- `test` (string, required): a registered CTest name.
- `TIER` (enum fast | extended | release, required).
- `DISPOSITION` (string, required for extended and release; audit row id under OD-R8-15).
- `CONDITIONAL` (flag): skip silently when the test is not registered in this configuration.
- Rules: one entry per test; a test in extended or release is not in gate; refusal messages start with `tiers:`.

## Unavailable check declaration (`mg_tier_unavailable`)
- `name` (string, required, unique test name), `REASON` (non-empty), `FOLLOWUP` (MG id or follow-up id, non-empty).
- Becomes a disabled CTest test with labels `tier_extended;tier_unavailable`; one line in
  `<build>/tiers/unavailable.txt`: `<name>\t<reason>\t<followup>`.

## Labels
- Primary (exactly one): `tier_gate` | `tier_extended` | `tier_release`.
- Secondary: `tier_fast` (only with `tier_gate`), `tier_unavailable` (only with `tier_extended`).
- Existing labels are kept.

## Membership manifest (cmake/tier_manifest.cmake)
- File `<out>/tier-<t>.txt`: header `tier <t> config <cfg> count <n>`, then sorted test names.
- `<out>/tier-all.txt`: the default full run.
- Reconciliation verdict line `tiers: OK gate=<n> fast=<n> extended=<n> release=<n> all=<n>` or `tiers: FAIL <reason>`.
