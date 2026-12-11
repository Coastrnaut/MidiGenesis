# Research: MG-1198

## R1 Multiplicity parts
- Decision: RESOURCE_LOCK `mg709-multiplicity-evidence` on the three parts.
- Rationale: the registration comment says the three write one evidence file (.autonomy/evidence/MG-709/multiplicity-selftest.json); a lock keeps them apart from each other only.
- Alternatives: separate evidence files per part (changes the evidence path, a recorded artefact: rejected).

## R2 Credential store
- Decision: RESOURCE_LOCK `windows-credential-store` on governance.r6_multikey_redaction and test_credentials_multikey.
- Rationale: the existing comment names the shared resource (Windows credential store) and the observed collision was between exactly these two.
- Alternatives: keep serial (no named reason beyond the store: rejected, the store is nameable).

## R3 premerge_freshness
- Decision: drop RUN_SERIAL, no lock.
- Rationale: tests/r6/process/planted.cmake (chore C8) scales the 10 s budget by the measured machine load and states that RUN_SERIAL "only holds this ctest run" and was not enough; the test writes only below its own SCRATCH folder.
- Alternatives: keep serial (the timing is already load-proof; serial adds ~40 s of wall for no protection).

## R4 endpoint_poller
- Decision: drop RUN_SERIAL, no lock.
- Rationale: tools/evidence/poll/poll_main.cpp self-test starts its own children (loopback listener on an ephemeral port, a bound-only socket) and filters the connection tables by their process ids; no fixed port or file is shared. No reason was ever written for the serial flag.
- Alternatives: lock `connection-tables` (reading the tables is not exclusive: rejected).

## R5 offline_pre_acceptance
- Decision: RESOURCE_LOCK `qt-offscreen`.
- Rationale: it starts the real studio offscreen, which reads the per-user stored offer choice (settings store); MG-1197 gave every studio window program this lock for the same reason. Its connection watch is by the studio's process tree, which parallel tests do not join.

## R6 fz01_freeze_tools and run_entry stay serial
- Decision: keep RUN_SERIAL, write the reason.
- Rationale: 492fe4ed3 and 1b7dc3fdc: their verdicts read `git status` of the source tree, and a parallel test once wrote into it ('clean: False'). The writers are not one nameable resource.
- Alternatives: run them on a copy of the tree (changes what the verdict checks: rejected for this feature).

## R7 Check design
- Decision: cmake -P script reads `ctest --show-only=json-v1` of its build tree; table inside the script; planted listing built in-script from the real one with one lock removed.
- Rationale: same pattern as governance.r8_extended_tier and r8_dispositions; no new tool.
