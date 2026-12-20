# Research: MG-3768

## R1 How to switch built-in plugins off without touching user settings

- Decision: add `"enabledPlugins":{"<name>@builtin":false,...}` to the inline `--settings` JSON the child already gets.
- Rationale: the lead's no-send probe 3 (CONSENT-NOTE 537ccbae, ledger note) showed the init event lists no plugin with this
  value on 2.1.332 and 2.1.353. Inline settings write nothing to disk (AC-3).
- Alternatives: `claude plugin disable` (writes user settings, refused by AC-3); a settings file (refused by AC-3);
  `--bare` (forbidden: forces API-key authentication); `--setting-sources` changes (built-ins load regardless).

## R2 Static list or ask the CLI at run time

- Decision: a static, versioned list in one place; the void rule stays the guard for names not yet listed.
- Rationale: asking the CLI needs an extra CLI start per cell and parsing of an undocumented listing; a new name is caught by
  the unchanged void rule and fixed by one list edit.
- Alternatives: parse the init event of a probe call before each cell (doubles starts, adds a failure mode).

## R3 Optional live no-send probe test

- Decision: not added in this feature (FR-007 is a MAY).
- Rationale: the CLI may still start its own background traffic before the init event; a test that runs a real `claude`
  binary on the owner's subscription is not proportionate for a constant string, and the lead's probe already exists as
  evidence. The unit test plus the unchanged planted void fixture cover AC-1/AC-2's product side.
- Alternatives: an opt-in CMake-registered test (like real-projectm) with label `real-claude-cli`; left for a later id if
  research asks for it.

## R4 Usage reader

- Decision: unchanged (spec Clarifications); `/usage` sends no prompt and is not voided.

## R5 Order and form of the text

- Decision: compact JSON, no spaces, keys in list order (first-seen version, then name), every value `false`.
