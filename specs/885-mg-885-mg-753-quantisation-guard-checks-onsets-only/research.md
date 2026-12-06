# Research: MG-885

## R1 Guard selection
- Decision: an explicit `QuantisationGuard` option on the cadence options (V1 default, V2 onset-only after `pre/1`).
- Rationale: keeps every version 1 report byte-identical (MG-753 recorded evidence, `studio theory check`, MG-757 exports)
  while letting the seam metrics select the E17 scope rule.
- Alternatives: change the default (breaks v1 bytes, rejected); switch the whole checker to theory v2 (MG-877's scope,
  would change cadence rules, rejected); compute scope in the E17 runner (seam reports would still exclude every song and
  contradict the contract text, rejected).

## R2 Snap rule
- Decision: `pre/1` onset snap per contracts/theory-definitions-v2.md: nearest PPQ/4 or PPQ/6 point within PPQ/16 ticks
  (inclusive), PPQ/4 first on a tie; nullopt otherwise. Grid steps by integer division as in the v1 guard; a zero step
  disables that grid.
- Rationale: one helper MG-877 can reuse for its full `pre/1` preprocessing (onsets and ends).

## R3 Seam report field and schema
- Decision: additive `cadence_quantisation_guard` field, schema stays `mg.seam_report/2`, `cadence_theory` stays "v1".
- Rationale: cadence rules are still theory v1; only the guard changed. Fixture report bytes change, so deviation 2
  records the new `fixture_reports_sha256`.

## R4 Deviation 2 record and self-tests
- Decision: entry 2 chained from deviation 1's new hash (0b3d19f9...); new = sha256 of the amended seam contract (CR
  removed, as the check computes it); the full 9-file code map; the fixture report hash printed by
  `core.r6_seam_metrics`; e17_reference = docs/lab/paper/v2/deviation-log.md (the research E17 rows, present on main);
  approved_by = "owner, 2026-12-06: approved both seam deviations (...); deviation 2 = MG-885 onset-only guard".
  Self-tests: the real record has 2 entries and passes against MG-760's start; stripping only entry 2's approval is
  refused (51 -> 53 cases; the M8 rule itself is unchanged).
- Alternatives: amend deviation 1 in place (breaks the chain rule and the recorded approval timing, rejected).
