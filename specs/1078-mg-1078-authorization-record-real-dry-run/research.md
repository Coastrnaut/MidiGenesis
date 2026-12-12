# Research: MG-1078

## R1 Why fullsong sends under --dry-run
- Decision: add an explicit dry-run branch in `cmdFullSong`; today the option is never read there (`cmdFullSong`,
  `real_validation.cpp:1967`), so `--dry-run yes` is ignored and the run is live (master plan W01; operator contract
  forbids the probe).
- Rationale: the other commands already price through `finishDryRun`; reuse keeps one record format.
- Alternatives: a global "no-send" provider wrapper only (rejected alone: it would still build keys and write ledgers).

## R2 Where the authorization gate sits
- Decision: in `mgrv::run` after option checks, before `resolveShare` and `RingRunLock`.
- Rationale: nothing durable (lock, ledger seed, opening balance) happens before the record is accepted.
- Alternatives: per-command checks (rejected: easy to miss a command).

## R3 Record format
- Decision: JSON `mg.auth/1`, strict parse (MG-1024), exact decimal USD to micro-USD, closed field set.
- Rationale: same parser rules as the other Round 8 records; no floating point in cap comparisons.
- Alternatives: signed record (deferred: no key infrastructure in scope; the owner quote is reviewed by a person).

## R4 Spy design
- Decision: in-process counters reset per run plus `transportCounters()` deltas; tests read them through a header
  function; records carry `transport_spy`.
- Rationale: the tool is a library already driven in process by mock tests.
- Alternatives: OS-level socket monitoring (rejected: not portable, not needed for mock tests).

## R5 Kit adoption
- Decision: not in this feature; MG-1043's kit keeps refusing until its owner wires the validator (MG-1044 or later).
- Rationale: one writer per path; `tools/evidence/kit` belongs to another group.
