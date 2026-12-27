# Data model: MG-4428

## Kept child (`mg.candidate/2`), optional field

`editedBy`: object with exactly two members, written only for a person's edit of a model's candidate.

| Member | Rule |
|---|---|
| `model` | the model label by the stored label rules (1..128 printable characters, no space, `@` or backslash); `unknown-model` when none is named |
| `personNotes` | the numbers of the child's notes that the person wrote or changed, ascending, each once, each a note of the child |

It is not part of the record's id, as source, branch and note are not. A broken rule makes the record damaged with `candidate.record`.

## Version record

Unchanged. The provider's profile is `candidate.edited`, the model is `editedBy.model`.

## How the marks are read

| Version | Added or changed note | Mark |
|---|---|---|
| approval with `candidate.edited`, record readable | in `personNotes` | the person's |
| the same | not in `personNotes` | the model's |
| approval with `candidate.edited`, record not readable or not found | any | unknown |
| every other version | any | as before |

A note that the version did not change keeps its mark in every case.
