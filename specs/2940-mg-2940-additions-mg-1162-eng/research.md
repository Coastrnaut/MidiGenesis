# Research: MG-2940

## R1 New version instead of new fields on version 1

- Decision: `mg.reproduce_leg_input/2` → `mg.reproduce_leg/2`; version 1 unchanged.
- Rationale: FR-007 keeps every existing record byte-identical, and a version-1 record schema has
  `additionalProperties: false`.
- Alternatives: optional fields on version 1 (would leave not-run records without a reason, AC-3 unmet).

## R2 Tolerance column

- Decision: header `leg_id<TAB>allowed_origins<TAB>tolerance`; values `none` or a plain description; a version-2 leg
  with a two-column file is refused; a leg missing from a three-column file gets `not stated`.
- Rationale: per-leg tolerance must be stated before the leg is read (AC-3). The existing case table's W leg allows
  tolerance ("note onsets within 1 tick") so `one-within-tolerance` keeps its expected record; the WSL and macOS legs
  allow `none`.

## R3 Explanation sentences (first match)

| cause | render_kind | sentence |
|---|---|---|
| not run | missing | `Not run: <reason>. There is no render to compare, so anything made now is a fresh take, not a reproduction.` |
| patched | missing | `Patched build (<patch reason>), so its render is not a reproduction of <sha12>.` |
| inputs missing | missing | `The inputs of <input_set> were missing, so no render or score was compared.` |
| no entry | missing | `No entry was compared, so this leg shows no reproduced render or score.` |
| entries differ | fresh take | `<k> of <n> entries differ, so this render is a fresh take, not a reproduction of <sha12> (engine <E>, model <M>, seed <S>).` |
| tolerance not allowed | fresh take | `<k> of <n> entries matched only within tolerance and this leg allows none, so this render is a fresh take, not a reproduction of <sha12>.` |
| within tolerance | reproducible render | `All <n> entries reproduced, <k> within this leg's tolerance (<tol>): a reproducible render of <sha12> from engine <E>, model <M>, seed <S>.` |
| exact | reproducible render | `All <n> entries reproduced exactly: a reproducible render of <sha12> from engine <E>, model <M>, seed <S>.` |

## R4 Planted placeholders

- Decision: new legs use short text such as `planted-manifest` for hash fields.
- Rationale: no new 64-digit value needs a pins-manifest entry.

## R5 Planted faults

- (a) explanation field dropped; (b) not-run reason not required; (c) `none` tolerance rule removed.
