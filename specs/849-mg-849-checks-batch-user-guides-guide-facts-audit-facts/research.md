# Research: MG-849 user-guide checks batch

## R1 Process starts for the song and album guide check
- Decision: a `cmake -P` driver starts every product tool with `execute_process` (stdin via `INPUT_FILE`, `TIMEOUT
  120`) and writes outputs to files; the C++ subcommand reads files only.
- Rationale: owner portable rule (no process start in C++, no Win32); same pattern as MG-845 and MG-847 drivers.
- Alternatives: `std::system`/`popen` (not portable for stdin piping and timeouts; rejected).

## R2 Blanket privacy phrase list
- Decision: copy the provider privacy checker's `BLANKET` tuple verbatim into `guide_facts.cpp`.
- Rationale: the old script loaded it from `scripts/provider_privacy_check.py`, which MG-848 deletes in parallel;
  the list is identical on the current tree, so verdicts are unchanged.
- Alternatives: a shared header with MG-848 (cross-batch file coupling while both run; deferred).

## R3 Harnesses
- Decision: nothing to fold: the scripts-inventory "via harness" column is empty for all four scripts; their negative
  cases are their own self-tests, which become planted cases.

## R4 Parity method
- Decision: plant modes (`--plant DIR`) in the C++ checks write the mutated inputs; a throw-away runner in `out/`
  checks that the Python and C++ mutations are byte-identical and runs both implementations on every planted input.
- Rationale: proves both the mutations and the verdicts equal; the runner is not product tooling and is not committed.

## R5 PENDING_IDS
- Decision: keep `("MG-633",)`; MG-636/637/638/641 were already removed (comment in the script records it).
