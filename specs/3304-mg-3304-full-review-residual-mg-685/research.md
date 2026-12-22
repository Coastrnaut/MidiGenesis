# Research: MG-3304

## R1 Contract codes and exits (from specs/685-.../contracts/studio-provider.md, read only)
- usage (2): studio.usage.provider_class, studio.usage.provider, studio.usage.params, studio.usage.scope,
  studio.usage.limits; I/O (3): studio.io.provider_file, studio.io.audit_encrypted; parse (4):
  studio.parse.provider_file; refused (7): studio.provider.unavailable_in_cli, studio.output.exists,
  studio.host.no_persistent_store, ws.service.exists; consent (8): studio.consent.required; budget (9):
  studio.budget.no_session, studio.budget.exhausted; provider (10): studio.provider.timeout, .refusal,
  .malformed_reply, .uncertain_delivery, .rate_limited, .server_error, .overloaded, .malformed_response,
  .replay_diverged, .replay_exhausted, .replay_no_transcript, .replay_truncated_audit.
- Decision: copy this list into the test as a fixed table with the source path.

## R2 Planted mapping
- Decision: the oracle is a function taking a mapping function; it is run on the real `exitCodeFor` (0 defects) and on
  a wrapper that returns 7 for `studio.consent.required` (exactly 1 defect naming that code).

## R3 Runs
- 0 provider list; 2 provider show nosuch; 3 provider select mock:<missing>; 4 provider select mock:<a JSON file that
  is not a mock script>; 7 provider select claude:x and budget set on an existing session; 8 provider send mock
  without consent; 9 provider send with consent but no budget session, and with max-requests 1 exhausted; 10 provider
  send with timeout.mock.json after consent and budget. Each run's declared exits come from
  `Registry::find(name)->exitCodes` of a registry with `addProviderCommands`.

## R4 Census
- Decision: read `src/cli/studio/studio_provider.cpp` (path passed as argument), take every quoted literal starting with
  one of the three prefixes; one ending in `.` or `_` is a family prefix (e.g. `studio.provider.replay_`), accepted when
  a documented family row (`studio.provider.*`) covers it; others must equal a documented row or be covered by a family
  row with the same exit.
