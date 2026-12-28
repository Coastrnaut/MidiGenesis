# Contract: album export leftovers, put-back and lock (MG-4458)

Applies to `midigenesis_ws album export <workspace> --out T [--overwrite] [--json]`, on top of MG-4721's
contracts/album-export-target.md.

| Case | Outcome | Text (owner wording) |
|------|---------|-----|
| Another export to T's parent holds the lock for 10 s, or the lock cannot be created | refused `ws.cli.busy`, same exit code as `ws.cli.exists`, nothing written | "another album export to this folder is running; try again when it has finished. Nothing was changed" |
| Leftover folders beside T | any outcome: stderr notice; on success also JSON `leftover_folders` | "note: folders left by an earlier export that did not finish are kept: <up to three names> and <N> more" |
| T missing, exactly one leftover `.mgold-` passes the FR-013 check and holds every file its manifest.json lists (MG-4721 FR-017) | put back first, then the usual flow; JSON `restored_folder` | "the earlier album '<T>' was found set aside as '<folder>' after a stopped export and is put back" |
| T missing, several `.mgold-`, or one that fails the check or lacks a listed file | nothing moved; all named as leftovers; T written as a first export | (leftover notice; for one copy that lacks files or a manifest, also MG-4721's FR-017 note) |
| The put-back rename fails | refused `ws.cli.io`, nothing else changed | "the earlier album set aside as '<folder>' could not be put back as '<T>': <reason>. Nothing was changed" |

Test-only: `MG_TEST_ALBUM_EXPORT_MOVE_GATE=<file>` writes `<file>.waiting` after T is set aside and before the new folder
moves in, then waits up to 30 s for `<file>`.

Planted tests: ALB-074 (kill, then put back), ALB-075 (two set-aside copies), ALB-076 (a `.mgtmp-` kept), ALB-077 (busy),
ALB-080 (Windows: the put-back fails, the leftover notice still names the others), ALB-081 (Windows: a leftover in other
letter case is named), ALB-085 (one whole copy in which a person changed a file: not put back, named, unchanged).
