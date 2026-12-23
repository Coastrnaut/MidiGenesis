# Research: MG-1340

## R1 Which record is the "registration"
- Decision: a new small file `mg.evidence.arm_registration/1` written by the researcher next to the protocol (fields in
  data-model.md), checked against the paid tool's own `dry-run.json` (`mg.real.dry_run/1`).
- Rationale: the dry run is what the paid tool will run (tests/tools/real_validation.cpp:6557-6587 builds one cell per
  prompt x seed x arm with `cell`, `arm`, `prompt`, `seed`, `requests`, `worst_usd`); the protocol text
  (docs/lab/paper/v2/rp031-stage1-commands.md "k (arm D) 10", "D n = 6 with k = 10", "run worst 11.218800") is prose,
  so the registered numbers need one machine-readable home.
- Alternatives: parse the protocol markdown (fragile, needs pattern matching, rejected); command-line k and budget
  (can be retyped differently from the registration, rejected in Clarifications).

## R2 Money comparison
- Decision: convert every USD double to micro-dollars with the paid tool's own rounding (`worstMicrosOf`, ceil(usd*1e6 -
  1e-6), real_validation.cpp:470), reimplemented in the check with a comment naming the source. Total vs cell sum and
  total vs registered worst: |a - b| <= number of cells. Total <= cap (cap converted the same way).
- Rationale: the run total is a double sum; each cell rounds up once, so the integer sum may exceed the rounded total by
  at most one micro-dollar per cell.
- Alternatives: exact double equality (fails on harmless rounding, rejected); a percent tolerance (hides a dropped
  cent-sized cell, rejected).

## R3 Which dry-run fields prove "no-send"
- Decision: `sent` == 0, every `transport_spy` counter == 0 (`spyJson`, real_validation.cpp:2181), `verdict` ==
  "accepted", `mock` == false, `command` == "bench".
- Rationale: the paid tool itself marks a dry run that touched the transport as `real.dry_run_send`; a refused or mock
  dry run cannot register a paid arm.

## R4 Where the test lives
- Decision: tests/evidence/arm_registration/check.cmake driven by `cmake -P` with `-DEXE=$<TARGET_FILE:mg_evidence>`,
  registered in tests/evidence/CMakeLists.txt next to the MG-1325 `backlog.cap_0039.*` rows (same style).
- Rationale: the evidence area has its own CMakeLists; the brief's tests/privacy_provider.cmake is for Qt-free checks
  without an area file.
- Governance: new driver with PASS_REGULAR_EXPRESSION needs an honesty-reasons.json entry; the core gate step drops
  evidence tests, so a core-step-dropped-tests.tsv row; the interface index scans src/ registries (tools/evidence schemas
  such as `mg.evidence.attempt/1` are not listed), so `interface_index.cmake -DMODE=check` is run to confirm 0 defects and
  the index is regenerated only if it reports the new literal.

## R5 Reason codes
- Decision: refusal codes `evidence.arm_registration.<rule>` (data-model.md table), all failing rules listed in rule
  order; exit 7 when any rule fails, 3 for unreadable/malformed input (`evidence.io.read`, `evidence.arm_registration.malformed`).
- Rationale: matches mg_evidence's exit convention (cli.h:23-28) and the MG-2092 code style.
