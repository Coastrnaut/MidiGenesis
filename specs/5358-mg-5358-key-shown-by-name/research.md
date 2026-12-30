# Research: MG-5358

Read at d39f6cf120 (`check/gate-17-all`).

## R1. Who reads the three texts

- Decision: change the texts in place.
- The comparison `compareThreeLists` and the correction `correctNotation` have no caller in `src`, `include` or `tools`, only
  their own tests (MG-3485, MG-2277). Neither test pins the key text.
- `recipes show` is printed by the command line only. One test pins it: `cli.recipes_show` ("key 0 major").
- Searched for the old texts: `docs/cli`, `docs/mgl`, `docs/guides`, `docs/lab/engineering`, `scripts/experiments`, `tools`, `src`, `include`, and the
  test folders for workspace, analysis, core, command line, windows and MCP. Not searched: past run folders and the rest of
  docs/lab.
- Not stored, hashed or sent: the rows are built when asked for.

## R2. Which name

- Decision: `keyPrefersFlats` with `spellPitchClass`, the rule of today (lead's order of 2026-12-29).
- Alternatives: the rule of MG-5353 (not merged; follows by itself later); a helper `keyTonicName` (belongs to MG-5355).

## R3. A number outside 0 to 11

- `spellPitchClass` folds any number into 0 to 11, so it can't fail. The correction refuses such a key first, a song file
  with one isn't read, and `recipes show` takes a built-in recipe's id only.

## R4. The later key changes in the comparison

- Decision: unchanged. That row holds two counts.
