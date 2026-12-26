# Research: A lane can be locked by its name or id

## R1. Where the wrong track comes from

- Decision: the fault is the id reader of studio_edit.cpp (`idList`, lines 382-400 at 4fd72c77b9), which runs `std::stoull`
  on each item and ignores what follows the digits. `--track`, `--tracks` and `--notes` all use it.
- Rationale: `stoull("2nd Guitar")` is 2; `stoull("808 Bass")` is 808. The answer names the track found, exit 0 (research
  JPEND QQ.md, MG-4479, read by hand).
- Alternatives considered: a second strict reader in this feature; rejected by the lead ("use its function and don't write
  a second one"). MG-4870 (feat/mg-4868-4870-files-true at a2cfab39b8) already changes `idList(option, text)` to read each
  item with `readWhole` and refuse the list otherwise.

## R2. How a name is resolved

- Decision: findLane (src/core/lanes.cpp:52), unchanged: exact name of one track, else `lane.ambiguous` listing every match;
  `id:N` when no track has the text as name; else `lane.unknown`.
- Rationale: the MCP tools and the chart writer already use it, so one reference means one thing everywhere.
- Alternatives considered: folding case or blanks; rejected (clarification 3): it would differ from every other caller.

## R3. Digits that are also a name

- Decision: a whole id stays an id (clarification 2, spec edge case 1); the name is reached as `id:N`.
- Rationale: scripts of today pass digits; changing their meaning would break AC-3.

## R4. setLaneLock and MG-4418

- Decision: wire it (FR-004). It has no caller outside tests at 4fd72c77b9 (searched with repo-search for `setLaneLock`:
  lanes.h:46, lanes.cpp:106 and tests only).
- Rationale: MG-4418 asks "wire or remove"; this feature is the caller. The lead records the note in MG-4418.

## R5. Exit code and message

- Decision: exit 5, `studio.validation.lock` (clarification 4), as for every refused lock selector (MG-4870 contract point 2).

## R6. Length limit

- Decision: `track` maxLength 32 → 256 in the lock command's schema (studio_edit.cpp:660).
- Rationale: 32 holds any id; a track name can be longer (the MIDI reader keeps names up to the file's length).
