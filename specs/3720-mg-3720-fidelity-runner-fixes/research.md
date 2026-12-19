# Research: MG-3720

- **R1 Launch.** Decision: `runTimed` (mg_evidence_poll exec, argv as JSON, CreateProcessW / posix_spawn without a
  shell). Rationale: the existing helper refuses `%` and `"` (cmd quoting); the poller already carries the timeout.
  Alternative: call the platform's bounded runner directly from mg_evidence: rejected, mg_evidence starts children
  through the allowlisted launch site only.
- **R2 Poller working folder.** The platform helper also quotes the working folder, so the poller starts in its temp
  folder; the child's folder travels in the spec. Behaviour for other callers is unchanged (the child folder is the same).
- **R3 Timeout record.** Category 2 (refusal or failure) with example `STAGE:timeout`, per research's ruling b. A hang is
  a product failure on that member, not a runner fault.
- **R4 Probe.** One call per stage and dialect on a planted song, so a wrong command line (exit 2) or a missing binary
  stops the run before 400 meaningless rows (P6). Other exit codes are allowed because the planted song may be refused.
- **R5 Quotes on Windows.** A Windows file name cannot hold `"`; the planted path uses an apostrophe and a space there,
  `%` everywhere (ruling c). The JSON spec carries `"` unchanged, which the POSIX run of the test covers with a `"` name.
