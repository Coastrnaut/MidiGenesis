# Contract: edits of a plan

## Refusals

| Code | When | Message |
|---|---|---|
| `composer.flow.key` | the key text can't be read in full as one key | `the key field: "TEXT" can't be read as a key; write it like F#m, F# minor or E` |
| `composer.flow.section` | same name twice | `sections N and M have the same name "NAME"; give one of them another name` |
| `composer.flow.section` | no name | `section N has no name` |
| `composer.flow.section` | a name the plan can't have (the letters a to z and A to Z, digits and `_`; no digit first; at most 64 characters) | `section N: "NAME" can't be a section name; use letters, digits and _, for example OTHER` |
| `composer.flow.section` | a removed section's name now belongs to another section, and a track names the removed one | `track "T" plays in section "NAME", which was removed, and another section now has that name; give that section another name` |
| `composer.flow.plan` | any other plan that can't be used, as before | as before |
| `studio.validation.brief` | the key of a brief file | `key.value: "TEXT" can't be read as a key; write it like F#m, F# minor or E; nothing was saved` |

The window shows `Not approved: MESSAGE`. The command ends with the exit code of its other validation errors.

## Key texts

| Text | Key |
|---|---|
| `F#m`, `F# minor`, `f# minor`, `F-sharp minor`, `F♯m` | F# minor |
| `E`, `e`, `E major`, `E maj` | E major |
| `Bb`, `B-flat`, `B♭ major` | Bb major |
| `D minor`, `D:minor`, `D_MINOR`, `Dm` | D minor |
| `E minor pentatonic`, `E dorian` | that mode on E |
| `in E minor`, `key of E minor` | E minor |
| `H sharp-ish`, `E and dark`, `E happy`, `D minor then F major` | refused |

## Stored plan

`{"label":"story","bars":8,"from":"verse"}` for a renamed section, `{"label":"verse","bars":8}` otherwise. The schema name stays
`mg.plan.draft/1`.
