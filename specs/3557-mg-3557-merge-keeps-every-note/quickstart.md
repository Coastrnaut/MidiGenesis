# Quickstart: MG-3557

1. `ctest --preset windows-msvc-release -R "workspace_(selective_merge|merge_conflicts)"`: both print OK. (Deferred to the final test
   run.)
2. In the app: make a branch, rename a track there, remove the same track in the main version, then Edit > Merge from branch. There is
   one question for the track. Take incoming: the track is back with all notes.

## Hand trial

Done on 2026-12-13 with a made-up song (bass 32 notes, lead 24 notes) in a new workspace. `midigenesis_ws command` made the versions:
`renamed` (other name and one bend), `edited` (one note changed), `gone` (lead removed), `low` (one bass note changed).

| Merge | Questions before | Questions now | Keep current | Take incoming | Take base |
|---|---|---|---|---|---|
| `gone` into `renamed` | 1 (track) | 1 (track) | 24 notes, 1 bend | no track | 24 notes |
| `renamed` into `gone` | 1 (track) | 1 (track) | no track | 24 notes, 1 bend | 24 notes |
| `gone` into `edited` | 2 (track, note) | 1 (track) | 24 notes | no track | 24 notes |
| `edited` into `gone` | 1 (note only) | 1 (track) | no track | 24 notes | 24 notes |
| `gone` into `moved` | not tried | 1 (track) | 23 notes, 1 bend | no track | 24 notes |
| `moved` into `gone` | not tried | 1 (track) | no track | 23 notes, 1 bend | 24 notes |

`moved` is `renamed` with one lead note moved to the bass; only the helper used it. The bass had 33 notes in every result of `moved` and 32
in all others. The questions were read with `midigenesis_ws merge`. No command can answer them, so a small helper
outside the repository called the same functions as the app for the answers.

Merges without a question (`edited` into `low`, `low` into `renamed`, `gone` into `low`), stored with the program before and after this
feature: the same fingerprint of the song each time.
