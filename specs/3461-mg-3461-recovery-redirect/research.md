# Research: MG-3461

## R1 Which codes count as "raised in src/qt"
- Decision: every quoted literal `"net.<name>"` in `src/qt/*.cpp` and `*.h`, except names starting `net.ok_`.
- Rationale: matches the ledger wording; the allow decisions (`net.ok_loopback`, `net.ok_local_profile`,
  `net.ok_allowlisted`) never reach a person. Today 18 refusal codes remain.
- Alternatives: only codes passed to `makeFailure` (misses policy decision codes that are surfaced as failure codes).

## R2 Where the check lives
- Decision: a CMake script-mode test beside the catalogue's other test registrations (`tests/shell.cmake`).
- Rationale: reads two source trees, no build needed; a planted run is one extra argument. C++ test would need the
  source path passed in anyway.
- Alternatives: a new mg_repo_check check (heavier, touches tools/).

## R3 Focus of network messages
- Decision: the catalogue's existing `None` focus.
- Rationale: neither the brief field nor an export command is at fault; the catalogue already has a no-focus value,
  so no new focus kind (and no GUI contract change) is needed.

## R4 Wording
- Decision: fixed sentences, each under 160 characters, no '/' or '\', no code-like token, no facts.
- Rationale: existing `core.shell_recovery` sentence rule; privacy (spec FR-003).
