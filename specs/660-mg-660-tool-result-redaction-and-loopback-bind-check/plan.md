# Implementation Plan: Tool-result redaction and loopback-bind check

**Branch**: `feat/mg-660-privacy-redaction` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/660-mg-660-tool-result-redaction-and-loopback-bind-check/spec.md`
(MG-660, research id R6-047, theme T10; informs paper reasons C10-R1, C10-R2, C10-R3; moves no claim reason).

## Summary

Close claims-code item 9 (RP-168, `docs/lab/eng-support/claims-code-delta.md`): tool answers already pass through the
MG-611 redaction and turn cap, but (a) JSON credential fields (`"api_key": "..."`), common third-party key formats and
string values in earlier tool-call inputs still reach the payload, and (b) the consent rule trusts the profile's
`remote` flag instead of the addresses a "local" server resolves to and listens on. This feature extends the single
privacy path in `src/ai/privacy.cpp`, adds a pure bind check and a relay-host audit in `src/ai/connection_status.cpp`,
and gives `src/ai/consent_policy.cpp` an overload that requires consent whenever the bind check warns. All Qt-free, no
I/O, no network, no lookup.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)

**Primary Dependencies**: none new; `std::regex` (already used by the redaction), `mg::Json` (core)

**Storage**: N/A

**Testing**: two Qt-free CTest programs in the `mg_core_tests` runner, registered in `tests/core/CMakeLists.txt`:
`core.r6_tool_result_redaction` (`tests/core_standalone/r6_tool_result_redaction_check.cpp`) and
`core.r6_loopback_bind_check` (`tests/core_standalone/r6_loopback_bind_check.cpp`)

**Target Platform**: Windows x64 (MSVC); code is portable C++

**Project Type**: desktop application with a Qt-free core library (`mg_core`, module `ai`)

**Performance Goals**: redaction adds two regex passes per text; tool answers are capped at `maxTurnChars` (20 000
default) so the cost stays bounded (no measured target needed)

**Constraints**: Qt-free core; zero outbound connections; no name resolution or OS table reads in core; redaction must
never throw (MG-488 rule); placeholders idempotent; musical notation untouched

**Scale/Scope**: 3 source files and 2 headers in `src/ai` / `include/midigenesis/ai`, 2 test programs

## Design

1. **privacy.cpp (`redactText`)**, inside the existing `regexPasses` so the MG-488 regex-failure fallback covers them:
   - JSON credential fields: `("<name>"\s*:\s*)"(?:[^"\\]|\\.)*"` (case-insensitive) with `<name>` in api_key, apikey,
     api-key, x-api-key, access_token, refresh_token, auth_token, api_token, id_token, bearer_token, session_token,
     password, passwd, secret, client_secret, authorization -> group 1 kept, value replaced by `"[secret]"` (JSON stays
     valid). The bare field name `token` is deliberately NOT in the list: MidiGenesis tool answers carry opaque revision
     and snapshot tokens under `token` (`src/orchestration/candidate_export.cpp:147`, `role_context.cpp:99`) that the model
     must pass back; they are not credentials.
   - Third-party key formats: `sk-[A-Za-z0-9_\-]{20,}` (covers `sk-proj-`), `gh[pousr]_[A-Za-z0-9]{20,}`,
     `AKIA[0-9A-Z]{16}`, `xox[abprs]-[A-Za-z0-9\-]{10,}`; word-boundary guarded so musical text cannot match.
2. **privacy.cpp (`sanitizeRequest`)**: tool-call inputs of earlier assistant turns are redacted value by value
   (new local helper `redactJson`: string values through `redactText`; any value under a credential key name becomes
   `"[secret]"`; keys, numbers, booleans and structure unchanged). Tool answers keep the existing per-answer
   `capText(redactText(...))` (FR-001, FR-005 covered by the existing path plus new tests).
3. **connection_status.h/.cpp**: `AddressClass classifyAddress(std::string_view)` (Loopback, Wildcard, NonLoopback,
   Invalid), `BindObservation`, `ConnectionWarning`, `localBindWarnings(const BindObservation&)` and
   `auditHosts(const std::vector<std::string>&)` with a fixed relay-suffix table (`relayHostSuffixes()`). Rules in
   [data-model.md](data-model.md) and [contracts/bind-and-relay.md](contracts/bind-and-relay.md).
4. **consent_policy.h/.cpp**: new overload `consentRequired(kind, remote, policy, const BindObservation&, action)`;
   LocalCompatible requires consent when `remote`, `Require`, or `!localBindWarnings(obs).empty()`; other kinds
   delegate to the existing rule. Existing signature unchanged (callers without an observation keep their behaviour;
   Known issues).

## Assumptions

- The privacy decorator (`PrivacyFilteredProvider`) remains the single request path for every provider (MG-179/611);
  extending `redactText`/`sanitizeRequest` therefore covers Claude, local and mock providers alike.
- Unknown listening addresses with loopback-only resolution produce no warning: the request itself stays on this
  computer and the check cannot know more; a listening observation, when supplied, is always evaluated.
- An unresolved host name with no resolved addresses is "not proven loopback": `ai.local.bind_unknown`, consent required
  (fail closed, conservative per the privacy rule).
- IPv6 zone ids (`%eth0`) and brackets are stripped before classification; `::ffff:127.x.y.z` is loopback; other mapped
  addresses are classified by their IPv4 part rules as non-loopback.
- The relay table is a fixed product constant; hosts may be given as bare hosts or as origins (scheme and port stripped).
- Recommended defaults from the coverage scan (no further clarification questions): warnings carry code, subject and a
  plain sentence; no new exit codes or CLI commands (R6-061 table untouched).

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| I Native Windows toolchain | pass: C++20/MSVC/CMake only |
| II Offline deterministic core | pass: pure functions in `mg_core` `ai`, no Qt, no network, no lookups |
| III Safe optional integrations | pass: strengthens consent (warn + require consent, no silent connect); no fallback or switch |
| IV MIDI correctness | n/a |
| V Test-first | pass: both named tests written first and must fail before implementation (red log recorded) |
| VI Honest claims | pass: no listening/human claims; known limits listed |
| VII Privacy | pass: fewer secrets can leave; evidence logs contain only planted fake values |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/660-mg-660-tool-result-redaction-and-loopback-bind-check/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/bind-and-relay.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/connection_status.h   # BindObservation, ConnectionWarning, classifyAddress, localBindWarnings, auditHosts
include/midigenesis/ai/consent_policy.h      # consentRequired overload with BindObservation
src/ai/privacy.cpp                           # JSON credential fields, third-party keys, tool-call input redaction
src/ai/connection_status.cpp                 # bind check, address classifier, relay audit
src/ai/consent_policy.cpp                    # overload
tests/core_standalone/r6_tool_result_redaction_check.cpp
tests/core_standalone/r6_loopback_bind_check.cpp
tests/core/CMakeLists.txt                    # registration (core area)
```

**Structure Decision**: existing `mg_core` module `ai` and the `tests/core` area; no new targets besides the two test programs.

## Evidence

`.autonomy/evidence/MG-660/<UTC stamp>/`: red-phase log, release build log, named-test log, full Release ctest log,
`evidence.md` with command, exit code, log sha256 and revision. Core-release build/test: skipped in the slot (B6, gate covers).

## Known issues

- Host wiring: the desktop layer (`src/qt/provider_factory.cpp`, settings) does not yet gather resolved and listening
  addresses and still calls the observation-free consent rule; the new overload and check are ready for that wiring,
  which belongs to a later feature (Qt layer outside this feature's file list).
- Listening addresses can only be supplied by a caller that reads the OS connection table; the R6-078 self-check and
  R6-048 runner are the intended first consumers.

- Analyze (round 1) MEDIUM E2: the "no lookup" rule (FR-010) is shown by design (the check takes strings only) and by the
  US2-4 test (`localhost` without addresses stays unknown); there is no separate network-probe test in this feature.

## Complexity Tracking

No violations.
