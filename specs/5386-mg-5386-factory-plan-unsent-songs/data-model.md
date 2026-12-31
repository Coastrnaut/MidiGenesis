# Data model: MG-5386

## `taken_from` in `run.json` (part of the plan's check sum) and in `consent.json`

| Field | Meaning |
|---|---|
| `run` | full path of the old folder |
| `run_id` | run id of the old folder, empty when it had none |
| `plan_sha256` | check sum of the old plan |
| `songs` | numbers of the taken songs, rising |

In the new folder's `consent.json` also `taken_over`: `run` (the full place where it was approved) and `old_gone` (the old folder wasn't there at that approval).

Absent in every plan made without the option. The plan's `cells` are exactly these songs.

## `run_id` in `run-id.json` (MG-3771)

New folders get `run-<time>-<first 12 characters of the arm label>-<16 random hex digits>`. The random digits make two folders planned in one second different runs. A folder planned before has no such digits; its id stays, is never rewritten and is compared as it is. The id isn't part of `run.json`; only a plan with `taken_from` holds one, the old folder's.

## `taken-over.json` in the old folder

| Field | Meaning |
|---|---|
| `schema` | `mg.factory.taken_over/1` |
| `plans[]` | one entry per new folder: `run` (full path), `run_id`, `plan_sha256`, `songs`, `at`, `at_utc` |

- Missing: no song is taken, unless `taken-over.copy.json` is there. Then the note was lost, and the folder sends nothing. Unreadable, of another schema or with a wrong shape: nobody knows, so the folder sends nothing and lists nothing as unsent.
- An entry is never removed. At another approval of the new folder its `run` changes when the folder was moved, and its `plan_sha256` when the plan has another cap. The folder is known by `run_id` and place, not by the check sum.
- `taken-over.copy.json` holds the same bytes and is written last.
- `consent-after-take-over.json` is the old folder's approval while the note or its copy is there; `consent.json` stays away.
- `consent.before-taken-over-N.json` is the old folder's withdrawn approval, unchanged.

## States of a taken song

| Step | Old folder may send | New folder may send |
|---|---|---|
| planned | yes | no (not approved) |
| note stored | no | no (not approved) |
| old approval withdrawn | no, older programs too | no (not approved) |
| copy of the note stored | no | no (not approved) |
| approval stored | no | yes, in the approved place and while the old folder names this plan |

There is no row in which both may.

## Groups of MG-5375 with a note

A taken song is in a group of its own (`taken`). When its records show that it was started in the old folder all the same, it is in `sent` or `uncertain` instead, and the text names it with its answer.
