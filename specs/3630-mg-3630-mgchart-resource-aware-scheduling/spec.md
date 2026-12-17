# MG-3630 · MGChart resource-aware scheduling (F21)

Programme row F21. Owner decision 115, 2026-12-16. The controller is shared with MG-3629: its spec (specs/3629, FR-8, FR-10, SC-4) holds the lifecycle side; this spec holds the admission rules.

## Scenarios

1. (P1) A reviewer runs a plan. The first comparison runs alone; a second worker is admitted only when the machine has CPU, memory, scratch and build-token headroom. The results equal the serial run.
2. (P1) The QUIET file appears, scratch space runs low or a cancel arrives. Dispatch pauses: running comparisons finish and are recorded, the rest stay pending with the reason, and a resume completes the same plan.
3. (P2) Some comparisons need the DAW. They take one machine-wide exclusive audio lease, one at a time; CPU-only comparisons never take it and may run beside them.
4. (P2) A run of 54 comparisons is interrupted after 53 by a controlled fault; the resume completes the 54th without repeating the 53.

Edge cases: any unknown measurement counts as no headroom (the run stays serial); never more than two workers; a 30, 90 or 300 second budget ends dispatch with the pending rows explained.

## Requirements

- FR-1. Start serial; admit a second worker only when CPU load is at most one half, twice the declared step memory fits in half of the installed memory, scratch covers two steps above the floor and a build token is held.
- FR-2. QUIET pauses dispatch; scratch below the floor plus one step pauses dispatch (disk pressure); each pause names its reason.
- FR-3. Steps that need the DAW are serialized through one machine-wide exclusive lease; CPU-only steps never take it.
- FR-4. A budget stops dispatch at the budget minus its reserve; unfinished steps stay pending with the reason.
- FR-5. Completed outcomes are equal at one and two workers; incomplete rows are explained.
- FR-6. Offline only; no DAW is started by the scheduler; the core stays Qt-free.

## Success criteria

- SC-1. The admission rule gives the expected worker count and reason for serial start, QUIET, disk pressure, CPU, memory, scratch and unknown token.
- SC-2. At 30, 90 and 300 second budgets with one and two workers, every row is completed or pending with the reason, and a resume gives byte-identical decision records.
- SC-3. With two workers, audio steps never overlap while CPU steps run beside them.
- SC-4. The 001 drill: interrupted after 53 of 54, the resume reuses 53 receipts and evaluates one.

## Assumptions

Token headroom is known only when the run is started through the build-token wrapper (the tokens are operating-system locks); otherwise the run stays serial. Dependencies: MG-3629.
