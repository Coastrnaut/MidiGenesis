# Research: MG-981 entry-test conversion (e10, e60, e14, e15, e26)

Inherited unchanged from MG-980 research.md: R1 (one CTest name, residual as a subprocess step), R2 (OK-line rule and
the declared FAIL expression), R3 (fixture layout and `MANIFEST.json`), R4 (overridable sets become override files), R5
(internal calls: a surviving surface or residual; the "residual until removal" open item), R9 (`@HOLDOUT@` token). All
decisions are reversible lead defaults of 2026-12-07.

## R11 E26 judgement without registered mode

- Decision: feed committed planted arm run folders, build their bundles at test time with `mg_evidence bundle write`,
  and call a test-mode surface of the E26 command for the comparison (`entry step` or `--mode dry` with planted arms).
  Without such a surface the 14 sites stay residual against the retained functions and a contract follow-up (new Round 7
  ID) is reported to the lead.
- Rationale: lead ruling "E26 planted only"; brief "never registered mode"; MG-948 contract (registered-only judgement).
- Alternatives: registered mode on planted data (rejected, rule); dropping the judgement assertions (rejected, T2).

## R12 E60 small case set

- Decision: a planted root with the small cases file (old `make_cases(["main-01", "main-04"], 2)` output, sha256-pinned,
  class P) and a SONG_IDS override; the frozen-equality check runs separately on the real cases.json via `step cases`.
- Rationale: FR-017 (registered cases.json byte-identical), PER_CLASS not overridable in the MG-947 contract.

## R13 E15 runner sites and poller part

- Decision: the `RX.*` patches (`subprocess.run`, `bound_rows`, `poll_process`, `POLLER_START_TRIES`,
  `POLLER_RETRY_WAIT_S`) are residual sites beyond the baseline (alias not in the scan). They stay in `residual_e15.py`
  while the Python runner exists; once the OA runner owns the poller in C++, its own C++ tests carry C16 and the map rows
  name them. The poller part with real loopback sockets and PowerShell stays a runner subprocess (T4), unchanged.
- Rationale: C16 ruling (retry ordering, attempt count) must keep its exact assertion; fixtures cannot replace OS
  endpoint tables.

## R14 E10 D only and the C13 helper checks

- Decision: every E10 fixture is D (dev campaign results and adherence replies on dev sidecars) or P; the five
  `EP.raw_table_checks` checks are mapped in E10's map and run on the E10 run folder's raw.json.
- Rationale: lead ruling "E10 D only"; FR-003 counting rule (shared helper checks count with the caller).

## R15 E14 mock fixtures

- Decision: `tests/r6/e14/fixtures/provider-send-mock-*.json` stay byte-unchanged (6.2 item 6), are listed in the E14
  manifest as class D (real mock captures, chore C21) and join the regeneration registry; the `observe` internal call
  becomes a U-fixture row where `entry analyze` on a run folder holding the capture yields the same per-cell record.
- Rationale: condition 9; T2 pinned fixtures unchanged.

## R16 Estimate

- Decision: 2.50 h, no split. E15 and E26 carry the most residual work; if implement shows E15 alone above 1.5 h, E15
  moves to a follow-up ID (cycle-time rule 7) and the other four land first.
