# Contract: entries of `studio reproduce` (MG-4748)

Additions to the reports of MG-670 and MG-3832. Nothing is removed or renamed.

## `source_commit` (a stored song only)

`{"state", "recorded", "this_build", "reason"}` as in [data-model.md](../data-model.md).

| Case | reason |
|---|---|
| same | both name the source commit <commit> |
| different | the version names the source commit <a>, this program <b> |
| version names none | the version does not name the source commit of its build |
| program names none | this program does not know its own source commit |
| dirty | both name the source commit <commit>, but a build had changes that the commit does not hold |

## `build_match`, `build_differences`, the check `build`

- `build_match` is the build answer of the data model.
- `build_differences` gains the value `sourceCommit` when both sides name different commits and the build answer is different.
- The check `build`: "this build wrote the record" only for same. For a difference in the commit only: "build mismatch:
  sourceCommit (the version names the source commit <a>, this program <b>)". For unknown because of the commit: the reason of
  `source_commit`.

## The first line

When the notes are equal and `build` is the only failed check, the first entry of `warnings`, printed before the report, is "The
notes are the same; the song was saved by another build".

## `first_difference` (a recording is given or stored, and an event differs)

As in the data model. Example of `text`: `LEAD, bar 3, beat 1: the recording has note on, channel 1, pitch 73, velocity 90 (C#5),
the replay has note on, channel 1, pitch 72, velocity 90 (C5)`.

## Refusal of an older song

Code `ws.store.read_only` and exit code as today. Since MG-4909 the message says how to upgrade the song itself (open it once in
the studio, or a command that writes). It gains the way that leaves the original alone: "Or copy its folder, run midigenesis_ws backup
on the copy and use the copy: the original stays as it is."
Every reading studio command gives it, because they open a song in one place.
