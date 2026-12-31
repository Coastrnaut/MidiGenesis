# Data model: MG-5386

## `taken_from` in `run.json` (part of the plan's check sum) and in `consent.json`

| Field | Meaning |
|---|---|
| `run` | full path of the old folder |
| `plan_sha256` | check sum of the old plan |
| `songs` | numbers of the taken songs, rising |

Absent in every plan made without the option. The plan's `cells` are exactly these songs.

## `taken-over.json` in the old folder

| Field | Meaning |
|---|---|
| `schema` | `mg.factory.taken_over/1` |
| `plans[]` | one entry per new folder: `run` (full path), `run_id`, `plan_sha256`, `songs`, `at`, `at_utc` |

- Missing: no song is taken. Unreadable, of another schema or with a wrong shape: nobody knows, so the folder sends nothing and lists nothing as unsent.
- An entry is never changed or removed.

## States of a taken song

| Step | Old folder may send | New folder may send |
|---|---|---|
| planned | yes | no (not approved) |
| note stored | no | no (not approved) |
| approval stored | no | yes |

There is no row in which both may.

## Groups of MG-5375 with a note

A taken song is in a group of its own (`taken`), whatever its records say, and in no other group.
