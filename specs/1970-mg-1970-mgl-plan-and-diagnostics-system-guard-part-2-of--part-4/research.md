# Research: MG-1970

- Decision: refuse at commit, warn on read. Rationale: docs/mgl/grammar/versioning.md classes "limit added" as breaking;
  keeping the parser unchanged keeps every old file loading. Alternative rejected: a grammar revision with a migration
  that strips code points (changes old songs' titles and hashes).
- Decision: exact upper-case keywords. Rationale: `kKeywords` holds words such as KEY, NOTE, RHYTHM, ENERGY, DENSITY that
  are common lower-case track names in AI plans. Alternative rejected: case-blind (refuses ordinary names).
- Decision: parent comparison. Rationale: an old song with a legacy name must stay editable (spec US1-3, US2-3).
- Store paths: `ws::compilePlan` is the single plan commit path (11 callers in src/). Composition-level renames of
  tracks in the studio are not plan entries and are out of scope (no MGL name is stored there).
- Existing escapes: `sanitizeText` (MG-166) escapes bidi controls in diagnostics; this feature reuses it for messages.

## Implementation notes (implement step)

- A name starting with `id:` cannot reach the commit: the JSON form's identifier rule (`mgl.schema.identifier`) already
  refuses it, so `reserved_json.json` is refused there (the message names `id:3`) and `nameFindings` names it when a
  Document carries it (planted case). A keyword name in the JSON form (`reserved_keyword.json`, track PHRASE) and in
  the text form (`reserved_track.mgl`, track SECTION; the text form accepts a keyword in a name position) reach the
  commit and are refused with `ws.plan.name`.
- Patches name no entry of their own (a PATCH refers to a track), so the walked kinds are title, track, section,
  theme, phrase and harmony.
- The "head already holds it" cases are checked at the function level (`nameFindings(doc, &parent)`), since no commit
  path can store such a plan any more; the commit itself uses the head's plan text as the parent.

## Corpus plans with a finding (T011, 2026-12-30)

The spec assumes that no plan of the version corpus has such a name and asks to list any that does. Two do. They are the
same plan in its two forms, and both have a section named THEME, which is a reserved word:

| Plan | File | Finding |
|---|---|---|
| `r1-reference-plan-loose` | `tests/r6/mgl/versions/docs/r1-reference-plan-loose.mgl` | section name THEME is a reserved MGL word |
| `r1-json-reference-plan` | `tests/r6/mgl/versions/docs/r1-json-reference-plan.json` | the same |

- Both still open, with a warning. Committing one of them to a new song is refused (`ws.plan.name`).
- No other corpus plan that loads as it stands has a finding.
- The two migrated round 1 plans, `legacy-basic` and `legacy-flat`, are outside this name check: they don't load as they
  stand but are migrated first, and the check doesn't read them. The two plans of a later version, which are refused, are
  outside it too.
- Source: the lines "corpus ..." that `mgl.name_validation` printed in gate 33 (run 20261231T001522Z at 32b24795ef). The
  test was red there because it also tried to read the two migrated plans; since fa8b25def2 it leaves them out, and a gate
  still has to run it. `core.r6_mgl_version_corpus` and `core.r6_mgl_migration_registry` passed in that gate.
